// SPDX-License-Identifier: GPL-2.0-or-later
// Lights the keys by role, and the underglow by mode.
#pragma once

#include <stdint.h>

/**
 * Repairs the RGB effect saved in memory. Call it once at start-up.
 *
 * The memory outlives the firmware: another one may have saved an effect that this one lacks. QMK
 * would then stop after the first batch of LEDs: 14 on the left half, none on the right half.
 */
void lights_init(void);

/** Colors a range of LEDs. Call it from rgb_matrix_indicators_advanced_user(). */
void lights_draw(uint8_t first_led, uint8_t end_led);
