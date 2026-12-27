#include <grrlib.h>
#include <stdlib.h>
#include <math.h>
#include <wiiuse/wpad.h>
#include "music_player.h"

#define BG_COLOR     0x1A1A2EFF
#define NUM_OBJECTS  10
#define NUM_TOPPINGS 22 // 0=Plain, 1..20=Toppings/Styles, 21=Everything!

static const u32 TOP_COLORS[21] = {
    0x00000000,
    0x5C2C06DD, 0x3949ABFF, 0xE53935FF, 0xFFF59DFF, 0xFFFFFFFF,
    0x3E2723FF, 0xFF4081FF, 0xD87D1BDD, 0xFFB300AA, 0xC68642EE,
    0x2B140ADD, 0xFFFFFFCC, 0xC2185BFF, 0x1A0F2EFF, 0xF3E5F5FF,
    0xFFF8E1FF, 0x8D271EFF, 0xFFA000FF, 0xFFB74DFF, 0x7CB342FF
};

static const u32 TOP_ACCENTS[21] = {
    0x00000000,
    0x8D6E63FF, 0x9FA8DAFF, 0xFFCDD2FF, 0xFFEE58FF, 0xE0E0E0FF,
    0x795548FF, 0x00E5FFFF, 0xFFCA28FF, 0xFFE082FF, 0xD7CCC8FF,
    0x5D4037FF, 0xECEFF1FF, 0xF06292FF, 0x7E57C2FF, 0xFFFFFFFF,
    0xFFECB3FF, 0xE57373FF, 0xFFE082FF, 0xFFE0B2FF, 0xDCEDC8FF
};

static void draw_orbit(float cx, float cy, float angle, float dist, float r, u32 color, int count, float phase) {
    for (int i = 0; i < count; i++) {
        float a = angle + phase + (i * (6.283185f / (float)count));
        GRRLIB_Circle(cx + cosf(a) * dist, cy + sinf(a) * dist, r, color, 1);
    }
}

static void draw_generic_topping(float cx, float cy, float angle, float radius, int t) {
    float cos_a = cosf(angle);
    float sin_a = sinf(angle);

    if (t == 0) return;

    if (t == 21) { // Everything Mode: all 20 toppings at once
        GRRLIB_Circle(cx, cy, radius * 0.65f, 0xFFB30044, 1);
        for (int i = 1; i <= 20; i++) {
            float a = angle + ((i - 1) * (6.283185f / 20.0f));
            float dist = (i % 2 == 0) ? radius * 0.58f : radius * 0.42f;
            float px = cx + cosf(a) * dist;
            float py = cy + sinf(a) * dist;
            GRRLIB_Circle(px, py, 8.0f, TOP_COLORS[i], 1);
            GRRLIB_Circle(px - 2.0f, py - 2.0f, 3.0f, TOP_ACCENTS[i], 1);
        }
        return;
    }

    u32 col = TOP_COLORS[t];
    u32 acc = TOP_ACCENTS[t];
    int pattern = t % 4;

    if (pattern == 1) {
        GRRLIB_Circle(cx + 12 * cos_a, cy + 12 * sin_a, radius * 0.28f, col, 1);
        GRRLIB_Circle(cx - 18 * cos_a, cy + 14 * sin_a, radius * 0.20f, col, 1);
        GRRLIB_Circle(cx + 6 * cos_a,  cy - 18 * sin_a, radius * 0.16f, acc, 1);
    } else if (pattern == 2) {
        draw_orbit(cx, cy, angle, radius * 0.50f, 11.0f, col, 6, 0.2f * t);
        draw_orbit(cx, cy, angle, radius * 0.50f, 4.5f,  acc, 6, 0.2f * t + 0.08f);
    } else if (pattern == 3) {
        GRRLIB_Circle(cx, cy, radius * 0.32f, col, 1);
        draw_orbit(cx, cy, angle, radius * 0.18f, 12.0f, acc, 4, 0.3f * t);
    } else {
        draw_orbit(cx, cy, angle, radius * 0.38f, 6.0f, col, 8, 0.1f * t);
        draw_orbit(cx, cy, angle, radius * 0.62f, 5.5f, acc, 10, 0.3f * t);
    }
}

