// SPDX-License-Identifier: GPL-2.0-or-later
#include "custom_keycodes.h"

character_t fixed_keycode_character(uint16_t keycode) {
    switch (keycode) {
        case FIX_EURO:
            return u'€';
        case FIX_E_CIRCUMFLEX:
            return u'ê';
        case FIX_PER_MILLE:
            return u'‰';
        case FIX_PRIME:
            return u'′';
        case FIX_DOUBLE_PRIME:
            return u'″';
        case FIX_DEGREE:
            return u'°';
        default:
            return keycode - FIXED_FIRST;
    }
}

uint8_t keycode_modifiers(uint16_t keycode) {
    // QMK packs them in 5 bits: four modifiers, and one bit telling which hand they belong to.
    const uint8_t packed        = QK_MODS_GET_MODS(keycode);
    const uint8_t mods          = packed & 0x0F;
    const bool    is_right_hand = packed & 0x10;
    return is_right_hand ? mods << 4 : mods;
}
