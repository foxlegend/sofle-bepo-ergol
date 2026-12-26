// SPDX-License-Identifier: GPL-2.0-or-later
// The cheat sheet: what every key of this half types at the moment.
#pragma once

#include "keyboard_status.h"

/** Height of the cheat sheet, in pixels. Below it, the scene stays visible. */
#define CHEAT_SHEET_HEIGHT 103

/** The sheets. Each has its own title. */
typedef enum {
    SHEET_NONE, // show the scene instead
    SHEET_BASE,
    SHEET_SHIFT,
    SHEET_ALTGR,
    SHEET_ACCENT,
    SHEET_NAVIGATION,
    SHEET_NUMBERS,
    SHEET_SETTINGS,
    SHEET_COUNT,
} sheet_t;

/** Chooses the sheet that matches the keyboard at this moment. */
sheet_t cheat_sheet_wanted(const keyboard_status_t *status);

/**
 * Draws a sheet.
 *
 * @param age   time since the sheet appeared, in ms: it comes in with a short animation
 * @param blink alternates between true and false, for what waits for the user
 */
void cheat_sheet_draw(sheet_t sheet, bool is_left, uint32_t age, bool blink, const keyboard_status_t *status);
