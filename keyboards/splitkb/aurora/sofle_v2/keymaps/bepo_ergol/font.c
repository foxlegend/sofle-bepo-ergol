// SPDX-License-Identifier: GPL-2.0-or-later
#include "font.h"

#include QMK_KEYBOARD_H
#include "font_glyphs.h"
#include "icons.h"

const glyph_t *font_find(character_t c) {
    const bool is_space = c == u' ' || c == NO_BREAK_SPACE || c == NARROW_NO_BREAK_SPACE;
    if (is_space) c = ICON_SPACE; // a blank would look like an empty key

    // The table holds more than 255 glyphs: an 8-bit counter would never reach its end.
    for (uint16_t i = 0; i < ARRAY_SIZE(glyphs); i++) {
        if (glyphs[i].character == c) return &glyphs[i];
    }
    return NULL;
}

bool glyph_pixel(const glyph_t *glyph, int8_t column, int8_t row) {
    if (column < 0 || column >= GLYPH_WIDTH || row < 0 || row >= GLYPH_HEIGHT) return false;
    return glyph->columns[column] >> row & 1;
}
