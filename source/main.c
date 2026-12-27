#include <grrlib.h>
#include <stdlib.h>
#include <math.h>
#include <wiiuse/wpad.h>
#include "objects_data.h"

#define BG_COLOR 0x101028FF

static void draw_mod(float cx, float cy, float radius, float angle, const ModItem* m) {
    if (m->style == 0) return;
    float rad = angle * 0.01745329f;

    if (m->style == 1 || m->style == 4) {
        for (int i = 0; i < 8; i++) {
            float a = rad + i * (6.28318f / 8.0f);
            float tx = cx + cosf(a) * (radius * 0.58f);
            float ty = cy + sinf(a) * (radius * 0.58f);
            u32 col = (m->style == 4) ? ((i % 2 == 0) ? 0xFF55AAFF : 0xFFEE00FF) : m->col;
            GRRLIB_Circle(tx, ty, radius * 0.10f, col, 1);
        }
    }
    if (m->style == 2 || m->style == 4) {
        GRRLIB_Circle(cx, cy, radius * 0.24f, m->col, 1);
    }
    if (m->style == 3 || m->style == 4) {
        GRRLIB_Circle(cx, cy, radius * 0.85f, m->col, 0);
        GRRLIB_Circle(cx, cy, radius * 0.80f, m->col, 0);
    }
}

static void draw_object(const SpinObject* obj, const ColorTheme* c, float cx, float cy, float angle, float radius, int mod_idx) {
    float rad = angle * 0.01745329f;

    if (obj->shape == 0 || obj->shape == 7) {
        GRRLIB_Circle(cx, cy, radius, c->c1, 1);
        GRRLIB_Circle(cx, cy, radius * 0.72f, c->c2, 1);
        if (obj->shape == 7) GRRLIB_Circle(cx, cy, radius * 0.22f, BG_COLOR, 1);
    } else if (obj->shape == 1 || obj->shape == 4) {
        GRRLIB_Rectangle(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, c->c1, 1);
        GRRLIB_Rectangle(cx - radius * 0.78f, cy - radius * 0.78f, radius * 1.56f, radius * 1.56f, c->c2, 1);
        if (obj->shape == 4) {
            for (int i = -1; i <= 1; i++) {
                GRRLIB_Rectangle(cx - radius * 0.75f, cy + i * radius * 0.35f - 4, radius * 1.5f, 8, c->c3, 1);
                GRRLIB_Rectangle(cx + i * radius * 0.35f - 4, cy - radius * 0.75f, 8, radius * 1.5f, c->c3, 1);
            }
        }
    } else if (obj->shape == 2) {
        GRRLIB_Circle(cx, cy, radius, c->c1, 1);
        GRRLIB_Circle(cx, cy, radius * 0.45f, BG_COLOR, 1);
        GRRLIB_Circle(cx, cy, radius * 0.80f, c->c3, 0);
    } else {
        int points = (obj->shape == 3) ? 4 : (obj->shape == 5 ? 3 : 6);
        GRRLIB_Circle(cx, cy, radius * 0.85f, c->c1, 1);
        for (int i = 0; i < points; i++) {
            float a = rad + i * (6.28318f / points);
            GRRLIB_Circle(cx + cosf(a) * (radius * 0.78f), cy + sinf(a) * (radius * 0.78f), radius * 0.25f, c->c3, 1);
        }
        GRRLIB_Circle(cx, cy, radius * 0.45f, c->c2, 1);
    }

    float hx = cx + cosf(rad) * (radius * 0.65f);
    float hy = cy + sinf(rad) * (radius * 0.65f);
    GRRLIB_Circle(hx, hy, radius * 0.08f, 0xFFFFFFFF, 1);

    const ModItem* m = obj->is_food ? &FOOD_TOPPINGS[mod_idx] : &SPECIAL_MODS[mod_idx];
    draw_mod(cx, cy, radius, angle, m);
}

int main(void) {
    GRRLIB_Init();
    WPAD_Init();

    int cur_cat = 0, cur_local = 0, color_idx = 0, mod_idx = 0;
    float angle = 0.0f, dir = 1.0f;

    while (1) {
        WPAD_ScanPads();
        u32 down = WPAD_ButtonsDown(0);
        u32 held = WPAD_ButtonsHeld(0);

        if (down & WPAD_BUTTON_HOME) break;
        if (down & WPAD_BUTTON_RIGHT) { cur_cat = (cur_cat + 1) % NUM_CATEGORIES; cur_local = 0; }
        if (down & WPAD_BUTTON_LEFT)  { cur_cat = (cur_cat - 1 + NUM_CATEGORIES) % NUM_CATEGORIES; cur_local = 0; }
        if (down & WPAD_BUTTON_PLUS)  cur_local = (cur_local + 1) % OBJS_PER_CAT;
        if (down & WPAD_BUTTON_MINUS) cur_local = (cur_local - 1 + OBJS_PER_CAT) % OBJS_PER_CAT;
        if (down & WPAD_BUTTON_UP)    color_idx = (color_idx + 1) % NUM_COLORS;
        if (down & WPAD_BUTTON_DOWN)  color_idx = (color_idx - 1 + NUM_COLORS) % NUM_COLORS;
        if (down & WPAD_BUTTON_2)     mod_idx = (mod_idx + 1) % NUM_MODS;
        if (down & WPAD_BUTTON_1)     mod_idx = (mod_idx - 1 + NUM_MODS) % NUM_MODS;
        if (down & WPAD_BUTTON_B)     dir = -dir;

        float speed = (held & WPAD_BUTTON_A) ? 8.0f : 2.2f;
        angle += speed * dir;
        if (angle >= 360.0f) angle -= 360.0f;
        if (angle < 0.0f) angle += 360.0f;

        float pulse = 1.0f + sinf(angle * 0.05f) * 0.04f;
        int obj_idx = cur_cat * OBJS_PER_CAT + cur_local;

        GRRLIB_FillScreen(BG_COLOR);
        GRRLIB_Circle(320.0f, 240.0f, 155.0f * pulse, 0x252545FF, 1);
        draw_object(&OBJECTS[obj_idx], &COLORS[color_idx], 320.0f, 240.0f, angle, 125.0f * pulse, mod_idx);
        GRRLIB_Render();
    }

    GRRLIB_Exit();
    return 0;
}
