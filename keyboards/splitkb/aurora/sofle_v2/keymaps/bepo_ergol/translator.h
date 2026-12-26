// SPDX-License-Identifier: GPL-2.0-or-later
// The heart of the firmware: turns key presses into characters, then hands them to the sender.
#pragma once

#include QMK_KEYBOARD_H
#include "keyboard_status.h"

/** Restores the layout saved in the settings. Call it once at start-up. */
void translator_init(void);

/** Keeps held characters repeating. Call it continuously. */
void translator_task(void);

/**
 * Handles a key event. Call it first in process_record_user().
 *
 * @return false when the event is fully handled, true to let QMK process it
 */
bool translator_process_record(uint16_t keycode, keyrecord_t *record);

/** Changes the system and layout expected by the computer, and saves them. */
void translator_set_host(host_t host);

/** Changes the layout the user types in, and saves it. */
void translator_set_layout(typing_layout_t layout);

/** Takes a snapshot of the keyboard, on the half plugged into the computer. */
keyboard_status_t translator_status(void);
