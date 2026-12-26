// SPDX-License-Identifier: GPL-2.0-or-later
// The animated scenes shown while typing.
//
// Each scene spans both screens, with the gap between the halves in the middle: the picture is
// one panorama. A scene draws above the status line and reacts to the typing.
#pragma once

#include "typing_activity.h"
#include "user_settings.h"

/** Height at which the status line starts: scenes draw above it. */
#define STATUS_LINE_Y 114

/** What a scene needs to draw one picture. */
typedef struct {
    bool                     is_left;    // which screen is being drawn
    int16_t                  panorama_x; // place of this screen's left edge in the panorama
    uint32_t                 time;       // ms, shared by both halves
    const typing_activity_t *activity;   // how the user is typing
} scene_frame_t;

/** A scene: a pair of functions. */
typedef struct {
    /** Draws one picture on the dark canvas. */
    void (*draw)(const scene_frame_t *frame);
    /** Reacts to a key pressed on this half, or NULL. `x` is the column of pixels above the key. */
    void (*on_key)(const scene_frame_t *frame, uint8_t x, uint8_t row);
} scene_t;

extern const scene_t aurora_scene;    // northern lights over mountains, a cabin and a lake
extern const scene_t garden_scene;    // Japanese garden: cherry tree, torii and pond
extern const scene_t fireflies_scene; // forest at night, with an owl and a deer
extern const scene_t galaxy_scene;    // Milky Way, observatory and constellations

/** Draws a scene. */
void scene_draw(scene_id_t id, bool is_left, uint32_t time);

/** Tells the current scene about a key press. Meant for typing_activity_update(). */
void scene_on_key(uint8_t x, uint8_t row);
