// SPDX-License-Identifier: GPL-2.0-or-later
// Small integer functions that give the animations their life. No floating point: the RP2040 has
// no hardware for it.
#pragma once

#include <stdint.h>

/** Approximate sine. A full turn is 256; the result goes from -127 to 127. */
int16_t sine(uint32_t angle);

/** Repeatable noise: the same number always gives the same value, from 0 to 255. */
uint8_t noise(uint16_t n);

/**
 * Threshold of a pixel in an 8 x 8 ordered dither, from 2 to 254. Lighting a pixel when a
 * brightness exceeds its threshold gives shades to a screen that only has black and white.
 */
uint8_t dither_threshold(uint8_t x, uint8_t y);

/** Approximate direction of a vector. A full turn is 256. */
uint8_t direction_of(int16_t dx, int16_t dy);

/** Integer square root, rounded down. */
uint16_t square_root(uint32_t n);
