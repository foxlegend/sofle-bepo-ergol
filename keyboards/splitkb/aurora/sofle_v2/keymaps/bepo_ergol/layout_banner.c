// SPDX-License-Identifier: GPL-2.0-or-later
#include "layout_banner.h"

#include QMK_KEYBOARD_H
#include "cheat_sheet.h"
#include "layout_wave.h"
#include "pixel_math.h"

#define BANNER_HEIGHT CHEAT_SHEET_HEIGHT // both cover the same part of the screen
#define NAME_LINES 3
#define LETTERS_PER_LINE 2
#define LINE_HEIGHT 33
#define LETTER_PITCH 16

#define SCREEN_GAP 48     // pixels from the left edge of one screen to that of the other
#define PANORAMA_WIDTH 80 // pixels covered by both screens and the gap
#define CURTAIN_TIME 700  // ms taken by the curtain to travel 128 pixels
#define CURTAIN_WIDTH 20
#define DISSOLVE_TIME 350
#define BACKGROUND_SHADE 50 // brightness left to the scene behind the letters

/** The names, two letters per line to be as big as possible. */
static const character_t names[][NAME_LINES][LETTERS_PER_LINE] = {
    [LAYOUT_BEPO]  = {{u'B', u'É'}, {u'P', u'O'}},
    [LAYOUT_ERGOL] = {{u'E', u'R'}, {u'G', u'O'}, {u'-', u'L'}},
};

/** Darkens the scene so that the letters stand out. */
static void fade_background(void) {
    for (uint8_t y = 0; y < BANNER_HEIGHT; y++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            if (dither_threshold(x, y) >= BACKGROUND_SHADE) canvas_set(x, y, false);
        }
    }
}

/** Writes the name, centered vertically. */
static void draw_name(typing_layout_t layout) {
    const uint8_t lines = names[layout][NAME_LINES - 1][0] ? NAME_LINES : NAME_LINES - 1;
    const int16_t top   = (BANNER_HEIGHT - lines * LINE_HEIGHT) / 2;
    for (uint8_t line = 0; line < lines; line++) {
        for (uint8_t i = 0; i < LETTERS_PER_LINE; i++) {
            canvas_huge_glyph(1 + i * LETTER_PITCH, top + line * LINE_HEIGHT, names[layout][line][i]);
        }
    }
}

/** Uncovers the banner behind the curtain, and dissolves it at the end. */
static void apply_curtain(typing_layout_t layout, bool is_left, const picture_t *under) {
    const uint16_t age     = layout_wave_age();
    const uint16_t ending  = LAYOUT_WAVE_SCREEN_DURATION - age;
    const uint8_t  opacity = ending < DISSOLVE_TIME ? ending * 255 / DISSOLVE_TIME : 255;
    const int16_t  front   = (int32_t)age * 128 / CURTAIN_TIME - 24;

    for (uint8_t y = 0; y < BANNER_HEIGHT; y++) {
        const int16_t ripple = sine(y * 3 + age / 4) / 32;
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            // Same direction as the wave on the keys: rightwards for Ergo-L, leftwards for bépo.
            const int16_t panorama_x = x + (is_left ? 0 : SCREEN_GAP);
            const int16_t distance   = layout == LAYOUT_ERGOL ? panorama_x : PANORAMA_WIDTH - 1 - panorama_x;
            const int16_t behind     = front - distance + ripple;
            const uint8_t threshold  = dither_threshold(x, y);

            if (behind < 0 || threshold >= opacity) {
                canvas_set(x, y, picture_get(under, x, y));
            } else if (behind < CURTAIN_WIDTH && threshold < 255 - behind * 12) {
                canvas_set(x, y, true);
            }
        }
    }
}

void layout_banner_draw(typing_layout_t layout, bool is_left, const picture_t *scene, const picture_t *under) {
    canvas_restore(scene);
    fade_background();
    draw_name(layout);
    apply_curtain(layout, is_left, under);
}
