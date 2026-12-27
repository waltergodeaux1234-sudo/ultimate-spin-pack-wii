#include "ascii_art.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <gccore.h>
#include <wiiuse/wpad.h>

#define SCREEN_W 74
#define SCREEN_H 21
#define NUM_CATEGORIES 20
#define ITEMS_PER_CAT 50
#define TOTAL_ITEMS (NUM_CATEGORIES * ITEMS_PER_CAT)
#define NUM_COLORS 30
#define NUM_TOPPINGS 30

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;

const char *categories[NUM_CATEGORIES] = {
    "Breakfast", "Bakery", "Beverages", "Fast Food", "Desserts",
    "Fruits", "Retro Tech", "Gaming", "Arcade", "Music",
    "Space", "Nature", "Sports", "Vehicles", "Tools",
    "Magic", "Jewelry", "Household", "Party", "Geometric"
};

const char *base_names[10] = {
    "Donut", "Cup", "Sphere", "Cube", "Cone",
    "Slurpee", "Spiral", "Ring", "Hourglass", "Prism"
};

const char *color_names[NUM_COLORS] = {
    "Bright Blue Raspberry", "Cherry Red", "Lime Green", "Sunny Yellow", "Magenta Pop",
    "Arctic Cyan", "Pure White", "Neon Orange", "Grape Purple", "Electric Blue",
    "Mint Frost", "Cotton Candy", "Lemonade", "Crimson", "Emerald",
    "Gold", "Silver", "Peach", "Sky Blue", "Bubblegum",
    "Tangerine", "Aqua", "Berry", "Coral", "Cobalt",
    "Teal", "Vanilla", "Ruby", "Indigo", "Rainbow Pulse"
};

const char *color_ansi[NUM_COLORS] = {
    "\x1b[36;1m", "\x1b[31;1m", "\x1b[32;1m", "\x1b[33;1m", "\x1b[35;1m",
    "\x1b[36m",   "\x1b[37;1m", "\x1b[31m",   "\x1b[35m",   "\x1b[34;1m",
    "\x1b[32m",   "\x1b[35;1m", "\x1b[33m",   "\x1b[31m",   "\x1b[32m",
    "\x1b[33;1m", "\x1b[37m",   "\x1b[33m",   "\x1b[34;1m", "\x1b[35;1m",
    "\x1b[31;1m", "\x1b[36;1m", "\x1b[35m",   "\x1b[31;1m", "\x1b[34m",
    "\x1b[36m",   "\x1b[37;1m", "\x1b[31;1m", "\x1b[34m",   "\x1b[36;1m"
};

const char *topping_names[NUM_TOPPINGS] = {
    "None", "Sparkles", "Spiral Straw & Dome Lid", "Sprinkles", "Glaze Drip",
    "Starlight Dust", "Fizzy Bubbles", "Frost Rim", "Neon Aura", "Confetti",
    "Double Swirl", "Sugar Coat", "Turbo Glow", "Pixel Static", "Orbiting Dots",
    "Whipped Top", "Laser Grid", "Retro Scan", "Snow Flurries", "Diamond Shine",
    "Fireworks", "Pulse Wave", "Candy Bits", "Holo Ring", "Echo Trail",
    "Mint Leaf", "Cherry Top", "Berry Burst", "Vapor Mist", "Max Chaos"
};

static char frame_buf[SCREEN_W * SCREEN_H];
static float z_buf[SCREEN_W * SCREEN_H];

static void put_pixel(int x, int y, float ooz, char ch) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    int idx = x + y * SCREEN_W;
    if (ooz > z_buf[idx]) {
        z_buf[idx] = ooz;
        frame_buf[idx] = ch;
    }
}

static void plot_3d(float x, float y, float z, float A, float B, char ch) {
    float cA = cosf(A), sA = sinf(A);
    float cB = cosf(B), sB = sinf(B);

    // Rotate around X (A) and Y (B)
    float y1 = y * cA - z * sA;
    float z1 = y * sA + z * cA;
    float x2 = x * cB + z1 * sB;
    float z2 = -x * sB + z1 * cB;

    float K2 = 5.0f;
    float ooz = 1.0f / (z2 + K2);
    int xp = (int)(SCREEN_W / 2.0f + 30.0f * ooz * x2);
    int yp = (int)(SCREEN_H / 2.0f - 15.0f * ooz * y1);
    put_pixel(xp, yp, ooz, ch);
}

