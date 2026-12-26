// SPDX-License-Identifier: GPL-2.0-or-later
#include "editing_keys.h"

#include "custom_keycodes.h"

/** One key of the Navigation layer, as a QMK keycode for each kind of computer. */
typedef struct {
    uint16_t on_pc;  // Windows and Linux
    uint16_t on_mac; // macOS
} editing_shortcut_t;

/** Place of a key in the table below. */
#define RANK(keycode) ((keycode) - EDITING_KEY_FIRST)

static const editing_shortcut_t editing_shortcuts[EDITING_KEY_COUNT] = {
    [RANK(WORD_LEFT)]  = {C(KC_LEFT), A(KC_LEFT)},
    [RANK(WORD_RIGHT)] = {C(KC_RGHT), A(KC_RGHT)},
    [RANK(ERASE_WORD)] = {C(KC_BSPC), A(KC_BSPC)},
    [RANK(LINE_START)] = {KC_HOME, G(KC_LEFT)},
    [RANK(LINE_END)]   = {KC_END, G(KC_RGHT)},
    [RANK(SCREENSHOT)] = {KC_PSCR, G(S(KC_5))},
};

uint8_t main_shortcut_mod(host_system_t system) {
    return system == SYSTEM_MACOS ? MOD_BIT(KC_LGUI) : MOD_BIT(KC_LCTL);
}

void editing_key_send(uint16_t keycode, host_system_t system, bool pressed) {
    const editing_shortcut_t *shortcut = &editing_shortcuts[RANK(keycode)];
    const uint16_t            sent     = system == SYSTEM_MACOS ? shortcut->on_mac : shortcut->on_pc;
    if (pressed) {
        register_code16(sent);
    } else {
        unregister_code16(sent);
    }
}
