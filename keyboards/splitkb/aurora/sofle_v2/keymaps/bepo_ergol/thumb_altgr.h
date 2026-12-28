// SPDX-License-Identifier: GPL-2.0-or-later
// AltGr, under the right thumb: held, or tapped for the next character only.
#pragma once

#include QMK_KEYBOARD_H

/**
 * Follows the AltGr key. Call it first for every key event.
 *
 * The thumb that holds AltGr is also the one of the space bar: tapping AltGr, then Space, spares it
 * from pressing both. As with Shift, a second tap cancels the first one, and a tapped AltGr is
 * forgotten after ONESHOT_TIMEOUT.
 *
 * QMK's own one-shot keys can't do it: they would send AltGr to the computer.
 */
void thumb_altgr_process(uint16_t keycode, const keyrecord_t *record);

/** Tells whether AltGr is held, or was tapped and waits for a character. */
bool thumb_altgr_is_active(void);

/** Uses up, or forgets, a tapped AltGr. Does nothing when it is held. */
void thumb_altgr_clear_tap(void);

/** Forgets everything, the held key included. */
void thumb_altgr_reset(void);

/** Forgets a tapped AltGr that waited for too long. Call it continuously. */
void thumb_altgr_task(void);