static void draw_shape(int item_idx, float A, float B, int topping) {
    int shape = item_idx % 10;
    const char *shades = ".,-~:;=!*#$@";
    float scale = 0.85f + 0.05f * (item_idx % 7);

    if (shape == 5 || item_idx == 111) {
        // Slurpee: tapered cup + dome lid + angled straw
        for (float h = -1.2f; h <= 0.6f; h += 0.08f) {
            float r = (0.55f + (h + 1.2f) * 0.22f) * scale;
            for (float t = 0; t < 6.283f; t += 0.14f) {
                float x = r * cosf(t);
                float z = r * sinf(t);
                int lum = (int)((sinf(t + B) + 1.0f) * 5.5f);
                if (lum < 0) lum = 0; if (lum > 11) lum = 11;
                put_pixel(0, 0, -100, ' ');
                plot_3d(x, h, z, A, B, shades[lum]);
            }
        }
        // Dome lid
        for (float phi = 0.0f; phi <= 1.57f; phi += 0.12f) {
            float r = 0.95f * scale * cosf(phi);
            float y = 0.6f + 0.65f * scale * sinf(phi);
            for (float t = 0; t < 6.283f; t += 0.16f) {
                plot_3d(r * cosf(t), y, r * sinf(t), A, B, '@');
            }
        }
        // Angled straw
        for (float s = 0.0f; s <= 1.15f; s += 0.05f) {
            plot_3d(0.18f + s * 0.28f, 0.9f + s * 0.95f, 0.05f, A, B, '|');
            plot_3d(0.22f + s * 0.28f, 0.9f + s * 0.95f, 0.05f, A, B, '#');
        }
    } else if (shape == 0) {
        // Classic Torus (Wii Donut)
        float R1 = 0.65f * scale, R2 = 1.3f * scale;
        for (float j = 0; j < 6.283f; j += 0.18f) {
            for (float i = 0; i < 6.283f; i += 0.09f) {
                float cx = R2 + R1 * cosf(j);
                float x = cx * cosf(i);
                float y = R1 * sinf(j);
                float z = cx * sinf(i);
                int lum = (int)((sinf(j) + cosf(i + B) + 2.0f) * 2.8f);
                if (lum < 0) lum = 0; if (lum > 11) lum = 11;
                plot_3d(x, y, z, A, B, shades[lum]);
            }
        }
    } else if (shape == 1 || shape == 4) {
        // Cylinder / Cup or Cone
        for (float h = -1.2f; h <= 1.2f; h += 0.1f) {
            float r = (shape == 4) ? (1.0f - (h + 1.2f) / 2.6f) * 1.1f * scale : 0.85f * scale;
            for (float t = 0; t < 6.283f; t += 0.15f) {
                int lum = (int)((cosf(t + B) + 1.0f) * 5.5f);
                if (lum < 0) lum = 0; if (lum > 11) lum = 11;
                plot_3d(r * cosf(t), h, r * sinf(t), A, B, shades[lum]);
            }
        }
    } else if (shape == 2) {
        // Sphere
        float r = 1.25f * scale;
        for (float phi = -1.57f; phi <= 1.57f; phi += 0.14f) {
            float cr = r * cosf(phi), y = r * sinf(phi);
            for (float t = 0; t < 6.283f; t += 0.14f) {
                int lum = (int)((cosf(phi) * cosf(t + B) + 1.0f) * 5.5f);
                if (lum < 0) lum = 0; if (lum > 11) lum = 11;
                plot_3d(cr * cosf(t), y, cr * sinf(t), A, B, shades[lum]);
            }
        }
    } else if (shape == 3 || shape == 9) {
        // Cube / Prism
        float s = 0.95f * scale;
        for (float u = -s; u <= s; u += 0.18f) {
            for (float v = -s; v <= s; v += 0.18f) {
                plot_3d(u, v,  s, A, B, '#');
                plot_3d(u, v, -s, A, B, '=');
                plot_3d(u,  s, v, A, B, '@');
                plot_3d(u, -s, v, A, B, '*');
                plot_3d( s, u, v, A, B, '$');
                plot_3d(-s, u, v, A, B, ':');
            }
        }
    } else if (shape == 6) {
        // Spiral Helix
        for (float t = 0; t < 18.85f; t += 0.12f) {
            float y = (t / 18.85f) * 2.4f - 1.2f;
            float r = 0.9f * scale;
            plot_3d(r * cosf(t), y, r * sinf(t), A, B, shades[(int)t % 12]);
        }
    } else if (shape == 7) {
        // Double Ring (Gyro)
        for (float t = 0; t < 6.283f; t += 0.1f) {
            float r = 1.0f * scale;
            plot_3d(r * cosf(t), r * sinf(t), 0.0f, A, B, '@');
            plot_3d(0.0f, r * cosf(t), r * sinf(t), A, B, '#');
        }
    } else if (shape == 8) {
        // Hourglass
        for (float y = -1.2f; y <= 1.2f; y += 0.18f) {
            float r = fabsf(y) * 0.9f + 0.2f;
            for (float t = 0; t < 6.283f; t += 0.35f) {
                plot_3d(r * cosf(t), y, r * sinf(t), A, B, shades[(int)(fabsf(y) * 8) % 12]);
            }
        }
    } else if (shape == 4 || shape == 12) {
        // Pyramid / Diamond
        for (float y = -1.0f; y <= 1.0f; y += 0.18f) {
            float r = (1.0f - fabsf(y)) * 1.1f * scale;
            for (float u = -r; u <= r; u += 0.22f) {
                plot_3d(u, y,  r, A, B, '#');
                plot_3d(u, y, -r, A, B, '=');
                plot_3d( r, y, u, A, B, '@');
                plot_3d(-r, y, u, A, B, '*');
            }
        }
    } else {
        // 3D Wave Grid
        for (float x = -1.0f; x <= 1.0f; x += 0.22f) {
            for (float z = -1.0f; z <= 1.0f; z += 0.22f) {
                float y = 0.4f * sinf(x * 3.0f + A) * cosf(z * 3.0f + B);
                plot_3d(x * scale, y, z * scale, A, B, shades[(int)((y + 0.5f) * 10) % 12]);
            }
        }
    }

    // Sparkles / topping particles when a topping mod is active
    if (topping > 0) {
        int count = 8 + (topping % 12);
        const char *fx_chars = "*+o.~#@x^%";
        char c1 = fx_chars[topping % 10];
        char c2 = fx_chars[(topping + 3) % 10];
        for (int p = 0; p < count; p++) {
            float ang = A * (1.0f + (topping % 4) * 0.4f) + p * (6.283f / count);
            float rad = 1.4f + (topping % 3) * 0.25f + 0.3f * sinf(B * (1 + topping % 3) + p);
            float py = sinf(ang * (1.0f + (topping % 5) * 0.3f) + p) * (0.9f + (topping % 2) * 0.4f);
            plot_3d(rad * cosf(ang), py, rad * sinf(ang), A * 0.5f, B * 0.5f, (p % 2 == 0) ? c1 : c2);
        }
    }
}

