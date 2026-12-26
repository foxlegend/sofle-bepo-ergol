// SPDX-License-Identifier: GPL-2.0-or-later
// Pieces of night sky shared by the scenes.
#pragma once

#include "scene.h"

/** Scatters twinkling stars above a height. Each seed gives another sky. */
void draw_stars(uint8_t seed, uint8_t count, uint8_t lowest_y, uint32_t time);

/** Draws the shooting star, if one is crossing the sky. */
void draw_shooting_star(const scene_frame_t *frame);
