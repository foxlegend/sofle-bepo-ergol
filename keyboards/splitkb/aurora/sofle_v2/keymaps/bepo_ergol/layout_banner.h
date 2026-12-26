// SPDX-License-Identifier: GPL-2.0-or-later
// The name of the layout, written big across the screen when the user switches.
#pragma once

#include "canvas.h"
#include "layouts.h"

/**
 * Draws the name of the layout over the scene, for as long as the layout wave plays.
 *
 * A curtain of light crosses both screens and uncovers the letters. At the end everything
 * dissolves into what the screen should show.
 *
 * @param scene the animated scene alone, used as a faded background
 * @param under the finished picture that the banner covers
 */
void layout_banner_draw(typing_layout_t layout, bool is_left, const picture_t *scene, const picture_t *under);
