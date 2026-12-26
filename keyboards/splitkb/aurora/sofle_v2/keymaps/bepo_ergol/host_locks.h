// SPDX-License-Identifier: GPL-2.0-or-later
// Caps Lock and Num Lock of the computer, which may differ from what the keyboard wants.
#pragma once

#include <stdbool.h>

/** The locks of the computer that change what our keys give. */
typedef enum {
    LOCK_CAPS,
    LOCK_NUM,
    LOCK_COUNT,
} host_lock_t;

/**
 * Tells whether a lock is on. The computer says it with a light, but a little late: right after
 * host_lock_tap(), the answer is what the tap must have done.
 */
bool host_lock_is_on(host_lock_t lock);

/** Taps the key of a lock, under the current modifiers. */
void host_lock_tap(host_lock_t lock);

/**
 * Switches off the Caps Lock of the computer, if somebody left it on from another keyboard. Ours
 * is separate: with both, capitals would become small letters. Does nothing most of the time.
 */
void host_locks_release_caps(void);
