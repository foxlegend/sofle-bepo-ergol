// SPDX-License-Identifier: GPL-2.0-or-later
// The choices the user makes on the Settings layer. They survive a power cycle.
#pragma once

#include "host_layouts.h"
#include "layouts.h"

/** How to send the characters that neither the host layout nor Windows-1252 contains. */
typedef enum {
    UNICODE_INPUT_OFF,        // do not send them
    UNICODE_INPUT_WINCOMPOSE, // through the WinCompose program
    UNICODE_INPUT_WINDOWS,    // through Windows' own hexadecimal input
    UNICODE_INPUT_COUNT,
} unicode_input_t;

/** Animated scene shown on the screens while typing. */
typedef enum { SCENE_AURORA,
               SCENE_GARDEN,
               SCENE_FIREFLIES,
               SCENE_GALAXY,
               SCENE_COUNT } scene_id_t;

/** Everything the keyboard remembers. */
typedef struct {
    host_layout_t   host;          // layout set on the computer
    typing_layout_t layout;        // layout the user types in
    unicode_input_t unicode_input; // fallback for rare characters
    scene_id_t      scene;         // scene on the screens
    bool            help_colors;   // light the keys by role, instead of the usual RGB effects
    bool            pinned_sheet;  // keep the cheat sheet on the screens at all times
} user_settings_t;

/** Returns the current settings, reading them from persistent memory the first time. */
const user_settings_t *user_settings(void);

/** Replaces the settings and saves them. */
void user_settings_save(user_settings_t settings);
