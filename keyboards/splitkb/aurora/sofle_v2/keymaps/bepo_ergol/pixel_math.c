// SPDX-License-Identifier: GPL-2.0-or-later
#include "pixel_math.h"

#include <stdbool.h>
#include <stdlib.h>
#include "util.h"

int16_t sine(uint32_t angle) {
    const int16_t half_turn = angle & 127;
    const bool    is_second = angle & 128;
    const int16_t arch      = MIN(127, half_turn * (128 - half_turn) / 32); // a parabola is close enough
    return is_second ? -arch : arch;
}

uint8_t noise(uint16_t n) {
    uint32_t hash = n * 2654435761u;
    hash ^= hash >> 15;
    hash *= 0x85EBCA6Bu;
    return hash >> 24;
}

uint8_t dither_threshold(uint8_t x, uint8_t y) {
    static const uint8_t bayer_matrix[8][8] = {
        {0, 48, 12, 60, 3, 51, 15, 63},
        {32, 16, 44, 28, 35, 19, 47, 31},
        {8, 56, 4, 52, 11, 59, 7, 55},
        {40, 24, 36, 20, 43, 27, 39, 23},
        {2, 50, 14, 62, 1, 49, 13, 61},
        {34, 18, 46, 30, 33, 17, 45, 29},
        {10, 58, 6, 54, 9, 57, 5, 53},
        {42, 26, 38, 22, 41, 25, 37, 21},
    };
    return bayer_matrix[y & 7][x & 7] * 4 + 2;
}

uint8_t direction_of(int16_t dx, int16_t dy) {
    const int16_t width = abs(dx), height = abs(dy);
    if (!width && !height) return 0;

    uint8_t angle = width > height ? height * 32 / width : 64 - width * 32 / height; // first quarter turn
    if (dx < 0) angle = 128 - angle;
    return dy < 0 ? -angle : angle;
}

uint16_t square_root(uint32_t n) {
    uint16_t root = 0;
    while ((uint32_t)(root + 1) * (root + 1) <= n) root++;
    return root;
}