static void draw_ascii_3d(const char *art, float A, float B) {
    int r = 0, c = 0;
    for (const char *p = art; *p; p++) {
        if (*p == '\n') { r++; c = 0; }
        else {
            if (*p != ' ') {
                float x = (c - 7.0f) * 0.16f;
                float y = (r - 4.0f) * 0.24f;
                plot_3d(x, y, 0.0f, A, B, *p);
            }
            c++;
        }
    }
}

int main(int argc, char **argv) {
    VIDEO_Init();
    WPAD_Init();
    rmode = VIDEO_GetPreferredMode(NULL);
    xfb = MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    console_init(xfb, 20, 20, rmode->fbWidth, rmode->xfbHeight, rmode->fbWidth * VI_DISPLAY_PIX_SZ);
    VIDEO_Configure(rmode);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (rmode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

    // Start on Beverages -> Blue Raspberry Slurpee (#112)
    int item = 111;
    int color = 0;
    int topping = 2;
    float A = 0.2f, B = 0.0f;
    float dir = 1.0f;

    printf("\x1b[2J");
    while (1) {
        WPAD_ScanPads();
        u32 down = WPAD_ButtonsDown(0);
        u32 held = WPAD_ButtonsHeld(0);

        if (down & WPAD_BUTTON_HOME) break;
        if (down & WPAD_BUTTON_PLUS)  { item = (item + 1) % TOTAL_ITEMS; topping = 0; }
        if (down & WPAD_BUTTON_MINUS) { item = (item - 1 + TOTAL_ITEMS) % TOTAL_ITEMS; topping = 0; }
        if (down & WPAD_BUTTON_RIGHT) { item = (item + ITEMS_PER_CAT) % TOTAL_ITEMS; topping = 0; }
        if (down & WPAD_BUTTON_LEFT)  { item = (item - ITEMS_PER_CAT + TOTAL_ITEMS) % TOTAL_ITEMS; topping = 0; }
        if (down & WPAD_BUTTON_UP)    color = (color + 1) % NUM_COLORS;
        if (down & WPAD_BUTTON_DOWN)  color = (color - 1 + NUM_COLORS) % NUM_COLORS;
        if (down & WPAD_BUTTON_1)     topping = (topping + 1) % NUM_TOPPINGS;
        if (down & WPAD_BUTTON_2)     topping = (topping - 1 + NUM_TOPPINGS) % NUM_TOPPINGS;
        if (down & WPAD_BUTTON_B)     dir = -dir;

        float speed = (held & WPAD_BUTTON_A) ? 2.8f : 1.0f;
        A += 0.015f * speed * dir;
        B += 0.025f * speed * dir;

        memset(frame_buf, ' ', sizeof(frame_buf));
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) z_buf[i] = -1000.0f;

        draw_shape(item, A, B, topping);

        // Print 3D ASCII frame
        printf("\x1b[H\x1b[40m%s", color_ansi[color]);
        for (int y = 0; y < SCREEN_H; y++) {
            for (int x = 0; x < SCREEN_W; x++) {
                putchar(frame_buf[x + y * SCREEN_W]);
            }
            putchar('\n');
        }

        // Solid blue Wii Donut-style bottom status bar
        int cat = item / ITEMS_PER_CAT;
        const char *obj_name = (item == 111) ? "Slurpee (3D ASCII)" : base_names[item % 10];
        printf("\x1b[44;37;1m");
        printf(" Ultimate Spin Pack v1.0                                        \n");
        printf(" Cat %2d/20: %-10s | #%4d: %-18s              \n", cat + 1, categories[cat], item + 1, obj_name);
        printf(" Color: %-21s | Mod: %-22s \n", color_names[color], topping_names[topping]);
        printf(" +/- Item | L/R Cat | U/D Color | 1/2 Mod | A Turbo | B Flip   \x1b[0m");

        VIDEO_WaitVSync();
    }
    return 0;
}
