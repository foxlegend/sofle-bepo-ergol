// SPDX-License-Identifier: GPL-2.0-or-later
#include "scene.h"

#include QMK_KEYBOARD_H
#include "status_sync.h"
#include "sync_timer.h"

/** Distance between the left edges of the two screens in the panorama, in pixels. */
#define RIGHT_SCREEN_X 40

static const scene_t *const scenes[SCENE_COUNT] = {
    [SCENE_AURORA]    = &aurora_scene,
    [SCENE_GARDEN]    = &garden_scene,
    [SCENE_FIREFLIES] = &fireflies_scene,
    [SCENE_GALAXY]    = &galaxy_scene,
};

/** Gathers what a scene needs. */
static scene_frame_t make_frame(bool is_left, uint32_t time) {
    return (scene_frame_t){
        .is_left    = is_left,
        .panorama_x = is_left ? 0 : RIGHT_SCREEN_X,
        .time       = time,
        .activity   = typing_activity(),
    };
}

void scene_draw(scene_id_t id, bool is_left, uint32_t time) {
    const scene_frame_t frame = make_frame(is_left, time);
    scenes[id]->draw(&frame);
}

void scene_on_key(uint8_t x, uint8_t row) {
    const scene_t *scene = scenes[current_status()->scene];
    if (!scene->on_key) return;
    const scene_frame_t frame = make_frame(is_keyboard_left(), sync_timer_read32());
    scene->on_key(&frame, x, row);
}
