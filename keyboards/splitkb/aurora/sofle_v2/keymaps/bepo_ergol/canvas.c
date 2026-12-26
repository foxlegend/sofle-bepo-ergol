// SPDX-License-Identifier: GPL-2.0-or-later
#include "canvas.h"

#include QMK_KEYBOARD_H
#include "font.h"

static picture_t picture;

/** Tells whether a point is inside the picture. */
static bool is_inside(int16_t x, int16_t y) {
    return x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT;
}

void canvas_clear(void) {
    memset(&picture, 0, sizeof(picture));
}

void canvas_set(int16_t x, int16_t y, bool lit) {
    if (!is_inside(x, y)) return;
    uint8_t      *byte = &picture.bytes[x + y / 8 * SCREEN_WIDTH];
    const uint8_t bit  = 1 << (y % 8);
    *byte              = lit ? *byte | bit : *byte & ~bit;
}

bool picture_get(const picture_t *source, uint8_t x, uint8_t y) {
    return source->bytes[x + y / 8 * SCREEN_WIDTH] >> (y % 8) & 1;
}

bool canvas_get(int16_t x, int16_t y) {
    return is_inside(x, y) && picture_get(&picture, x, y);
}

void canvas_fill(int16_t x, int16_t y, uint8_t width, uint8_t height, bool lit) {
    for (uint8_t i = 0; i < width; i++) {
        for (uint8_t j = 0; j < height; j++) canvas_set(x + i, y + j, lit);
    }
}

void canvas_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1) { // Bresenham's algorithm
    const int16_t width = abs(x1 - x0), height = abs(y1 - y0);
    const int8_t  step_x = x0 < x1 ? 1 : -1, step_y = y0 < y1 ? 1 : -1;
    int16_t       error = width - height;

    canvas_set(x0, y0, true);
    while (x0 != x1 || y0 != y1) {
        const int16_t doubled = 2 * error;
        if (doubled >= -height) {
            error -= height;
            x0 += step_x;
        }
        if (doubled <= width) {
            error += width;
            y0 += step_y;
        }
        canvas_set(x0, y0, true);
    }
}

void canvas_sprite(sprite_t sprite, int16_t x, int16_t y) {
    for (uint8_t row = 0; row < sprite.height; row++) {
        for (uint8_t column = 0; column < sprite.width; column++) {
            const char pixel = sprite.rows[row][column];
            if (pixel != ' ') canvas_set(x + column, y + row, pixel == '#');
        }
    }
}

void canvas_glyph(int16_t x, int16_t y, character_t c, bool inverted) {
    if (inverted) canvas_fill(x - 1, y - 1, GLYPH_WIDTH + 2, GLYPH_HEIGHT + 2, true);

    const glyph_t *glyph = font_find(c);
    if (!glyph) return;
    for (uint8_t column = 0; column < GLYPH_WIDTH; column++) {
        for (uint8_t row = 0; row < GLYPH_HEIGHT; row++) {
            if (glyph_pixel(glyph, column, row)) canvas_set(x + column, y + row, !inverted);
        }
    }
}

/**
 * Doubles one pixel of a glyph into four, rounding the corners where two sides differ. This is
 * the Scale2x algorithm.
 */
static void draw_smoothed_pixel(const glyph_t *glyph, int8_t column, int8_t row, int16_t x, int16_t y) {
    const bool center = glyph_pixel(glyph, column, row);
    const bool above = glyph_pixel(glyph, column, row - 1), below = glyph_pixel(glyph, column, row + 1);
    const bool left = glyph_pixel(glyph, column - 1, row), right = glyph_pixel(glyph, column + 1, row);
    const bool on_an_edge = above != below && left != right;

    if (on_an_edge && left == above ? left : center) canvas_set(x, y, true);
    if (on_an_edge && above == right ? right : center) canvas_set(x + 1, y, true);
    if (on_an_edge && left == below ? left : center) canvas_set(x, y + 1, true);
    if (on_an_edge && below == right ? right : center) canvas_set(x + 1, y + 1, true);
}

void canvas_large_glyph(int16_t x, int16_t y, character_t c) {
    const glyph_t *glyph = font_find(c);
    if (!glyph) return;
    for (uint8_t column = 0; column < GLYPH_WIDTH; column++) {
        for (uint8_t row = 0; row < GLYPH_HEIGHT; row++) {
            draw_smoothed_pixel(glyph, column, row, x + column * 2, y + row * 2);
        }
    }
}

/** Draws each lit pixel of a glyph as a square, on a grid of 3 pixels. */
static void draw_blocks(const glyph_t *glyph, int16_t x, int16_t y, uint8_t margin, bool lit) {
    const uint8_t size = 3 + 2 * margin;
    for (uint8_t column = 0; column < GLYPH_WIDTH; column++) {
        for (uint8_t row = 0; row < GLYPH_HEIGHT; row++) {
            if (glyph_pixel(glyph, column, row)) canvas_fill(x + column * 3 - margin, y + row * 3 - margin, size, size, lit);
        }
    }
}

void canvas_huge_glyph(int16_t x, int16_t y, character_t c) {
    const glyph_t *glyph = font_find(c);
    if (!glyph) return;
    draw_blocks(glyph, x, y, 2, false); // the outline first
    draw_blocks(glyph, x, y, 0, true);
}

void canvas_save(picture_t *copy) {
    *copy = picture;
}

void canvas_restore(const picture_t *copy) {
    picture = *copy;
}

void canvas_show(void) {
#ifdef OLED_ENABLE
    oled_set_cursor(0, 0);
    oled_write_raw((const char *)picture.bytes, sizeof(picture.bytes));
#endif
}
