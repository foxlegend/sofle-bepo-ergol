// SPDX-License-Identifier: GPL-2.0-or-later
#include "legends.h"

#include QMK_KEYBOARD_H
#include "dead_keys.h"
#include "icons.h"
#include "layouts.h"
#include "typing_method.h"

/** Tells whether the computer can receive a character with the current settings. */
static bool can_be_sent(character_t c, const keyboard_status_t *status) {
    const host_t    host = {status->host_system, status->host_layout};
    host_sequence_t keys;
    return choose_typing_method(host, status->unicode_input, c, &keys) != METHOD_NONE;
}

/** Returns the sign to draw for a dead key. Horn and hook only exist attached to a letter. */
static character_t drawn_sign(character_t dead_key) {
    switch (dead_key) {
        case DEAD_STAR:
            return STAR_SIGN;
        case DEAD_HORN:
            return u',';
        case DEAD_HOOK:
            return u'?';
        default:
            return dead_key_sign(dead_key);
    }
}

/** Reads the character a key is on, with every modifier of the snapshot applied. */
static character_t current_character(key_index_t key, uint8_t level, bool shift, const keyboard_status_t *status) {
    const bool caps_lock_applies = status->caps_lock && layout_caps_lock_affects(status->layout, key, level);
    return layout_character(status->layout, key, level + (shift != caps_lock_applies));
}

legend_t legend_of_key(uint8_t keycode, uint8_t extra_mods, const keyboard_status_t *status) {
    const key_index_t key = key_index(keycode);
    if (key == NOT_A_CHARACTER_KEY) return (legend_t){LEGEND_NONE, NO_CHARACTER};

    const bool        altgr      = status->altgr || (extra_mods & MOD_BIT(KC_RALT));
    const bool        shift      = (status->mods | extra_mods) & MOD_MASK_SHIFT;
    const uint8_t     level      = layout_level(status->layout, key, altgr, status->pending_accent == DEAD_STAR);
    const bool        after_star = level == LEVEL_STAR;
    const character_t c          = current_character(key, level, shift, status);

    if (!c) return (legend_t){LEGEND_EMPTY, NO_CHARACTER};
    if (c == DEAD_STAR) return (legend_t){LEGEND_DEAD_KEY, STAR_SIGN};
    if (is_dead_key(c)) {
        const character_t sign = c == DEAD_GREEK ? u'α' : drawn_sign(c); // clearer on a key than the micro sign
        return (legend_t){after_star ? LEGEND_ACCENTED : LEGEND_DEAD_KEY, sign};
    }

    if (is_dead_key(status->pending_accent)) {
        const character_t accented = dead_key_combine(status->pending_accent, c);
        if (accented) return (legend_t){can_be_sent(accented, status) ? LEGEND_ACCENTED : LEGEND_UNREACHABLE, accented};
    }
    if (!can_be_sent(c, status)) return (legend_t){LEGEND_UNREACHABLE, c};
    return (legend_t){after_star ? LEGEND_ACCENTED : LEGEND_PLAIN, c};
}

character_t legend_of_gui(const keyboard_status_t *status) {
    return status->host_system == SYSTEM_MACOS ? ICON_COMMAND : ICON_GUI;
}

character_t legend_of_pending_accent(const keyboard_status_t *status) {
    return status->pending_accent ? drawn_sign(status->pending_accent) : NO_CHARACTER;
}
