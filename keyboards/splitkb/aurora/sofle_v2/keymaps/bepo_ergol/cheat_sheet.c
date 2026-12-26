// SPDX-License-Identifier: GPL-2.0-or-later
#include "cheat_sheet.h"

#include QMK_KEYBOARD_H
#include "canvas.h"
#include "font.h"
#include "icons.h"
#include "key_views.h"
#include "layers.h"
#include "legends.h"

#define TITLE_LENGTH 3
#define LETTER_ROWS 4
#define LETTER_COLUMNS 5
#define CELL_WIDTH 6 // pixels
#define CELL_HEIGHT 12
#define EDGE_COLUMN 5 // matrix column of the outer keys

// Vertical places, in pixels.
#define TOP_RULE_Y 19
#define LETTERS_Y 24
#define MIDDLE_RULE_Y 72
#define THUMBS_Y 76
#define DOTTED_RULE_Y 88
#define EDGE_KEYS_Y 91

// Entry animation, in ms.
#define TITLE_LETTER_DELAY 50
#define TITLE_FALL_TIME 120
#define LETTER_WAVE_DELAY 28
#define THUMBS_DELAY 180
#define EDGE_KEYS_DELAY 220

/** Titles, in French like the layouts themselves. SHEET_ACCENT draws its own. */
static const character_t titles[SHEET_COUNT][TITLE_LENGTH] = {
    [SHEET_BASE]       = {u'a', u'b', u'c'},
    [SHEET_SHIFT]      = {u'M', u'A', u'J'},
    [SHEET_ALTGR]      = {u'{', u'@', u'}'},
    [SHEET_NAVIGATION] = {u'N', u'A', u'V'},
    [SHEET_NUMBERS]    = {u'1', u'2', u'3'},
    [SHEET_SETTINGS]   = {u'R', u'É', u'G'},
};

/** Tells whether Shift is held for typing, not for a shortcut. */
static bool is_typing_capitals(const keyboard_status_t *status) {
    const uint8_t shortcut_mods = MOD_MASK_CTRL | MOD_BIT(KC_LALT) | MOD_MASK_GUI;
    return (status->mods & MOD_MASK_SHIFT) && !(status->mods & shortcut_mods);
}

sheet_t cheat_sheet_wanted(const keyboard_status_t *status) {
    const uint8_t layer = get_highest_layer(layer_state);
    if (layer == LAYER_SETTINGS) return SHEET_SETTINGS;
    if (status->pending_accent) return SHEET_ACCENT;
    if (layer == LAYER_NAVIGATION) return SHEET_NAVIGATION;
    if (layer == LAYER_NUMBERS) return SHEET_NUMBERS;
    if (status->altgr) return SHEET_ALTGR;
    if (is_typing_capitals(status)) return SHEET_SHIFT;
    return status->pinned_sheet ? SHEET_BASE : SHEET_NONE;
}

/** Draws one key: its symbol, inverted while it is pressed. */
static void draw_key(int16_t x, int16_t y, uint8_t row, uint8_t column, bool blink, const keyboard_status_t *status) {
    const key_view_t view       = key_view(row, column);
    const bool       is_pressed = matrix_is_on(row, column);
    const bool       has_symbol = view.role != ROLE_BACKGROUND && view.role != ROLE_OFF && view.symbol;

    if (has_symbol) {
        canvas_glyph(x, y, view.symbol, is_pressed || (view.role == ROLE_ACCENTED && blink));
    } else if (is_pressed) {
        canvas_fill(x - 1, y - 1, GLYPH_WIDTH + 2, GLYPH_HEIGHT + 2, true);
    } else if (view.role == ROLE_BACKGROUND || status->pending_accent) {
        canvas_set(x + 2, y + 5, true); // a mere dot, to keep the grid readable
    }
}

