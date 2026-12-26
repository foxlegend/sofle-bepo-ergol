// SPDX-License-Identifier: GPL-2.0-or-later
// Repeats the characters the computer cannot repeat by itself.
//
// The computer repeats a key that stays down, but not a character built from several key presses,
// such as "é" on some layouts. The keyboard does it for them.
#pragma once

#include "characters.h"

/** Time a key must be held before its character repeats, in ms. */
#ifndef AUTO_REPEAT_DELAY
#    define AUTO_REPEAT_DELAY 500
#endif

/** Time between two repetitions, in ms. */
#ifndef AUTO_REPEAT_PERIOD
#    define AUTO_REPEAT_PERIOD 45
#endif

/**
 * Starts repeating a character after the delay.
 *
 * @param key_id any number that identifies the key, to be given again to auto_repeat_release()
 */
void auto_repeat_start(character_t c, uint16_t key_id);

/** Stops the repetition, whatever key started it. */
void auto_repeat_stop(void);

/** Stops the repetition if this key started it. */
void auto_repeat_release(uint16_t key_id);

/** Sends the next repetition when its time has come. Call it continuously. */
void auto_repeat_task(void);
