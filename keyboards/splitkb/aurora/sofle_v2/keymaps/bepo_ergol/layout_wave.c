// SPDX-License-Identifier: GPL-2.0-or-later
#include "layout_wave.h"

#include QMK_KEYBOARD_H
#include "sync_timer.h"

static bool     is_playing = false;
static uint32_t start_time;

void layout_wave_follow(typing_layout_t layout) {
    static bool            has_previous = false; // no animation when the keyboard is plugged in
    static typing_layout_t previous;

    if (has_previous && layout != previous) {
        is_playing = true;
        start_time = sync_timer_read32();
    }
    has_previous = true;
    previous     = layout;
    if (is_playing && layout_wave_age() >= LAYOUT_WAVE_SCREEN_DURATION) is_playing = false;
}

bool layout_wave_is_playing(void) {
    return is_playing;
}

uint16_t layout_wave_age(void) {
    // Signed, because the clock shared by the two halves can step back by a few milliseconds.
    const int32_t age = sync_timer_read32() - start_time;
    return MAX(0, MIN(age, LAYOUT_WAVE_SCREEN_DURATION));
}
