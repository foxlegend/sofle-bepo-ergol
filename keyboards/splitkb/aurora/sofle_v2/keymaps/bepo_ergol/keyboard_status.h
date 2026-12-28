// SPDX-License-Identifier: GPL-2.0-or-later
// A snapshot of the keyboard, for the lights and the screens.
#pragma once

#include "user_settings.h"

/**
 * What the lights and screens need to know. The half plugged into the computer sends it to the
 * other one, hence the compact layout: it must stay the same on both sides.
 */
typedef struct __attribute__((packed)) {
    uint8_t     host_layout : 3;   // host_layout_t
    uint8_t     unicode_input : 2; // unicode_input_t
    uint8_t     scene : 2;         // scene_id_t
    uint8_t     layout : 1;        // typing_layout_t
    uint8_t     help_colors : 1;
    uint8_t     pinned_sheet : 1;
    uint8_t     caps_lock : 1;
    uint8_t     altgr : 1;       // AltGr is held, or was tapped
    uint8_t     host_system : 2; // host_system_t
    uint8_t     mods;            // modifiers held, or waiting for the next key (one-shot)
    character_t pending_accent;  // dead key or DEAD_STAR waiting for a letter, or NO_CHARACTER
} keyboard_status_t;
