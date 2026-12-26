// SPDX-License-Identifier: GPL-2.0-or-later
// Forest at night. Each key releases a firefly; they go out one by one when the user stops. The
// owl on the left and the deer on the right notice the typing.
#include QMK_KEYBOARD_H
#include "pixel_math.h"
#include "sky.h"

#define MEADOW_Y 110 // the ground
#define SUBPIXELS 16 // fireflies move by sixteenths of a pixel
#define FIREFLY_COUNT 22
#define WANDERING_FIREFLIES 3
#define FADING_LIFE 60 // a firefly dims during its last pictures
#define GRASS_BLADES 13

#define OWL_X 14
#define OWL_Y 29
#define OWL_ALERT_ENERGY 60 // above this typing energy, the owl looks around
#define DEER_X 6
#define DEER_Y (MEADOW_Y - 23)
#define DEER_ALERT_ENERGY 50 // above this typing energy, the deer raises its head

/** A firefly released by a key. */
typedef struct {
    int16_t  x, y; // in sixteenths of a pixel
    uint16_t life; // pictures left, 0 when unused
} firefly_t;

static firefly_t fireflies[FIREFLY_COUNT];

static const char *const deer_looking_up[] = {
    "#  #  # #              ",
    "## #  ###              ",
    " ###  ##               ",
    "  ## ##                ",
    " ######                ",
    "##.####                ",
    "########               ",
    "  #######              ",
    "    #####              ",
    "    ######             ",
    "    ###########        ",
    "    #################  ",
    "     ################# ",
    "     ################ #",
    "     ################  ",
    "     ###############   ",
    "     ######  #######   ",
    "     ## ##    ### ##   ",
    "     ## #      ## ##   ",
    "     #  #      #  #    ",
    "     #  #      #  #    ",
    "     #  #      #  #    ",
    "     ## ##     ## ##   ",
};

static const char *const deer_grazing[] = {
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "          ##########   ",
    "       ##############  ",
    "     ################# ",
    "    ################ # ",
    "   #################   ",
    "  ##### ############   ",
    "  ####  #####  ####### ",
    " ####    ## ##  ### ## ",
    " ###     ## #    ## ## ",
    "#####    #  #    #  #  ",
    "######   #  #    #  #  ",
    "##.###   #  #    #  #  ",
    " ####   ## ##   ## ##  ",
};

static const char *const owl[] = {
    "#.......#",
    "##.....##",
    "#########",
    "#...#...#",
    "#...#...#",
    "####.####",
    "#.##.##.#",
    "##.#.#.##",
    "#.##.##.#",
    ".#######.",
    " ..#.#.. ",
};

/** Draws a glow of light. The stronger, the wider. */
static void draw_glow(int16_t x, int16_t y, uint8_t strength) {
    if (strength < 40) return;
    canvas_set(x, y, true);
    if (strength < 90) return;
    for (int8_t side = -1; side <= 1; side += 2) {
        canvas_set(x + side, y, true);
        canvas_set(x, y + side, true);
        if (strength <= 215) continue;
        canvas_set(x + 3 * side, y, true); // a halo, at its brightest
        canvas_set(x, y + 3 * side, true);
        canvas_set(x + 2 * side, y + 2 * side, true);
        canvas_set(x + 2 * side, y - 2 * side, true);
    }
}

/** Draws a line of fir trees in the distance, lost in a mist that thickens near the ground. */
static void draw_misty_forest(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        const int16_t px                 = x + frame->panorama_x;
        const uint8_t distance_from_tip  = abs((px + 3) % 9 - 4);
        const uint8_t tree_height_change = noise((px + 3) / 9 + 5) & 15;
        const uint8_t top                = 50 + distance_from_tip * 3 + tree_height_change - (distance_from_tip & 1);
        for (uint8_t y = top; y < MEADOW_Y; y++) {
            const int16_t mist = MIN(46, (y - 72) * 3) + sine(px * 6 + t / 60 + y * 5) / 5 + sine(px * 11 - t / 90) / 7;
            canvas_set(x, y, y == top || mist > dither_threshold(x, y));
        }
    }
}

