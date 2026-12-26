// SPDX-License-Identifier: GPL-2.0-or-later
// Layer numbers, shared by the keymap and by the code that draws the lights and screens.
#pragma once

/**
 * The layers of the keymap.
 *
 * The two typing layouts come first and their numbers must match `typing_layout_t`, because
 * selecting a layout makes the layer with the same number the default one.
 */
enum keymap_layer {
    LAYER_BEPO       = 0, // base layer, bépo
    LAYER_ERGOL      = 1, // base layer, Ergo-L
    LAYER_NAVIGATION = 2, // arrows, clipboard, function keys (hold Backspace)
    LAYER_NUMBERS    = 3, // number pad under the left hand (hold Enter)
    LAYER_SETTINGS   = 4, // keyboard settings (hold Backspace, then AltGr)
};
