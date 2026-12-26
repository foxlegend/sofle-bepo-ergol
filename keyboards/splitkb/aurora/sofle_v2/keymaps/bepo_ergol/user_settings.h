// SPDX-License-Identifier: GPL-2.0-or-later
// The choices the user makes on the Settings layer. They survive a power cycle.
#pragma once

#include "layouts.h"
#include "typing_method.h"

/** Animated scene shown on the screens while typing. */
typedef enum { SCENE_AURORA,
               SCENE_GARDEN,
               SCENE_FIREFLIES,
               SCENE_GALAXY,
               SCENE_COUNT } scene_id_t;

/** Everything the keyboard remembers. */
typedef struct {
    host_t          host;          // system and layout of the computer
    typing_layout_t layout;        // layout the user types in
    unicode_input_t unicode_input; // always one that `host` can use
    scene_id_t      scene;         // scene on the screens
    bool            help_colors;   // light the keys by role, instead of the usual RGB effects
    bool            pinned_sheet;  // keep the cheat sheet on the screens at all times
} user_settings_t;

/** Returns the current settings, reading them from persistent memory the first time. */
const user_settings_t *user_settings(void);

/** Replaces the settings and saves them. */
void user_settings_save(user_settings_t settings);
