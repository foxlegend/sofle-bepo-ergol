// SPDX-License-Identifier: GPL-2.0-or-later
// Measures how the user is typing on this half, so that the scenes can react.
#pragma once

#include "canvas.h"

/** What the scenes know about the typing on this half. */
typedef struct {
    uint8_t  column_glow[SCREEN_WIDTH]; // light left by recent keys above each column of pixels
    uint8_t  energy;                    // typing speed; full at start-up, for a lively welcome
    uint16_t key_count;                 // keys pressed since start-up
    uint32_t shooting_star_time;        // when the last shooting star left
} typing_activity_t;

/**
 * Called for each key pressed on this half.
 *
 * @param x   column of pixels above the key
 * @param row row of the key, 0 at the top
 */
typedef void (*key_listener_t)(uint8_t x, uint8_t row);

/** Reads the keys of this half and updates the measures. Call it once per picture. */
void typing_activity_update(bool is_left, uint32_t time, key_listener_t on_key);

/** Returns the current measures. */
const typing_activity_t *typing_activity(void);
