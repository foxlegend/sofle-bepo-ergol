// SPDX-License-Identifier: GPL-2.0-or-later
#include "typing_activity.h"

#include QMK_KEYBOARD_H

#define ROWS_PER_HALF (MATRIX_ROWS / 2)
#define KEY_PITCH 5   // pixels between the columns of keys, seen from the screen
#define GLOW_RADIUS 3 // pixels lit on each side of a key
#define GLOW_LOSS_PER_PIXEL 55
#define ENERGY_PER_KEY 26
#define ENERGY_DECAY 3  // per DECAY_PERIOD
#define DECAY_PERIOD 40 // ms
#define KEYS_PER_SHOOTING_STAR 40

static typing_activity_t activity = {.energy = 255};

/** Lights the columns of pixels around a key. */
static void add_glow(uint8_t x) {
    for (int8_t offset = -GLOW_RADIUS; offset <= GLOW_RADIUS; offset++) {
        const int8_t  column = x + offset;
        const uint8_t glow   = 255 - abs(offset) * GLOW_LOSS_PER_PIXEL;
        if (column >= 0 && column < SCREEN_WIDTH) activity.column_glow[column] = MAX(activity.column_glow[column], glow);
    }
}

/** Records a key press. */
static void record_key(uint8_t x, uint8_t row, uint32_t time, key_listener_t on_key) {
    add_glow(x);
    activity.energy = MIN(255, activity.energy + ENERGY_PER_KEY);
    on_key(x, row);
    activity.key_count++;
    if (activity.key_count % KEYS_PER_SHOOTING_STAR == 0) activity.shooting_star_time = time;
}

/** Lets the glow and the energy fade. */
static void fade(uint32_t time) {
    static uint32_t last_fade = 0;
    if (time - last_fade <= DECAY_PERIOD) return;
    last_fade = time;

    activity.energy = activity.energy > ENERGY_DECAY ? activity.energy - ENERGY_DECAY : 0;
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) activity.column_glow[x] = activity.column_glow[x] * 7 / 8;
}

void typing_activity_update(bool is_left, uint32_t time, key_listener_t on_key) {
    static matrix_row_t previous[ROWS_PER_HALF];
    const uint8_t       first_row = is_left ? 0 : ROWS_PER_HALF;

    for (uint8_t row = 0; row < ROWS_PER_HALF; row++) {
        const matrix_row_t pressed     = matrix_get_row(first_row + row);
        const matrix_row_t new_presses = pressed & ~previous[row];
        previous[row]                  = pressed;
        for (uint8_t column = 0; column < MATRIX_COLS; column++) {
            if (!(new_presses >> column & 1)) continue;
            const uint8_t rank_from_left = is_left ? MATRIX_COLS - 1 - column : column; // the matrix is mirrored
            record_key(rank_from_left * KEY_PITCH + 3, row, time, on_key);
        }
    }
    fade(time);
}

const typing_activity_t *typing_activity(void) {
    return &activity;
}
