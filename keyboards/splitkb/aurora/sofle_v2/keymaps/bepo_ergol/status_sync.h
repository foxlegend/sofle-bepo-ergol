// SPDX-License-Identifier: GPL-2.0-or-later
// Keeps both halves of the keyboard aware of the same status.
#pragma once

#include "keyboard_status.h"

/** Prepares the exchange between the halves. Call it once at start-up, on both. */
void status_sync_init(void);

/** Refreshes the status and shares it. Call it continuously, on both halves. */
void status_sync_task(void);

/** Returns the latest status known to this half. */
const keyboard_status_t *current_status(void);
