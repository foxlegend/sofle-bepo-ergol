// SPDX-License-Identifier: GPL-2.0-or-later
#include "sky.h"

#include "pixel_math.h"

#define SHOOTING_STAR_FLIGHT 800 // ms
#define SHOOTING_STAR_LENGTH 16
#define SHOOTING_STAR_SOLID_PART 7 // the rest of the tail is dotted

void draw_stars(uint8_t seed, uint8_t count, uint8_t lowest_y, uint32_t time) {
    for (uint8_t i = 0; i < count; i++) {
        const uint8_t star       = seed + i;
        const bool    is_visible = ((time >> 7) + noise(star * 3)) % 31 > 1; // each goes out briefly, in turn
        if (is_visible) canvas_set(noise(star * 7) % SCREEN_WIDTH, noise(star * 13 + 5) % lowest_y, true);
    }
}

void draw_shooting_star(const scene_frame_t *frame) {
    const uint32_t age = frame->time - frame->activity->shooting_star_time;
    if (age >= SHOOTING_STAR_FLIGHT) return;

    const int16_t head_x = 34 - (int16_t)(age / 14), head_y = 3 + age / 28;
    for (uint8_t i = 0; i < SHOOTING_STAR_LENGTH; i++) {
        if (i < SHOOTING_STAR_SOLID_PART || i % 2) canvas_set(head_x + i, head_y - i / 2, true);
    }
}
