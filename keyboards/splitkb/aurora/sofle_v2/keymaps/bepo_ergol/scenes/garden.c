// SPDX-License-Identifier: GPL-2.0-or-later
// Japanese garden: a cherry tree on the left, a torii on the right, one pond. Each key detaches a
// petal; typing fast raises the wind.
#include QMK_KEYBOARD_H
#include "pixel_math.h"
#include "sky.h"

#define POND_Y 92
#define SUBPIXELS 16 // petals move by sixteenths of a pixel
#define PETAL_COUNT 18
#define DRIFTING_PETALS 11
#define FULL_MOON_RADIUS 13

/** Life of a petal set free by a key. */
enum petal_stage {
    PETAL_UNUSED  = 0,
    PETAL_FLYING  = 1,
    PETAL_LANDED  = 2, // from here on, the stage counts the pictures of the ripple it makes
    PETAL_SUNK    = 4,
    PETAL_THE_END = 26,
};

/** A petal set free by a key. */
typedef struct {
    int16_t x, y;  // in sixteenths of a pixel
    uint8_t stage; // see `petal_stage`
} petal_t;

/** A cloud of cherry blossom. */
typedef struct {
    uint8_t x, y, radius;
} blossom_t;

static petal_t petals[PETAL_COUNT];

static const blossom_t blossoms[] = {{4, 28, 7}, {14, 18, 8}, {25, 25, 7}, {13, 33, 7}, {28, 39, 6}, {20, 43, 6}, {3, 44, 6}, {7, 38, 4}};

static const char *const stone_lantern[] = {
    "    #    ",
    "   ###   ",
    " ####### ",
    "#########",
    " #.....# ",
    " #.....# ",
    " #.....# ",
    "  #####  ",
    "    #    ",
    "    #    ",
    "   ###   ",
    "  #####  ",
};

/** Draws a petal. It spins through four poses. */
static void draw_petal(int16_t x, int16_t y, uint8_t pose) {
    canvas_set(x, y, true);
    if (pose == 0) canvas_set(x + 1, y, true);
    if (pose == 1) canvas_set(x + 1, y + 1, true);
    if (pose == 3) canvas_set(x + 1, y - 1, true);
}

/** Draws a cloud of blossom, lit from above, with a rough outline. */
static void draw_blossom(int8_t center_x, int8_t center_y, uint8_t radius) {
    for (int8_t dx = -radius; dx <= radius; dx++) {
        for (int8_t dy = -radius; dy <= radius; dy++) {
            const int16_t x = center_x + dx, y = center_y + dy;
            const int16_t squared_distance = dx * dx + dy * dy * 3 / 2;
            const int16_t roughness        = noise(x * 5 + y * 37) % 8 - 3;
            if (squared_distance > radius * radius + roughness) continue;
            canvas_set(x, y, noise(x * 13 + y * 71) < 190 - dy * 90 / radius);
        }
    }
}

/** Draws a branch, as lines side by side. */
static void draw_branch(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t thickness) {
    for (uint8_t i = 0; i < thickness; i++) canvas_line(x0 + i, y0, x1 + i, y1);
}

/** Draws the cherry tree. The breeze sways every other cloud of blossom. */
static void draw_cherry_tree(uint32_t t) {
    draw_branch(1, POND_Y + 1, 5, 76, 5);
    draw_branch(5, 76, 4, 62, 4);
    draw_branch(4, 62, 10, 48, 3);
    draw_branch(10, 48, 13, 34, 2);
    draw_branch(6, 58, 20, 46, 2);
    draw_branch(20, 46, 28, 41, 1);
    draw_branch(11, 44, 23, 29, 1);
    draw_branch(5, 64, 3, 45, 1);
    for (uint8_t y = 66; y < POND_Y; y += 3) canvas_set(5 + y % 2 * 2, y, false); // bark

    const int8_t sway = sine(t / 30) > 60 ? 1 : 0;
    for (uint8_t i = 0; i < ARRAY_SIZE(blossoms); i++) {
        draw_blossom(blossoms[i].x + (i % 2 ? sway : 0), blossoms[i].y, blossoms[i].radius);
    }
}

/** Draws the stone lantern, with its flickering flame. */
static void draw_lantern(uint32_t t) {
    canvas_sprite(SPRITE(stone_lantern), 20, POND_Y - 12);
    const uint8_t extra_height = noise(t >> 7) % 4 == 0;
    canvas_fill(23, POND_Y - 7 - extra_height, 3, 2 + extra_height, true);
}

