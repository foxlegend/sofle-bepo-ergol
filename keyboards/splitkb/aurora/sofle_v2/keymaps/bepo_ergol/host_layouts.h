// SPDX-License-Identifier: GPL-2.0-or-later
// What the computer (the "host") expects: which key press gives a character there.
#pragma once

#include "characters.h"

/** Keyboard layout chosen in the computer's settings. */
typedef enum {
    HOST_US_INTERNATIONAL, // Windows "United States-International"
    HOST_AZERTY,           // Windows "French (Legacy, AZERTY)"
    HOST_BEPO,             // the computer already uses bépo
    HOST_LAYOUT_COUNT,
} host_layout_t;

/** A key press on the computer: a basic keycode in the low byte, plus the flags below. */
typedef uint16_t host_key_t;

#define NO_HOST_KEY ((host_key_t)0)
#define HOST_KEY_SHIFT 0x100 // press it with Shift
#define HOST_KEY_ALTGR 0x200 // press it with AltGr
#define HOST_KEY_DEAD 0x400  // a dead key there: a space must follow to get the character alone
#define HOST_KEYCODE(key) ((uint8_t)((key) & 0xFF))

/** Two key presses that build an accented letter with the computer's own dead keys. */
typedef struct {
    host_key_t dead_key;
    host_key_t letter;
} host_sequence_t;

/** Returns the single key press that types a character, or NO_HOST_KEY. */
host_key_t host_find_key(host_layout_t host, character_t c);

/**
 * Finds how to type an accented letter in two key presses (^ then e, ` then a...).
 *
 * @param[out] sequence the two key presses
 * @return false when the computer has no suitable dead key
 */
bool host_find_accent_sequence(host_layout_t host, character_t c, host_sequence_t *sequence);

/** Returns the code of a character in Windows-1252, the code page of Alt+0nnn, or 0. */
uint8_t windows_1252_code(character_t c);
