// SPDX-License-Identifier: GPL-2.0-or-later
// The keys of the Settings layer.
#pragma once

#include <stdint.h>

/** Makes and saves the choice of a key of `enum setting_keycode`. */
void setting_key_apply(uint16_t keycode);