/** Draws the bank of the pond. */
static void draw_bank(void) {
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) canvas_fill(x, POND_Y - (x < 12), 1, 2 + noise(x * 3) % 2, true);
}

/** Draws the full moon and its two "seas". */
static void draw_full_moon(void) {
    for (int8_t dx = -FULL_MOON_RADIUS; dx <= FULL_MOON_RADIUS; dx++) {
        for (int8_t dy = -FULL_MOON_RADIUS; dy <= FULL_MOON_RADIUS; dy++) {
            if (dx * dx + dy * dy > 174) continue;
            const bool    in_large_sea = (dx + 4) * (dx + 4) + (dy + 3) * (dy + 3) < 17;
            const bool    in_small_sea = (dx - 5) * (dx - 5) + (dy - 4) * (dy - 4) < 11;
            const uint8_t brightness   = in_large_sea ? 130 : in_small_sea ? 150
                                                                           : 250;
            canvas_set(16 + dx, 43 + dy, brightness > dither_threshold(16 + dx, 43 + dy));
        }
    }
}

/** Draws a cloud that drifts across the moon. */
static void draw_cloud(uint32_t t) {
    const int16_t x = (int16_t)((t / 190) % 80) - 30;
    for (uint8_t i = 0; i < 3; i++) {
        canvas_fill(x + i * 4, 40 + i * 2, 20 - i * 3, 1, false);
        canvas_fill(x + i * 4 + 1, 41 + i * 2, 18 - i * 3, 1, true);
    }
}

/** Draws hills in the distance. */
static void draw_hills(void) {
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        const uint8_t ridge = POND_Y - 8 - sine(x * 5 + 20) / 22;
        for (uint8_t y = ridge; y < POND_Y; y++) canvas_set(x, y, y == ridge ? x % 2 : dither_threshold(x, y) < 26);
    }
}

/** Draws the torii, outlined in black to stand out against the moon. */
static void draw_torii(void) {
    for (uint8_t y = 56; y < POND_Y; y++) { // the two pillars lean inwards
        const int8_t lean         = (y - 56) / 18;
        const int8_t pillars_x[2] = {7 - lean, 22 + lean};
        for (uint8_t i = 0; i < 2; i++) {
            canvas_fill(pillars_x[i] - 1, y, 5, 1, false);
            canvas_fill(pillars_x[i], y, 3, 1, true);
        }
    }
    canvas_fill(3, 63, 26, 5, false); // lower beam
    canvas_fill(4, 64, 24, 3, true);
    canvas_fill(15, 58, 3, 6, true);            // central post
    for (int8_t x = 0; x < SCREEN_WIDTH; x++) { // upper beam, raised at both ends
        const int8_t  bend = abs(x * 2 - 31) / 9;
        const uint8_t y    = 54 - (bend > 1 ? bend - 1 : 0);
        canvas_fill(x, y - 1, 1, 7, false);
        canvas_fill(x, y, 1, 3, true);
        if (x > 2 && x < 29) canvas_set(x, y + 4, true);
    }
}

/** Draws petals carried by the breeze from one screen to the other. */
static void draw_drifting_petals(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    for (uint8_t i = 0; i < DRIFTING_PETALS; i++) {
        const int16_t x = (int16_t)((t / (34 + i) + i * 31) % 100) - 14 - frame->panorama_x;
        const int16_t y = 14 + (int16_t)((t / (58 + i * 3) + i * 23) % 78) + sine(t / 9 + i * 60) / 40;
        if (y < POND_Y) draw_petal(x, y, (t / 160 + i) % 4);
    }
}

/** Draws the pond and what it reflects. */
static void draw_pond(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    for (uint8_t y = POND_Y + (frame->is_left ? 3 : 1); y < STATUS_LINE_Y; y++) {
        const uint8_t depth      = y - POND_Y;
        const int8_t  ripple     = sine(depth * 38 - t / 8) / 100;
        const int16_t mirrored_y = POND_Y - 1 - depth * 5 / 2;
        const bool    shows_moon = !frame->is_left && depth > 3 && depth % 3 == 0;
        const uint8_t moon_width = 2 + (noise(depth + (t >> 8)) & 5);
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            const bool is_reflection = depth % 2 && canvas_get(x + ripple, mirrored_y) && dither_threshold(x, y) < 210 - depth * 6;
            const bool is_moonlight  = shows_moon && abs(x - 16 + ripple * 2) < moon_width;
            canvas_set(x, y, is_reflection || is_moonlight);
        }
    }
}

