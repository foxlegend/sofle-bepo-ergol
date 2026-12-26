// SPDX-License-Identifier: GPL-2.0-or-later
// The picture being drawn for this half's screen, and the tools to draw on it.
//
// The screens are mounted upright: 32 pixels wide, 128 high, origin at the top left. Drawing
// outside the picture is allowed and has no effect.
#pragma once

#include "characters.h"

#define SCREEN_WIDTH 32
#define SCREEN_HEIGHT 128

/** A full picture, in the format of the screen: one byte is a column of 8 pixels, bit 0 at the top. */
typedef struct {
    uint8_t bytes[SCREEN_WIDTH * SCREEN_HEIGHT / 8];
} picture_t;

/** A small drawing stored as text: '#' is lit, '.' is dark, a space is transparent. */
typedef struct {
    const char *const *rows;
    uint8_t            width;
    uint8_t            height;
} sprite_t;

/** Declares a sprite from an array of strings of the same length. */
#define SPRITE(lines) ((sprite_t){.rows = (lines), .width = __builtin_strlen((lines)[0]), .height = ARRAY_SIZE(lines)})

/** Darkens the whole picture. */
void canvas_clear(void);

/** Lights or darkens a pixel. */
void canvas_set(int16_t x, int16_t y, bool lit);

/** Tells whether a pixel is lit. Pixels outside the picture are dark. */
bool canvas_get(int16_t x, int16_t y);

/** Lights or darkens a rectangle. */
void canvas_fill(int16_t x, int16_t y, uint8_t width, uint8_t height, bool lit);

/** Draws a line one pixel thick. */
void canvas_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);

/** Draws a sprite with its top left corner at the given place. */
void canvas_sprite(sprite_t sprite, int16_t x, int16_t y);

/** Draws a character at its normal size, 5 x 10. Inverted means dark on a lit background. */
void canvas_glyph(int16_t x, int16_t y, character_t c, bool inverted);

/** Draws a character twice as big, 10 x 20, with its diagonals smoothed. */
void canvas_large_glyph(int16_t x, int16_t y, character_t c);

/** Draws a character three times as big, 15 x 30, with a dark outline. */
void canvas_huge_glyph(int16_t x, int16_t y, character_t c);

/** Copies the current picture. */
void canvas_save(picture_t *copy);

/** Replaces the current picture with a copy. */
void canvas_restore(const picture_t *copy);

/** Tells whether a pixel of a copy is lit. The pixel must be inside the picture. */
bool picture_get(const picture_t *picture, uint8_t x, uint8_t y);

/** Sends the picture to the screen. */
void canvas_show(void);
