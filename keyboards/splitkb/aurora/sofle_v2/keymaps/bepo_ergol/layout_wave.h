// SPDX-License-Identifier: GPL-2.0-or-later
// The animation played when the user switches between bépo and Ergo-L.
//
// This module only keeps the time. The lights draw a wave of color, the screens draw the name of
// the layout. Nothing waits for it: the keyboard already types in the new layout.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "layouts.h"

#define LAYOUT_WAVE_LIGHTS_DURATION 1000 // ms
#define LAYOUT_WAVE_SCREEN_DURATION 1900 // ms

/** Starts the animation when the layout differs from the last call, and ends it in due time. */
void layout_wave_follow(typing_layout_t layout);

/** Tells whether the animation is playing. */
bool layout_wave_is_playing(void);

/** Returns the time since the animation started, in ms, at most LAYOUT_WAVE_SCREEN_DURATION. */
uint16_t layout_wave_age(void);
