// SPDX-License-Identifier: GPL-2.0-or-later
// Northern lights over mountains, a cabin and a lake. Each key lights a ray of the aurora.
#include QMK_KEYBOARD_H
#include "pixel_math.h"
#include "sky.h"

#define LAKE_Y 88 // edge of the lake
#define VEIL_COUNT 2
#define STAR_COUNT 20
#define BIG_STAR_COUNT 2
#define SMOKE_PUFFS 12
#define MAX_BRIGHTNESS 235

/**
 * One curtain of the aurora, seen in one column of pixels. It is prepared once per column:
 * divisions are slow on the RP2040, and none is left in the loop over the pixels.
 */
typedef struct {
    int16_t  bottom;          // height of the lower edge
    int16_t  length;          // length of the ray above it
    uint32_t gain;            // strength of the ray over its squared length, in 1/65536
    uint8_t  edge_brightness; // brightness of the lower edge
} veil_t;

static const char *const fir_tree[] = {
    "     #     ",
    "    ###    ",
    "    .##    ",
    "   #.##    ",
    "   ..###   ",
    "  #..####  ",
    "    .##    ",
    "   #.###   ",
    "  #..####  ",
    " #...##### ",
    "   #.###   ",
    "  #..####  ",
    " #...##### ",
    "#....######",
    "    .#     ",
    "    .#     ",
};

static const char *const cabin[] = {
    "       #       ",
    "      ###      ",
    "     ##.##     ",
    "    ##...##    ",
    "   ##.....##   ",
    "  ##.......##  ",
    " ##.........## ",
    "  #.........#  ",
    "  #..###.##.#  ",
    "  #..#.#.##.#  ",
    "  #..###.##.#  ",
    "  #......##.#  ",
};

/** Works out one curtain for a column. Its lower edge waves slowly, and rays slide along it. */
static veil_t prepare_veil(uint8_t veil, uint8_t x, const scene_frame_t *frame) {
    const uint32_t t       = frame->time;
    const int16_t  px      = x + frame->panorama_x;
    const uint8_t  energy  = frame->activity->energy;
    const bool     is_rear = veil == 1; // higher, shorter and dimmer

    const int16_t slow_wave = sine(px * (is_rear ? 4 : 3) + t / (is_rear ? 26 : 34) + veil * 90) / 12;
    const int16_t fold      = sine(px * 11 - t / 21) / 36;
    const int16_t length    = (is_rear ? 18 : 24) + energy / 8 + sine(px * 6 + t / 23 + veil * 60) / 14;

    const int16_t drift = sine(px * 5 + t / 40) / 3;
    int16_t       ray   = 118 + sine(px * 27 + drift + t / 8 + veil * 40) * 3 / 4 + sine(px * 45 - t / 11) / 3;
    ray += frame->activity->column_glow[x] * 2 / 3 + energy / 5 - (is_rear ? 50 : 0);
    ray = MAX(0, MIN(ray, 400));

    return (veil_t){
        .bottom          = (is_rear ? 34 : 59) + slow_wave + fold,
        .length          = length,
        .gain            = (uint32_t)ray * 65536 / (length * length),
        .edge_brightness = MIN(255, ray / 2),
    };
}

/** Brightness of the sky at a height: bright at the lower edge of each curtain, fading upwards. */
static uint8_t veil_brightness(const veil_t veils[VEIL_COUNT], int16_t y) {
    uint16_t total = 0;
    for (uint8_t i = 0; i < VEIL_COUNT; i++) {
        const int16_t height = veils[i].bottom - y;
        if (height < -2 || height >= veils[i].length) continue;
        if (height < 0) {
            total += veils[i].edge_brightness >> (-height - 1);
        } else {
            const uint32_t remaining = veils[i].length - height;
            total += (remaining * remaining * veils[i].gain) >> 16;
        }
    }
    return MIN(total, MAX_BRIGHTNESS);
}

/** Height of the near mountains: two peaks, mostly on the left. */
static uint8_t near_ridge(int16_t px) {
    const int16_t from_first = px - 11, from_second = px - 29;
    const int16_t first  = 23 - (from_first < 0 ? -from_first * 5 / 4 : from_first);
    const int16_t second = 16 - (from_second < 0 ? -from_second : from_second * 5 / 4);
    return LAKE_Y - MAX(2, MAX(first, second));
}

/** Height of the distant mountains. */
static uint8_t far_ridge(int16_t px) {
    return LAKE_Y - 14 - sine(px * 5 + 10) / 22 - sine(px * 13) / 40;
}

/** Tells whether a point of the near mountains is covered with snow, which runs down the lit side. */
static bool is_snow(int16_t px, uint8_t depth, uint8_t ridge) {
    const bool is_lit_side = (px > 11 && px < 22) || px > 29;
    const bool is_high     = ridge < LAKE_Y - 7;
    if (depth == 0) return true;
    if (!is_lit_side) return depth < 2;
    return is_high && depth < 8 && (px + depth * 2) % 5 == 0;
}

