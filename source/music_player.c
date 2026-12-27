#include "music_player.h"
#include <gccore.h>
#include <asndlib.h>
#include <tremor/ivorbisfile.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define OGG_BUF_SIZE 32768
#define OGG_VOICE    0

static OggVorbis_File g_vf;
static char g_ogg_buf[2][OGG_BUF_SIZE] __attribute__((aligned(32)));
static lwp_t g_ogg_thread = LWP_THREAD_NULL;
static volatile bool g_ogg_stop = false;
static volatile bool g_ogg_paused = false;
static bool g_ogg_open = false;
static double g_loop_start = 0.0;

static volatile int g_vol = 255;
static volatile int g_target_vol = 255;
static int g_fade_step = 4;

static char g_title[128] = "";
static char g_artist[128] = "";

static void parse_comments(OggVorbis_File *vf) {
    g_title[0] = '\0';
    g_artist[0] = '\0';
    vorbis_comment *vc = ov_comment(vf, -1);
    if (!vc) return;
    for (int i = 0; i < vc->comments; i++) {
        const char *c = vc->user_comments[i];
        if (!c) continue;
        if (strncasecmp(c, "TITLE=", 6) == 0) {
            strncpy(g_title, c + 6, sizeof(g_title) - 1);
        } else if (strncasecmp(c, "ARTIST=", 7) == 0) {
            strncpy(g_artist, c + 7, sizeof(g_artist) - 1);
        }
    }
}

static void *ogg_thread_func(void *arg) {
    (void)arg;
    vorbis_info *vi = ov_info(&g_vf, -1);
    if (!vi) return NULL;

    int rate = (int)vi->rate;
    int fmt = (vi->channels == 1) ? VOICE_MONO_16BIT : VOICE_STEREO_16BIT;
    int current_section = 0;
    int buf_idx = 0;

    while (!g_ogg_stop) {
        if (g_ogg_paused) {
            usleep(5000);
            continue;
        }

        s32 status = ASND_StatusVoice(OGG_VOICE);
        if (status == SND_UNUSED || status == SND_WAITING) {
            long total = 0;
            while (total < OGG_BUF_SIZE && !g_ogg_stop) {
                long ret = ov_read(&g_vf, g_ogg_buf[buf_idx] + total,
                                   OGG_BUF_SIZE - (int)total, &current_section);
                if (ret == 0) {
                    if (g_loop_start > 0.0) {
                        ov_time_seek(&g_vf, (ogg_int64_t)(g_loop_start * 1000.0));
                    } else {
                        ov_raw_seek(&g_vf, 0);
                    }
                } else if (ret > 0) {
                    total += ret;
                } else {
                    break;
                }
            }

            if (total > 0 && !g_ogg_stop) {
                int v = g_vol;
                DCFlushRange(g_ogg_buf[buf_idx], (u32)total);
                if (status == SND_UNUSED) {
                    ASND_SetVoice(OGG_VOICE, fmt, rate, 0,
                                  g_ogg_buf[buf_idx], (int)total, v, v, NULL);
                } else {
                    ASND_ChangeVolumeVoice(OGG_VOICE, v, v);
                    ASND_AddVoice(OGG_VOICE, g_ogg_buf[buf_idx], (int)total);
                }
                buf_idx ^= 1;
            }
        } else {
            ASND_ChangeVolumeVoice(OGG_VOICE, g_vol, g_vol);
            usleep(2000);
        }
    }
    return NULL;
}

void music_init(void) {
    ASND_Init();
    ASND_Pause(0);
}

bool music_play(const char *path, double loop_start_sec) {
    music_stop();

    if (!path || path[0] == '\0') return false;
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;

    if (ov_open(fp, &g_vf, NULL, 0) < 0) {
        fclose(fp);
        return false;
    }

    g_ogg_open = true;
    g_ogg_stop = false;
    g_ogg_paused = false;
    g_loop_start = loop_start_sec;
    parse_comments(&g_vf);

    LWP_CreateThread(&g_ogg_thread, ogg_thread_func, NULL, NULL, 64 * 1024, 60);
    return true;
}

void music_stop(void) {
    if (g_ogg_thread != LWP_THREAD_NULL) {
        g_ogg_stop = true;
        LWP_JoinThread(g_ogg_thread, NULL);
        g_ogg_thread = LWP_THREAD_NULL;
    }
    ASND_StopVoice(OGG_VOICE);
    if (g_ogg_open) {
        ov_clear(&g_vf);
        g_ogg_open = false;
    }
    g_title[0] = '\0';
    g_artist[0] = '\0';
}

void music_set_paused(bool paused) {
    g_ogg_paused = paused;
    ASND_PauseVoice(OGG_VOICE, paused ? 1 : 0);
}

bool music_is_paused(void) {
    return g_ogg_paused;
}

void music_set_volume(int vol) {
    if (vol < 0) vol = 0;
    if (vol > 255) vol = 255;
    g_vol = vol;
    g_target_vol = vol;
    if (g_ogg_open) {
        ASND_ChangeVolumeVoice(OGG_VOICE, vol, vol);
    }
}

int music_get_volume(void) {
    return g_vol;
}

void music_fade_to(int target_vol, int step_per_frame) {
    if (target_vol < 0) target_vol = 0;
    if (target_vol > 255) target_vol = 255;
    g_target_vol = target_vol;
    g_fade_step = (step_per_frame > 0) ? step_per_frame : 4;
}

void music_update(void) {
    if (g_vol < g_target_vol) {
        g_vol += g_fade_step;
        if (g_vol > g_target_vol) g_vol = g_target_vol;
    } else if (g_vol > g_target_vol) {
        g_vol -= g_fade_step;
        if (g_vol < g_target_vol) g_vol = g_target_vol;
    }
}

double music_get_time_sec(void) {
    if (!g_ogg_open) return 0.0;
    return (double)ov_time_tell(&g_vf) / 1000.0;
}

const char *music_get_title(void)  { return g_title; }
const char *music_get_artist(void) { return g_artist; }
bool music_is_playing(void)        { return g_ogg_open && !g_ogg_stop; }
