// SPDX-License-Identifier: GPL-2.0-or-later
// The alphabet every module talks in: Unicode characters plus a few private values.
#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * A character produced by a key: a Unicode code point (Basic Multilingual Plane only), or one of
 * the private values declared in this file. Write constants as `u'é'`.
 */
typedef uint16_t character_t;

/** "This key produces nothing here." */
#define NO_CHARACTER ((character_t)0)

// Characters that would be invisible or ambiguous in the source code.
#define NO_BREAK_SPACE ((character_t)0x00A0)
#define NARROW_NO_BREAK_SPACE ((character_t)0x202F)
#define NO_BREAK_HYPHEN ((character_t)0x2011)

/**
 * Dead keys: they print nothing and change the next letter. The values live in Unicode's private
 * use area. Their order is also the order of the tables generated in dead_key_tables.h.
 */
enum dead_key {
    DEAD_CIRCUMFLEX = 0xE000, // ^
    DEAD_ACUTE,               // ´
    DEAD_GRAVE,               // `
    DEAD_DIAERESIS,           // ¨
    DEAD_TILDE,               // ~
    DEAD_CEDILLA,             // ¸
    DEAD_RING,                // ˚
    DEAD_CARON,               // ˇ
    DEAD_STROKE,              // /
    DEAD_MACRON,              // ¯
    DEAD_BREVE,               // ˘
    DEAD_OGONEK,              // ˛
    DEAD_DOT_ABOVE,           // ˙
    DEAD_DOUBLE_ACUTE,        // ˝
    DEAD_COMMA_BELOW,         // , under the letter
    DEAD_DOT_BELOW,           // . under the letter
    DEAD_GREEK,               // Greek alphabet
    DEAD_CURRENCY,            // currency signs
    DEAD_HORN,                // ơ ư
    DEAD_HOOK,                // ả ɓ
    DEAD_KEY_END,             // one past the last accent
    DEAD_STAR = 0xE0FF,       // ★, Ergo-L's own dead key: it opens two extra levels
};

/** Tells whether a character is an accent waiting for a letter. ★ is not one of them. */
static inline bool is_dead_key(character_t c) {
    return c >= DEAD_CIRCUMFLEX && c < DEAD_KEY_END;
}

/** Tells whether a character is one of the digits 0 to 9. */
static inline bool is_digit(character_t c) {
    return c >= u'0' && c <= u'9';
}

/** Tells whether a character is a lower-case letter of the Latin-1 range, or œ. */
bool is_lower_case(character_t c);

/**
 * Returns the plain character closest to one that the computer may be unable to receive: the
 * no-break space for the narrow one, the hyphen for the no-break hyphen. Others have none, and are
 * returned as they are.
 */
character_t plain_equivalent(character_t c);

/** Returns the upper-case form of a letter, or the character itself when it has none. */
character_t to_upper_case(character_t c);
