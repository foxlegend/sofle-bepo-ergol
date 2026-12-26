// SPDX-License-Identifier: GPL-2.0-or-later
// Sends one character to the computer, whatever layout the computer uses.
#pragma once

#include "characters.h"

/** Pause between the steps of a key combination, in ms. Raise it if an application drops accents. */
#ifndef SENDER_STEP_DELAY
#    define SENDER_STEP_DELAY 5
#endif

/**
 * The Compose key, to be chosen in WinCompose as well. Do not use right Alt: it is AltGr, which
 * both US International and AZERTY need.
 */
#ifndef WINCOMPOSE_KEY
#    define WINCOMPOSE_KEY KC_SCROLL_LOCK
#endif

/**
 * Sends a character, trying in turn: the key that types it on the computer, a dead key of the
 * computer, an Alt+0nnn code, the Unicode input chosen in the settings, then plain characters
 * that stand for it (see replacements.h).
 *
 * When a single key press is enough and the modifiers already held are the right ones, that key
 * is left down so that the computer repeats it by itself.
 *
 * @param c             the character; NO_CHARACTER sends nothing
 * @param shortcut_mods Ctrl, Alt or GUI to press along with it, for a shortcut
 * @param held_mods     modifiers the user is holding, put back once the character is sent
 * @return the keycode left down, to be released with unregister_code(), or 0
 */
uint8_t sender_press(character_t c, uint8_t shortcut_mods, uint8_t held_mods);

/** Sends a character and leaves nothing pressed. Same parameters as sender_press(). */
void sender_type(character_t c, uint8_t shortcut_mods, uint8_t held_mods);

/**
 * Sends a shortcut made with a digit (Ctrl+1, Win+2...). The digit keys are at the same place in
 * every layout, so the key is pressed as is, without the Shift that AZERTY would need.
 */
void sender_type_digit_shortcut(character_t digit, uint8_t shortcut_mods, uint8_t held_mods);
