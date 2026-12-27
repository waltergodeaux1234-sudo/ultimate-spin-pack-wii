#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H

#include <stdbool.h>

void music_init(void);
bool music_play(const char *path, double loop_start_sec);
void music_stop(void);
void music_set_paused(bool paused);
bool music_is_paused(void);

// Volume: 0 (mute) to 255 (max)
void music_set_volume(int vol);
int  music_get_volume(void);
void music_fade_to(int target_vol, int step_per_frame);
void music_update(void); // Call once per frame for fades

// Audio-locked timing & track info
double music_get_time_sec(void);
const char *music_get_title(void);
const char *music_get_artist(void);
bool music_is_playing(void);

#endif
