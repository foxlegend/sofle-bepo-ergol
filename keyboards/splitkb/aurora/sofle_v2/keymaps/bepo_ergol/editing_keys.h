// SPDX-License-Identifier: GPL-2.0-or-later
// Keys whose effect is the same everywhere, but not the shortcut: a Mac jumps by words with
// Option, other systems with Ctrl.
#pragma once

#include QMK_KEYBOARD_H
#include "host_layouts.h"

/** Returns the modifier of the usual shortcuts (copy, save...): Ctrl, or Command on a Mac. */
uint8_t main_shortcut_mod(host_system_t system);

/** Presses or releases one of the `editing_keycode` keys, with the shortcut of the system. */
void editing_key_send(uint16_t keycode, host_system_t system, bool pressed);
