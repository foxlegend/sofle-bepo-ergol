// SPDX-License-Identifier: GPL-2.0-or-later
// Decides how to produce a character on the computer. Shared by the sender, which does it, and by
// the lights and screens, which show whether it is possible.
#pragma once

#include "host_layouts.h"

/** What to do with the characters that no key of the computer gives. */
typedef enum {
    UNICODE_INPUT_OFF,        // write them with plain characters, see replacements.h
    UNICODE_INPUT_WINCOMPOSE, // through the WinCompose program, on Windows
    UNICODE_INPUT_HEX,        // through the system's own input of hexadecimal codes
    UNICODE_INPUT_COUNT,
} unicode_input_t;

/** The ways to produce a character, the first possible one being the best. */
typedef enum {
    METHOD_NONE, // the computer can't receive this character
    METHOD_KEY,
    METHOD_DEAD_KEY,    // a dead key of the computer, then a letter
    METHOD_ALT_CODE,    // Windows: Alt + 0nnn
    METHOD_WINCOMPOSE,  // Windows: Compose, u, code, Enter
    METHOD_WINDOWS_HEX, // Windows: Alt + keypad +, code
    METHOD_LINUX_HEX,   // Linux: Ctrl + Shift + u, code, space
    METHOD_MACOS_HEX,   // macOS: Option + code, with the layout "Unicode Hex Input"
    METHOD_REPLACEMENT, // plain characters that mean the same
} typing_method_t;

/**
 * Chooses how to produce a character.
 *
 * @param[out] keys what to press for METHOD_KEY (`letter` only) and METHOD_DEAD_KEY
 */
typing_method_t choose_typing_method(host_t host, unicode_input_t unicode_input, character_t c, host_sequence_t *keys);

/** Tells whether a computer can use a way of typing Unicode characters. */
bool unicode_input_is_possible(host_t host, unicode_input_t unicode_input);

/** Returns the next way that a computer can use, in a loop. */
unicode_input_t next_unicode_input(host_t host, unicode_input_t unicode_input);
