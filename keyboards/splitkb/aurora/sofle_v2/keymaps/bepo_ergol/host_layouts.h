// SPDX-License-Identifier: GPL-2.0-or-later
// What the computer (the "host") expects: which key press gives a character there.
#pragma once

#include "characters.h"

/** Operating system of the computer. */
typedef enum {
    SYSTEM_WINDOWS,
    SYSTEM_LINUX,
    SYSTEM_MACOS,
    SYSTEM_COUNT,
} host_system_t;

/** Keyboard layout chosen in the computer's settings. Each system has its own version of it. */
typedef enum {
    HOST_US,     // Windows "United States-International", Linux "English (US, intl., with dead keys)", macOS "ABC"
    HOST_AZERTY, // Windows "French (Legacy, AZERTY)", Linux "French (alt.)", macOS "French"
    HOST_BEPO,   // bépo is installed there: version 1.0 on Linux, 1.1 elsewhere
    HOST_ERGOL,  // Ergo-L is installed there
    // The other AZERTYs. See host_exists() for the systems that have them.
    HOST_AZERTY_STANDARD, // French standard of 2019: "French (Standard, AZERTY)", Linux "French (AZERTY, AFNOR)"
    HOST_AZERTY_BASIC,    // Linux "French"
    HOST_AZERTY_PLAIN,    // Linux "French (AZERTY)", with little more than what is printed on the keys
    HOST_LAYOUT_COUNT,
} host_layout_t;

/** The computer, as far as typing is concerned. */
typedef struct {
    host_system_t system;
    host_layout_t layout;
} host_t;

/** A key press on the computer: a basic keycode in the low byte, plus the flags below. */
typedef uint16_t host_key_t;

#define NO_HOST_KEY ((host_key_t)0)
#define HOST_KEY_SHIFT 0x100      // press it with Shift
#define HOST_KEY_ALTGR 0x200      // press it with AltGr, which is Option on a Mac
#define HOST_KEY_DEAD 0x400       // a dead key there: a space must follow to get the character alone
#define HOST_KEY_AFTER_STAR 0x800 // tap ★ before it, on a computer that has Ergo-L
#define HOST_KEY_CAPS_LOCK 0x1000 // switch Caps Lock on for it: on Linux, this gives É on the é key
#define HOST_STAR_KEYCODE KC_O    // where Ergo-L has ★
#define HOST_KEYCODE(key) ((uint8_t)((key) & 0xFF))

/** Two key presses that build a character with the computer's own dead keys. */
typedef struct {
    host_key_t dead_key;
    host_key_t letter;
} host_sequence_t;

/** Tells whether a layout is an AZERTY. */
bool host_layout_is_azerty(host_layout_t layout);

/** Tells whether a system has a layout. */
bool host_exists(host_t host);

/** Returns the AZERTY to choose next, in a loop, starting with the usual one. */
host_layout_t host_next_azerty(host_t host);

/** Returns the key that gives a character or a dead key, or NO_HOST_KEY. */
host_key_t host_find_key(host_t host, character_t c);

/**
 * Finds how to type a character in two key presses (^ then e, ` then a...).
 *
 * @param[out] sequence the two key presses
 * @return false when the computer has no suitable dead key
 */
bool host_find_accent_sequence(host_t host, character_t c, host_sequence_t *sequence);

/** Returns the code of a character in Windows-1252, the code page of Alt+0nnn, or 0. */
uint8_t windows_1252_code(character_t c);
