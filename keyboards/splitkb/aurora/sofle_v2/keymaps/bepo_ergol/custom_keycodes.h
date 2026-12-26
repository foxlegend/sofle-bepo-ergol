// SPDX-License-Identifier: GPL-2.0-or-later
// Keycodes of our own, to be placed in the keymap.
#pragma once

#include QMK_KEYBOARD_H
#include "characters.h"

/** Keys of the Settings layer. Each choice is saved. */
enum setting_keycode {
    SET_HOST_US = QK_USER + 0x60, // the computer uses US International
    SET_HOST_FR,                  // the computer uses AZERTY
    SET_HOST_BEPO,                // the computer uses bépo: no translation needed
    SET_UNICODE,                  // next Unicode input: off, WinCompose, Windows
    SET_HELP_COLORS,              // colors by role, or the usual RGB effects
    SET_PINNED_SHEET,             // cheat sheet always on the screens, or on demand
    SET_SCENE,                    // next animated scene
    SET_LAYOUT_BEPO,              // type in bépo
    SET_LAYOUT_ERGOL,             // type in Ergo-L
};

// Ctrl + a given letter, whatever the layout: the clipboard keys stay put when it changes.
#define CTRL_LETTER_FIRST (QK_USER + 0x80)
#define CTRL_LETTER(letter) (CTRL_LETTER_FIRST + (letter) - 'a')
#define IS_CTRL_LETTER(keycode) ((keycode) >= CTRL_LETTER('a') && (keycode) <= CTRL_LETTER('z'))
#define UNDO CTRL_LETTER('z')
#define CUT CTRL_LETTER('x')
#define COPY CTRL_LETTER('c')
#define PASTE CTRL_LETTER('v')

// A given character, whatever the layout. The rank is the ASCII code when there is one.
#define FIXED_FIRST (QK_USER + 0x100)
#define FIXED_COUNT 0x80
#define FIXED(ascii) (FIXED_FIRST + (ascii))
#define IS_FIXED_CHARACTER(keycode) ((keycode) >= FIXED_FIRST && (keycode) < FIXED_FIRST + FIXED_COUNT)

/** Fixed characters outside ASCII take the ranks of ASCII control codes. */
enum fixed_keycode {
    FIX_EURO = FIXED_FIRST + 1, // €
    FIX_E_CIRCUMFLEX,           // ê
    FIX_PER_MILLE,              // ‰
    FIX_PRIME,                  // ′
    FIX_DOUBLE_PRIME,           // ″
    FIX_DEGREE,                 // °
};

/** Returns the character of a fixed keycode. */
character_t fixed_keycode_character(uint16_t keycode);

/** Returns the modifiers packed in a keycode such as S(KC_1), one bit per modifier. */
uint8_t keycode_modifiers(uint16_t keycode);