/** Draws the big tree and its branch. */
static void draw_old_tree(void) {
    for (uint8_t y = 0; y < MEADOW_Y; y++) {
        const uint8_t roots      = y > 92 ? (y - 92) / 3 : 0;
        const uint8_t half_width = 9 + roots - (y < 40 ? 1 : 0) + (noise(y / 5) & 1);
        canvas_fill(0, y, half_width, 1, false);
        canvas_set(half_width, y, true);
        const bool has_bark_mark = noise(y * 3 + 1) < 70;
        if (has_bark_mark) canvas_fill(noise(y * 7) % 6, y, 2, 1, true);
    }
    for (uint8_t i = 0; i < 20; i++) canvas_fill(9 + i, 41 - i / 7, 1, i < 12 ? 3 : 2, true);
    canvas_line(22, 38, 28, 32);
    canvas_line(16, 42, 21, 47);
}

/** Draws the owl on the branch. It blinks twice in a row, and its eyes follow the typing. */
static void draw_owl(const scene_frame_t *frame) {
    canvas_sprite(SPRITE(owl), OWL_X, OWL_Y);

    const uint32_t t           = frame->time;
    const uint16_t blink_cycle = t % 4300;
    const bool     eyes_shut   = blink_cycle < 170 || (blink_cycle > 340 && blink_cycle < 480);
    const bool     is_alert    = frame->activity->energy > OWL_ALERT_ENERGY;
    const int8_t   gaze        = is_alert ? ((t >> 9) & 1) : (t % 9000 > 6000); // 0 left, 1 right
    for (uint8_t eye = 0; eye < 2; eye++) {
        const uint8_t x = OWL_X + 1 + eye * 4, y = OWL_Y + 3;
        canvas_fill(x, y, 3, 2, !eyes_shut);
        if (eyes_shut) {
            canvas_fill(x, y + 1, 3, 1, true);
        } else {
            canvas_set(x + gaze * 2, y + 1 - is_alert, false); // the pupil
        }
    }
}

/** Draws a crescent moon. */
static void draw_crescent(void) {
    for (int8_t dx = -6; dx <= 6; dx++) {
        for (int8_t dy = -6; dy <= 6; dy++) {
            const bool is_shadow = (dx - 3) * (dx - 3) + (dy + 2) * (dy + 2) <= 27;
            if (dx * dx + dy * dy <= 37 && !is_shadow) canvas_set(9 + dx, 14 + dy, true);
        }
    }
}

/** Darkens the pixels around a sprite, so that it stands out of the mist. */
static void draw_outline(sprite_t sprite, int16_t x, int16_t y) {
    for (uint8_t row = 0; row < sprite.height; row++) {
        for (uint8_t column = 0; column < sprite.width; column++) {
            if (sprite.rows[row][column] == '#') canvas_fill(x + column - 1, y + row - 1, 3, 3, false);
        }
    }
}

/** Draws the deer. It grazes, and raises its head when the user types. */
static void draw_deer(const scene_frame_t *frame) {
    const uint32_t t             = frame->time;
    const bool     is_looking_up = frame->activity->energy > DEER_ALERT_ENERGY || (t % 11000) > 7000;
    const sprite_t deer          = is_looking_up ? SPRITE(deer_looking_up) : SPRITE(deer_grazing);
    draw_outline(deer, DEER_X, DEER_Y);
    canvas_sprite(deer, DEER_X, DEER_Y);
    const bool flicks_ear = is_looking_up && (t % 2600) < 160;
    if (flicks_ear) canvas_set(DEER_X + 7, DEER_Y + 4, false);
}

