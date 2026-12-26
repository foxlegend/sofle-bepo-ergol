// SPDX-License-Identifier: GPL-2.0-or-later
// Refines QMK's one-shot Shift, which sits under the left thumb.
#pragma once

#include QMK_KEYBOARD_H

/**
 * Adds two rules to a Shift that was tapped, not held:
 * - tapping it again cancels it;
 * - it does not affect the space bar. A no-break space typed by accident is invisible and breaks
 *   source code; holding Shift still types one.
 *
 * Call it first for every key event.
 *
 * @return false when the event is fully handled and must not be processed further
 */
bool thumb_shift_process(uint16_t keycode, keyrecord_t *record);
