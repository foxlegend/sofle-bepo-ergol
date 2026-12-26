// SPDX-License-Identifier: GPL-2.0-or-later
// The screen font.
#pragma once

#include "characters.h"

#define GLYPH_WIDTH 5   // pixels
#define GLYPH_HEIGHT 10 // pixels

/** The drawing of a character: one number per column of pixels, bit 0 at the top. */
typedef struct {
    character_t character;
    uint16_t    columns[GLYPH_WIDTH];
} glyph_t;

/** Finds the drawing of a character, or returns NULL when the font lacks it. */
const glyph_t *font_find(character_t c);

/** Tells whether a pixel of a glyph is lit. Coordinates outside the glyph are accepted. */
bool glyph_pixel(const glyph_t *glyph, int8_t column, int8_t row);