/** Draws the fireflies that are always there and wander across both screens. */
static void draw_wandering_fireflies(const scene_frame_t *frame) {
    const uint32_t t = frame->time;
    for (uint8_t i = 0; i < WANDERING_FIREFLIES; i++) {
        const int16_t x = 36 + sine(t / (70 + i * 13) + i * 80) * 44 / 127 + sine(t / 31 + i * 50) / 18 - frame->panorama_x;
        const int16_t y = 74 + sine(t / (55 + i * 9) + i * 110) / 7;
        draw_glow(x, y, 90 + (sine(t / 9 + i * 85) + 127) / 2);
    }
}

/** Moves a released firefly one picture forward, and draws it. */
static void animate_firefly(firefly_t *firefly, uint8_t rank, uint32_t t) {
    const int8_t rise = firefly->y > 30 * SUBPIXELS ? 4 : 0;
    firefly->life--;
    firefly->x += sine(t / 13 + rank * 47) / 16;
    firefly->y += sine(t / 17 + rank * 91) / 20 - rise;
    firefly->x = MAX(SUBPIXELS, MIN(firefly->x, 30 * SUBPIXELS));

    const uint8_t pulse    = 150 + sine(t / 7 + rank * 60) * 100 / 127;
    const uint8_t strength = firefly->life < FADING_LIFE ? pulse * firefly->life / FADING_LIFE : pulse;
    draw_glow(firefly->x / SUBPIXELS, firefly->y / SUBPIXELS, strength);
}

/** Draws grass that bends in the breeze, shorter in front of the deer. */
static void draw_grass(const scene_frame_t *frame) {
    for (uint8_t i = 0; i < GRASS_BLADES; i++) {
        const uint8_t foot   = (i * 5 + (noise(i * 7) & 3)) & 31;
        const uint8_t height = frame->is_left ? 8 + noise(i * 11) % 12 : 3 + noise(i * 11) % 5;
        const int8_t  side   = i & 1 ? 1 : -1;
        const int8_t  breeze = sine(frame->time / 20 + foot * 5) / 32 + 2;
        for (uint8_t up = 0; up < height; up++) {
            const int8_t bend = (breeze * up * up / height + side * up * up / 6) / 8;
            canvas_set(foot + bend, MEADOW_Y - up, true);
            canvas_set(foot + bend + 1, MEADOW_Y - up, false);
        }
    }
}

/** Draws the ground. */
static void draw_ground(void) {
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        for (uint8_t y = MEADOW_Y; y < STATUS_LINE_Y; y++) canvas_set(x, y, y == MEADOW_Y || noise(x * 3 + y * 29) < 50);
    }
}

/** Draws the scene. */
static void draw_fireflies(const scene_frame_t *frame) {
    draw_stars(frame->is_left ? 30 : 160, 16, 40, frame->time);
    draw_misty_forest(frame);
    if (frame->is_left) {
        draw_old_tree();
        draw_owl(frame);
    } else {
        draw_crescent();
        draw_deer(frame);
    }
    draw_wandering_fireflies(frame);
    for (uint8_t i = 0; i < FIREFLY_COUNT; i++) {
        if (fireflies[i].life) animate_firefly(&fireflies[i], i, frame->time);
    }
    draw_grass(frame);
    draw_ground();
}

/** Releases a firefly from the grass, above the key. */
static void release_firefly(const scene_frame_t *frame, uint8_t x, uint8_t row) {
    static uint8_t next      = 0;
    const uint16_t key_count = frame->activity->key_count;
    const uint8_t  start_y   = 88 + (key_count * 5) % 14;

    fireflies[next] = (firefly_t){x * SUBPIXELS, start_y * SUBPIXELS, 170 + (noise(key_count) >> 1)};
    next            = (next + 1) % FIREFLY_COUNT; // the oldest one gives way
}

const scene_t fireflies_scene = {.draw = draw_fireflies, .on_key = release_firefly};
