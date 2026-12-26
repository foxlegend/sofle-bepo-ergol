// SPDX-License-Identifier: GPL-2.0-or-later
// Lights the keys by role, and the underglow by mode.
#pragma once

#include <stdint.h>

/** Colors a range of LEDs. Call it from rgb_matrix_indicators_advanced_user(). */
void lights_draw(uint8_t first_led, uint8_t end_led);
