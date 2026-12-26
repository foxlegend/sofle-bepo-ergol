// SPDX-License-Identifier: GPL-2.0-or-later
// The typing layouts: which character each key carries, in bépo and in Ergo-L.
#pragma once

#include "characters.h"

/** The layout being typed. The value is also the number of its base layer, see layers.h. */
typedef enum {
    LAYOUT_BEPO,
    LAYOUT_ERGOL,
} typing_layout_t;

/**
 * Levels of a key. They add up: plain (0) or AltGr (2) or star (4), plus 1 with Shift.
 * The star levels exist in Ergo-L only; they apply to the key pressed right after ★.
 */
enum key_level {
    LEVEL_PLAIN,
    LEVEL_SHIFT,
    LEVEL_ALTGR,
    LEVEL_ALTGR_SHIFT,
    LEVEL_STAR,
    LEVEL_STAR_SHIFT,
    LEVEL_COUNT,
    BEPO_LEVEL_COUNT = LEVEL_STAR,
};

/** Rank of a key in the layout tables: a dense index over the keys that can type a character. */
typedef uint8_t key_index_t;

/** Number of ranks. The keys between KC_A and KC_SLSH are contiguous in QMK. */
#define KEY_INDEX_COUNT 53

/** Returned by key_index() for keys that never type a character (arrows, Enter, F1...). */
#define NOT_A_CHARACTER_KEY ((key_index_t)0xFF)

/** Converts a basic QMK keycode into its rank, or NOT_A_CHARACTER_KEY. */
key_index_t key_index(uint8_t keycode);

/** Returns the character a layout puts on a key at a given level, or NO_CHARACTER. */
character_t layout_character(typing_layout_t layout, key_index_t key, uint8_t level);

/**
 * Chooses the level of a key, without Shift. AltGr wins over ★, and a key with nothing of its own
 * to say after ★ just gives its usual character.
 */
uint8_t layout_level(typing_layout_t layout, key_index_t key, bool altgr, bool after_star);

/** Tells whether Caps Lock acts on a key: on letters, and on the digits of bépo's top row. */
bool layout_caps_lock_affects(typing_layout_t layout, key_index_t key, uint8_t level);

/** The published layouts, as a computer may have them installed. They differ a little from ours. */
typedef enum {
    INSTALLED_BEPO_1_0, // the older version, still "French (BEPO)" on Linux
    INSTALLED_BEPO_1_1, // the French standard NF Z71-300, in Windows 11 and in the drivers of bepo.fr
    INSTALLED_ERGOL,
} installed_layout_t;

/**
 * Finds the key that carries a character or a dead key in a published layout, the easiest level first.
 *
 * @param[out] keycode the basic keycode of the key
 * @param[out] level   the level to reach: one of `key_level`, LEVEL_STAR and above needing ★ before
 * @return false when the layout does not have this character
 */
bool installed_layout_find(installed_layout_t layout, character_t c, uint8_t *keycode, uint8_t *level);
