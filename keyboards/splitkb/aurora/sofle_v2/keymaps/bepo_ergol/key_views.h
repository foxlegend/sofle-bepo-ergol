// SPDX-License-Identifier: GPL-2.0-or-later
// How each key looks right now: its role, which gives its color, and its drawing on the screens.
#pragma once

#include "characters.h"

/** What a key is for at this moment. */
typedef enum {
    ROLE_OFF,        // nothing here
    ROLE_BACKGROUND, // same as on the base layer: kept in the background
    ROLE_LETTER,     // letters and signs of the base layer
    ROLE_HOME,       // the eight keys where the fingers rest
    ROLE_SIGN,       // sign reached with Shift, AltGr or a layer
    ROLE_DIGIT,
    ROLE_MOVED, // not where a TypeMatrix keyboard has it: W and Tab, in bépo
    ROLE_DEAD_KEY,
    ROLE_ACCENTED, // goes with the pending accent
    ROLE_SHIFT,
    ROLE_MODIFIER, // Ctrl, Alt, GUI
    ROLE_NAVIGATION,
    ROLE_FUNCTION, // F1 to F12
    ROLE_SHORTCUT, // clipboard and the like
    ROLE_ERASE,    // Backspace, Delete, Escape
    ROLE_ENTER,
    ROLE_TO_NAVIGATION, // holding it opens the Navigation layer
    ROLE_TO_NUMBERS,    // holding it opens the Numbers layer
    ROLE_ALTGR,
    ROLE_SETTING,
    ROLE_ACTIVE_SETTING,
    ROLE_COUNT,
} key_role_t;

/** The look of a key. */
typedef struct {
    key_role_t  role;
    character_t symbol; // character or icon for the screens, or NO_CHARACTER
} key_view_t;

/** Works out the look of the key at a position of the matrix. */
key_view_t key_view(uint8_t row, uint8_t column);