/** Draws stars, two of them big ones that shine now and then. */
static void draw_night_stars(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    for (uint8_t i = 0; i < STAR_COUNT; i++) {
        const uint8_t star = i + (frame->is_left ? 0 : 50);
        const uint8_t x = noise(star * 7) % SCREEN_WIDTH, y = noise(star * 13 + 5) % 62;
        if (((t >> 7) + noise(star * 3)) % 29 < 2) continue; // twinkling
        canvas_set(x, y, true);
        const bool is_shining = i < BIG_STAR_COUNT && ((t >> 8) + i * 9) % 18 < 3;
        if (is_shining) {
            canvas_fill(x - 1, y, 3, 1, true);
            canvas_fill(x, y - 1, 1, 3, true);
        }
    }
}

/** Draws the aurora and, in front of it, the mountains. */
static void draw_sky_and_mountains(const scene_frame_t *frame) {
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        const int16_t px  = x + frame->panorama_x;
        const uint8_t far = far_ridge(px), near = near_ridge(px);
        const veil_t  veils[VEIL_COUNT] = {prepare_veil(0, x, frame), prepare_veil(1, x, frame)};
        for (uint8_t y = 0; y < LAKE_Y; y++) {
            if (y >= near) {
                canvas_set(x, y, is_snow(px, y - near, near));
            } else if (y >= far) {
                canvas_set(x, y, y == far && x % 2); // a dotted ridge, lost in the haze
            } else if (veil_brightness(veils, y) > dither_threshold(x, y)) {
                canvas_set(x, y, true);
            }
        }
    }
}

/** Draws a crescent moon, with a dark ring that detaches it from the aurora. */
static void draw_moon(void) {
    for (int8_t dx = -7; dx <= 7; dx++) {
        for (int8_t dy = -7; dy <= 7; dy++) {
            const int16_t squared_distance = dx * dx + dy * dy;
            if (squared_distance > 50) continue;
            const bool is_shadow = (dx + 3) * (dx + 3) + (dy + 2) * (dy + 2) <= 21;
            canvas_set(23 + dx, 10 + dy, squared_distance <= 27 && !is_shadow);
        }
    }
}

/** Draws the smoke rising from the chimney. */
static void draw_smoke(uint32_t t) {
    for (uint8_t i = 0; i < SMOKE_PUFFS; i++) {
        const int8_t  x = 22 + sine(t / 10 + i * 22) * (i + 2) / 420 + i / 5;
        const uint8_t y = LAKE_Y - 12 - i * 2 - (t >> 6 & 1);
        canvas_set(x, y, true);
        if (i < 8) canvas_set(x + i % 2, y - 1, true);
    }
}

/** Draws the cabin between two fir trees, with a light that flickers. */
static void draw_shore(uint32_t t) {
    draw_smoke(t);
    canvas_sprite(SPRITE(cabin), 12, LAKE_Y - 12);
    canvas_fill(21, LAKE_Y - 12, 2, 3, true); // chimney
    const bool light_flickers = (t >> 6) % 47 == 0;
    if (light_flickers) canvas_fill(17, LAKE_Y - 4, 3, 3, false);
    canvas_sprite(SPRITE(fir_tree), -1, LAKE_Y - 16);
    canvas_sprite(SPRITE(fir_tree), 25, LAKE_Y - 14);
}

/** Tells whether the sky is reflected at a point of the lake. The average of a few pixels turns it into a dash. */
static bool is_reflection(uint8_t x, uint8_t y, uint8_t depth, int8_t ripple, uint32_t t) {
    const int16_t mirrored_y = LAKE_Y - 2 - depth * 3;
    uint8_t       lit        = 0;
    for (int8_t offset = -2; offset <= 2; offset++) lit += canvas_get(x + ripple + offset, mirrored_y);
    return lit * 50 > 70 + depth * 3 + (noise(x / 3 + y * 5 + (t >> 9)) >> 1);
}

/** Tells whether a point belongs to the path of light under the moon. */
static bool is_moon_path(uint8_t x, uint8_t depth, uint32_t t) {
    if (depth <= 1 || depth % 3) return false;
    const int8_t half_width = 1 + noise(depth + (t >> 7)) % 4;
    const int8_t center     = 23 + sine(depth * 40 + t / 5) / 80;
    return x >= center - half_width && x <= center + half_width;
}

/** Draws the lake: every other line reflects the sky, stretched by the ripples. */
static void draw_lake(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    canvas_fill(0, LAKE_Y, SCREEN_WIDTH, 1, true);
    for (uint8_t y = LAKE_Y + 1; y < STATUS_LINE_Y; y++) {
        const uint8_t depth  = y - LAKE_Y;
        const int8_t  ripple = sine(depth * 30 - t / 7) * (depth + 4) / 900;
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            const bool is_lit = (depth % 2 && is_reflection(x, y, depth, ripple, t)) || (!frame->is_left && is_moon_path(x, depth, t));
            canvas_set(x, y, is_lit);
        }
    }
}

/** Draws the scene. */
static void draw_aurora(const scene_frame_t *frame) {
    draw_night_stars(frame);
    draw_sky_and_mountains(frame);
    if (!frame->is_left) {
        draw_moon();
        draw_shore(frame->time);
    }
    draw_shooting_star(frame);
    draw_lake(frame);
}

const scene_t aurora_scene = {.draw = draw_aurora}; // keys act through the glow of the columns