/** Draws "´ + ?", for an accent waiting for its letter. */
static void draw_accent_title(bool blink, const keyboard_status_t *status) {
    canvas_large_glyph(1, 0, legend_of_pending_accent(status));
    canvas_glyph(13, 5, u'+', false);
    if (blink) canvas_large_glyph(21, -1, u'?');
}

/** Draws the title. Its letters fall into place one after the other. */
static void draw_title(sheet_t sheet, uint32_t age) {
    for (uint8_t i = 0; i < TITLE_LENGTH; i++) {
        const int32_t letter_age = (int32_t)age - i * TITLE_LETTER_DELAY;
        if (letter_age <= 0) continue;
        const int16_t remaining_fall = letter_age < TITLE_FALL_TIME ? (TITLE_FALL_TIME - letter_age) / 6 : 0;
        canvas_large_glyph(i * 11, -1 - remaining_fall, titles[sheet][i]);
    }
}

/** Draws the twenty letter keys. They light up in a wave that starts from the middle of the keyboard. */
static void draw_letter_keys(bool is_left, uint8_t first_row, uint32_t age, bool blink, const keyboard_status_t *status) {
    for (uint8_t row = 0; row < LETTER_ROWS; row++) {
        for (uint8_t rank = 0; rank < LETTER_COLUMNS; rank++) {
            const uint8_t column   = is_left ? LETTER_COLUMNS - 1 - rank : rank; // 0 is next to the middle
            const uint8_t distance = column + row;
            if (age > distance * LETTER_WAVE_DELAY) draw_key(1 + rank * CELL_WIDTH, LETTERS_Y + row * CELL_HEIGHT, first_row + row, column, blink, status);
        }
    }
}

/** Draws the five thumb keys. */
static void draw_thumb_keys(bool is_left, uint8_t first_row, bool blink, const keyboard_status_t *status) {
    for (uint8_t rank = 0; rank < LETTER_COLUMNS; rank++) {
        const uint8_t column = is_left ? LETTER_COLUMNS - rank : rank + 1; // column 0 is the encoder
        draw_key(1 + rank * CELL_WIDTH, THUMBS_Y, first_row + LETTER_ROWS, column, blink, status);
    }
}

/** Draws the four outer keys on one line, from the top one to the bottom one. */
static void draw_edge_keys(uint8_t first_row, bool blink, const keyboard_status_t *status) {
    canvas_glyph(1, EDGE_KEYS_Y, ICON_EDGE_COLUMN, false);
    for (uint8_t row = 0; row < LETTER_ROWS; row++) {
        draw_key(1 + (row + 1) * CELL_WIDTH, EDGE_KEYS_Y, first_row + row, EDGE_COLUMN, blink, status);
    }
}

void cheat_sheet_draw(sheet_t sheet, bool is_left, uint32_t age, bool blink, const keyboard_status_t *status) {
    const uint8_t first_row       = is_left ? 0 : MATRIX_ROWS / 2;
    const uint8_t rule_half_width = MIN(SCREEN_WIDTH / 2, age / 10); // the rules grow from the center

    canvas_fill(0, 0, SCREEN_WIDTH, CHEAT_SHEET_HEIGHT, false);
    if (sheet == SHEET_ACCENT) {
        draw_accent_title(blink, status);
    } else {
        draw_title(sheet, age);
    }
    canvas_fill(SCREEN_WIDTH / 2 - rule_half_width, TOP_RULE_Y, rule_half_width * 2, 1, true);
    draw_letter_keys(is_left, first_row, age, blink, status);
    canvas_fill(SCREEN_WIDTH / 2 - rule_half_width, MIDDLE_RULE_Y, rule_half_width * 2, 1, true);
    if (age > THUMBS_DELAY) draw_thumb_keys(is_left, first_row, blink, status);
    for (uint8_t x = 0; x < rule_half_width * 2; x += 2) canvas_set(x, DOTTED_RULE_Y, true);
    if (age > EDGE_KEYS_DELAY) draw_edge_keys(first_row, blink, status);
}
