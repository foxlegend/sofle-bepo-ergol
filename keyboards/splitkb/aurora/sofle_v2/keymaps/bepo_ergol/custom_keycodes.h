// SPDX-License-Identifier: GPL-2.0-or-later
// Keycodes of our own, to be placed in the keymap.
#pragma once

#include QMK_KEYBOARD_H
#include "characters.h"

/** Keys of the Settings layer. Each choice is saved. */
enum setting_keycode {
    SET_HOST_US = QK_USER + 0x60, // the computer uses a US layout
    SET_HOST_FR,                  // the computer uses AZERTY. Again for the next AZERTY of the system
    SET_HOST_BEPO,                // the computer has bépo
    SET_HOST_ERGOL,               // the computer has Ergo-L
    SET_UNICODE,                  // next Unicode input among those of the system
    SET_HELP_COLORS,              // colors by role, or the usual RGB effects
    SET_PINNED_SHEET,             // cheat sheet always on the screens, or on demand
    SET_SCENE,                    // next animated scene
    SET_LAYOUT_BEPO,              // type in bépo
    SET_LAYOUT_ERGOL,             // type in Ergo-L
    SET_SYSTEM_WINDOWS,           // the computer runs Windows
    SET_SYSTEM_LINUX,             // the computer runs Linux
    SET_SYSTEM_MACOS,             // the computer is a Mac
    SETTING_KEY_END,
};
#define IS_SETTING_KEY(keycode) ((keycode) >= SET_HOST_US && (keycode) < SETTING_KEY_END)

/** Keys of the Navigation layer that each system does its own way, see editing_keys.h. */
enum editing_keycode {
    WORD_LEFT = QK_USER + 0x70, // to the previous word
    WORD_RIGHT,                 // to the next word
    ERASE_WORD,                 // erase the previous word
    LINE_START,                 // to the start of the line
    LINE_END,                   // to the end of the line
    SCREENSHOT,                 // picture of the screen
    EDITING_KEY_END,
    EDITING_KEY_FIRST = WORD_LEFT,
    EDITING_KEY_COUNT = EDITING_KEY_END - EDITING_KEY_FIRST,
};
#define IS_EDITING_KEY(keycode) ((keycode) >= EDITING_KEY_FIRST && (keycode) < EDITING_KEY_END)

// Ctrl + a given letter (Command on a Mac), whatever the layout: the clipboard keys stay put when it changes.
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
