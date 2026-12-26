// SPDX-License-Identifier: GPL-2.0-or-later
// Puts the picture of each screen together: scene, cheat sheet, banner and status line.
#pragma once

/** Draws the next picture of this half's screen. Call it from oled_task_user(). */
void screen_draw(void);