/** Draws a carp that swims across both screens. */
static void draw_carp(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    const int16_t  x = (int16_t)((t / 85) % 130) - 28 - frame->panorama_x, y = 104 + sine(t / 40) / 45;
    for (int8_t i = -7; i <= 5; i++) { // from tail to head
        const int8_t sway           = sine(i * 14 - t / 5) * (6 - i) / 900;
        const int8_t half_thickness = i > 3 ? 1 : i > -3 ? 2
                                              : i > -6   ? 1
                                                         : 2;
        canvas_fill(x + i, y + sway - half_thickness, 1, half_thickness * 2 + 1, false);
        canvas_fill(x + i, y + sway - half_thickness / 2, 1, half_thickness, true);
        const bool has_fin = i == 0 || i == -1;
        if (has_fin) canvas_set(x + i, y + sway + ((t >> 9) & 1 ? 2 : -2), true);
    }
}

/** Draws the ripple left by a petal on the water. */
static void draw_ripple(const petal_t *petal, uint8_t rank) {
    const int16_t x = petal->x / SUBPIXELS, y = petal->y / SUBPIXELS;
    const uint8_t radius = petal->stage / 3;
    for (int8_t dx = -radius; dx <= radius; dx++) {
        const int8_t height    = (radius * radius - dx * dx) * 2 / (radius * 5 + 1);
        const bool   is_dotted = radius >= 6; // it fades as it widens
        if (is_dotted && (dx + rank) % 2 == 0) continue;
        canvas_set(x + dx, y + height, true);
        canvas_set(x + dx, y - height, true);
    }
}

/** Moves a petal one picture forward, and draws it. */
static void animate_petal(petal_t *petal, uint8_t rank, const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    if (petal->stage == PETAL_FLYING) {
        const int16_t landing_y = (POND_Y + 4 + (rank * 5) % 16) * SUBPIXELS;
        petal->y += 9 + rank % 4 * 2;
        petal->x += 3 + frame->activity->energy / 14 + sine(t / 7 + rank * 50) / 11;
        if (petal->x > SCREEN_WIDTH * SUBPIXELS) {
            petal->stage = PETAL_UNUSED;
        } else if (petal->y >= landing_y) {
            petal->stage = PETAL_LANDED;
        } else {
            draw_petal(petal->x / SUBPIXELS, petal->y / SUBPIXELS, (t / 120 + rank) % 4);
        }
        return;
    }
    draw_ripple(petal, rank);
    if (petal->stage < PETAL_SUNK) draw_petal(petal->x / SUBPIXELS, petal->y / SUBPIXELS, 0);
    petal->stage = petal->stage < PETAL_THE_END ? petal->stage + 1 : PETAL_UNUSED;
}

/** Draws the scene. */
static void draw_garden(const scene_frame_t *frame) {
    draw_stars(frame->is_left ? 10 : 130, frame->is_left ? 12 : 16, 74, frame->time);
    if (frame->is_left) {
        draw_cherry_tree(frame->time);
        draw_lantern(frame->time);
        draw_bank();
    } else {
        draw_full_moon();
        draw_cloud(frame->time);
        draw_hills();
        draw_torii();
    }
    draw_drifting_petals(frame);
    draw_pond(frame);
    draw_carp(frame);
    for (uint8_t i = 0; i < PETAL_COUNT; i++) {
        if (petals[i].stage != PETAL_UNUSED) animate_petal(&petals[i], i, frame);
    }
}

/** Sets a petal free, from the tree on the left or from the wind on the right. */
static void release_petal(const scene_frame_t *frame, uint8_t x, uint8_t row) {
    static uint8_t next    = 0;
    const uint8_t  random  = noise(frame->activity->key_count);
    const int16_t  start_x = frame->is_left ? x : x / 2;
    const int16_t  start_y = frame->is_left ? 18 + random % 26 : 8 + random % 30;

    petals[next] = (petal_t){start_x * SUBPIXELS, start_y * SUBPIXELS, PETAL_FLYING};
    next         = (next + 1) % PETAL_COUNT; // the oldest one gives way
}

const scene_t garden_scene = {.draw = draw_garden, .on_key = release_petal};
