// SPDX-License-Identifier: GPL-2.0-or-later
// What a key would type right now: the text the lights and screens put on it.
#pragma once

#include "keyboard_status.h"

/** Drawing of the ★ key. */
#define STAR_SIGN u'★'

/** Nature of what a key would type. */
typedef enum {
    LEGEND_NONE,        // not a character key
    LEGEND_EMPTY,       // the layout has nothing at this level
    LEGEND_PLAIN,       // a character
    LEGEND_DEAD_KEY,    // starts an accent
    LEGEND_ACCENTED,    // goes with the pending accent
    LEGEND_UNREACHABLE, // needs a Unicode input that is off
} legend_kind_t;

/** The text of a key. The character is meaningful for the kinds after LEGEND_EMPTY. */
typedef struct {
    legend_kind_t kind;
    character_t   character;
} legend_t;

/**
 * Works out what a key would type.
 *
 * @param keycode    basic keycode of the key
 * @param extra_mods modifiers the keymap adds to it
 * @param status     the keyboard at this moment
 */
legend_t legend_of_key(uint8_t keycode, uint8_t extra_mods, const keyboard_status_t *status);

/** Returns the sign to show for the pending accent, or NO_CHARACTER when there is none. */
character_t legend_of_pending_accent(const keyboard_status_t *status);

/** Returns the pictogram of the Windows key or, on a Mac, of Command. */
character_t legend_of_gui(const keyboard_status_t *status);