static void draw_object(int obj, float cx, float cy, float angle, float radius, int topping) {
    float cos_a = cosf(angle);
    float sin_a = sinf(angle);

    switch (obj) {
        case 0: // 1. Waffle
            GRRLIB_Circle(cx, cy, radius, 0xC67C2BFF, 1);
            GRRLIB_Circle(cx, cy, radius - 10.0f, 0xF4B44BFF, 1);
            for (int gx = -2; gx <= 2; gx++) {
                for (int gy = -2; gy <= 2; gy++) {
                    float lx = gx * 28.0f, ly = gy * 28.0f;
                    if (lx * lx + ly * ly > (radius - 28.0f) * (radius - 28.0f)) continue;
                    GRRLIB_Circle(cx + (lx * cos_a - ly * sin_a), cy + (lx * sin_a + ly * cos_a), 8.0f, 0x9C5510FF, 1);
                }
            }
            draw_generic_topping(cx, cy, angle, radius, topping);
            GRRLIB_Rectangle(cx - 14, cy - 14, 28, 28, 0xFFEE58FF, 1);
            break;

        case 1: // 2. Pizza
            GRRLIB_Circle(cx, cy, radius, 0xD48A3BFF, 1);
            GRRLIB_Circle(cx, cy, radius - 14.0f, 0xE53935FF, 1);
            GRRLIB_Circle(cx, cy, radius - 20.0f, 0xFFCA28FF, 1);
            draw_generic_topping(cx, cy, angle, radius, topping);
            break;

        case 2: // 3. Taco
            GRRLIB_Circle(cx, cy, radius * 0.92f, 0xFBC02DFF, 1);
            GRRLIB_Circle(cx, cy, radius * 0.72f, 0x7CB342FF, 1);
            GRRLIB_Circle(cx, cy, radius * 0.56f, 0x6D4C41FF, 1);
            draw_generic_topping(cx, cy, angle, radius, topping);
            break;

        case 3: // 4. Rubber Duck (classic, no toppings)
            GRRLIB_Circle(cx, cy, radius * 0.85f, 0xFFEE58FF, 1);
            GRRLIB_Circle(cx + cos_a * (radius * 0.65f), cy + sin_a * (radius * 0.65f), 22.0f, 0xFF9800FF, 1);
            GRRLIB_Circle(cx + cos_a * 28.0f - sin_a * 24.0f, cy + sin_a * 28.0f + cos_a * 24.0f, 8.0f, 0x000000FF, 1);
            break;

        case 4: // 5. Disco Ball
            GRRLIB_Circle(cx, cy, radius, 0xB0BEC5FF, 1);
            draw_orbit(cx, cy, angle, radius * 0.35f, 12.0f, 0xFFFFFFFF, 6, 0.0f);
            draw_orbit(cx, cy, angle, radius * 0.65f, 11.0f, 0x78909CFF, 10, 0.3f);
            draw_generic_topping(cx, cy, angle, radius, topping);
            break;

        case 5: // 6. Pancake Stack
            GRRLIB_Circle(cx, cy, radius, 0xC67C2BFF, 1);
            GRRLIB_Circle(cx, cy, radius - 10.0f, 0xE5A04CFF, 1);
            GRRLIB_Circle(cx, cy, radius - 26.0f, 0xF4B44BFF, 1);
            draw_generic_topping(cx, cy, angle, radius, topping);
            GRRLIB_Rectangle(cx - 14, cy - 14, 28, 28, 0xFFF59DFF, 1);
            break;

        case 6: // 7. Burger
            GRRLIB_Circle(cx, cy, radius, 0xE6A15CFF, 1);
            GRRLIB_Circle(cx, cy, radius * 0.80f, 0x5D4037FF, 1);
            GRRLIB_Circle(cx, cy, radius * 0.70f, 0xFFCA28FF, 1);
            draw_generic_topping(cx, cy, angle, radius, topping);
            break;

        case 7: // 8. Ice Cream Scoop
            GRRLIB_Circle(cx, cy, radius, 0xFFF8E1FF, 1);
            draw_orbit(cx, cy, angle, radius * 0.72f, 22.0f, 0xFFECB3FF, 6, 0.0f);
            draw_generic_topping(cx, cy, angle, radius, topping);
            break;

        case 8: // 9. Cookie
            GRRLIB_Circle(cx, cy, radius, 0xD2A679FF, 1);
            GRRLIB_Circle(cx, cy, radius - 8.0f, 0xE6BE8AFF, 1);
            draw_generic_topping(cx, cy, angle, radius, topping);
            break;

        case 9: // 10. Cupcake
            GRRLIB_Circle(cx, cy, radius, 0x8D6E63FF, 1);
            GRRLIB_Circle(cx, cy, radius - 12.0f, 0xF48FB1FF, 1);
            GRRLIB_Circle(cx, cy, radius - 28.0f, 0xF8BBD0FF, 1);
            draw_generic_topping(cx, cy, angle, radius, topping);
            GRRLIB_Circle(cx, cy, 14.0f, 0xE53935FF, 1);
            GRRLIB_Circle(cx - 4.0f, cy - 4.0f, 4.0f, 0xFFCDD2FF, 1);
            break;
    }
}

int main(void) {
    GRRLIB_Init();
    WPAD_Init();
    music_init();
    music_play("sd:/apps/ultimate-spin-pack-wii/music.ogg", 0.0);

    float angle = 0.0f;
    float spin_speed = 0.04f;
    float dir = 1.0f;
    int cur_obj = 0;
    int topping = 0;

    while (1) {
        WPAD_ScanPads();
        u32 down = WPAD_ButtonsDown(0);
        u32 held = WPAD_ButtonsHeld(0);

        if (down & WPAD_BUTTON_HOME) {
            music_fade_to(0, 12);
            break;
        }
        if (down & WPAD_BUTTON_PLUS)  cur_obj = (cur_obj + 1) % NUM_OBJECTS;
        if (down & WPAD_BUTTON_MINUS) cur_obj = (cur_obj + NUM_OBJECTS - 1) % NUM_OBJECTS;
        if (down & WPAD_BUTTON_1)     topping = (topping + 1) % NUM_TOPPINGS;
        if (down & WPAD_BUTTON_2)     topping = (topping + NUM_TOPPINGS - 1) % NUM_TOPPINGS;
        if (down & WPAD_BUTTON_B)     dir = -dir;
        if (down & WPAD_BUTTON_UP)    music_set_volume(music_get_volume() + 20);
        if (down & WPAD_BUTTON_DOWN)  music_set_volume(music_get_volume() - 20);

        float target_speed = (held & WPAD_BUTTON_A) ? 0.22f : 0.04f;
        spin_speed += (target_speed - spin_speed) * 0.1f;
        angle += spin_speed * dir;

        double t = music_get_time_sec();
        float pulse = 1.0f + 0.05f * sinf((float)t * 8.0f);

        music_update();
        GRRLIB_FillScreen(BG_COLOR);

        GRRLIB_Circle(320.0f, 240.0f, 155.0f * pulse, 0x252545FF, 1);
        draw_object(cur_obj, 320.0f, 240.0f, angle, 125.0f * pulse, topping);

        GRRLIB_Render();
    }

    music_stop();
    GRRLIB_Exit();
    return 0;
}
