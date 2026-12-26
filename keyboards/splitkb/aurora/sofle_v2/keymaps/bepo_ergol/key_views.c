// SPDX-License-Identifier: GPL-2.0-or-later
#include "key_views.h"

#include QMK_KEYBOARD_H
#include "custom_keycodes.h"
#include "font.h"
#include "icons.h"
#include "keymap_bepo.h"
#include "layers.h"
#include "legends.h"
#include "status_sync.h"

/** Look of a key that always does the same thing. */
typedef struct {
    uint8_t    keycode;
    key_view_t view;
} fixed_view_t;

static const fixed_view_t fixed_views[] = {
    {KC_UP, {ROLE_NAVIGATION, ICON_UP}},
    {KC_DOWN, {ROLE_NAVIGATION, ICON_DOWN}},
    {KC_LEFT, {ROLE_NAVIGATION, ICON_LEFT}},
    {KC_RGHT, {ROLE_NAVIGATION, ICON_RIGHT}},
    {KC_PGUP, {ROLE_NAVIGATION, ICON_PAGE_UP}},
    {KC_PGDN, {ROLE_NAVIGATION, ICON_PAGE_DOWN}},
    {KC_BSPC, {ROLE_ERASE, ICON_BACKSPACE}},
    {KC_DEL, {ROLE_ERASE, ICON_DELETE}},
    {KC_ESC, {ROLE_ERASE, ICON_ESCAPE}},
    {KC_ENT, {ROLE_ENTER, ICON_ENTER}},
    {KC_TAB, {ROLE_MOVED, ICON_TAB}},
    {KC_LSFT, {ROLE_SHIFT, ICON_SHIFT}},
    {KC_RSFT, {ROLE_SHIFT, ICON_SHIFT}},
    {KC_CAPS, {ROLE_SHIFT, ICON_CAPS_LOCK}},
    {KC_LALT, {ROLE_MODIFIER, ICON_ALT}},
    {KC_RALT, {ROLE_ALTGR, u'G'}},
    {KC_INS, {ROLE_SHORTCUT, u'I'}},
    {KC_APP, {ROLE_SHORTCUT, u'='}},
    {KC_MUTE, {ROLE_SETTING, ICON_MUTE}},
    {KC_VOLD, {ROLE_SETTING, u'-'}},
    {KC_VOLU, {ROLE_SETTING, u'+'}},
    {KC_MPRV, {ROLE_SETTING, u'«'}},
    {KC_MNXT, {ROLE_SETTING, u'»'}},
    {KC_MPLY, {ROLE_SETTING, u'>'}},
};

static const key_view_t nothing = {ROLE_OFF, NO_CHARACTER};

/** Tells whether a character is a letter with an accent, or one of the French ligatures. */
static bool is_accented_letter(character_t c) {
    const bool latin_1 = c >= u'À' && c <= u'ÿ' && c != u'×' && c != u'÷';
    return latin_1 || c == u'Œ' || c == u'œ' || c == u'ẞ';
}

/** Tells whether a character is a capital letter of the Latin-1 range. */
static bool is_capital(character_t c) {
    return (c >= u'A' && c <= u'Z') || (c >= u'À' && c <= u'Þ');
}

/** Tells whether a key is one of the eight where the fingers rest. Same places in both layouts. */
static bool is_home_key(uint8_t keycode) {
    switch (keycode) {
        case KC_A: // left hand
        case KC_S:
        case KC_D:
        case KC_F:
        case KC_J: // right hand
        case KC_K:
        case KC_L:
        case KC_SCLN:
            return true;
        default:
            return false;
    }
}

/** Look of a key of the Settings layer. The settings in force stand out. */
static key_view_t setting_view(uint16_t keycode, const keyboard_status_t *status) {
#define SETTING(is_active, symbol) ((key_view_t){(is_active) ? ROLE_ACTIVE_SETTING : ROLE_SETTING, symbol})
    static const character_t unicode_symbols[UNICODE_INPUT_COUNT] = {
        [UNICODE_INPUT_OFF] = u'-', [UNICODE_INPUT_WINCOMPOSE] = u'W', [UNICODE_INPUT_HEX] = u'H'};
    // Which AZERTY: the usual one, the new standard, or on Linux the basic and plain ones.
    static const character_t azerty_symbols[HOST_LAYOUT_COUNT] = {
        [HOST_US] = u'F', [HOST_AZERTY] = u'F', [HOST_BEPO] = u'F', [HOST_ERGOL] = u'F', [HOST_AZERTY_STANDARD] = u'N', [HOST_AZERTY_BASIC] = u'B', [HOST_AZERTY_PLAIN] = u'P'};
    switch (keycode) {
        case SET_HOST_US: return SETTING(status->host_layout == HOST_US, u'U');
        case SET_HOST_FR: return SETTING(host_layout_is_azerty(status->host_layout), azerty_symbols[status->host_layout]);
        case SET_HOST_BEPO: return SETTING(status->host_layout == HOST_BEPO, u'B');
        case SET_HOST_ERGOL: return SETTING(status->host_layout == HOST_ERGOL, u'E');
        case SET_LAYOUT_BEPO: return SETTING(status->layout == LAYOUT_BEPO, u'b');
        case SET_LAYOUT_ERGOL: return SETTING(status->layout == LAYOUT_ERGOL, u'e');
        case SET_SYSTEM_WINDOWS: return SETTING(status->host_system == SYSTEM_WINDOWS, u'W');
        case SET_SYSTEM_LINUX: return SETTING(status->host_system == SYSTEM_LINUX, u'L');
        case SET_SYSTEM_MACOS: return SETTING(status->host_system == SYSTEM_MACOS, u'M');
        case SET_UNICODE: return SETTING(status->unicode_input != UNICODE_INPUT_OFF, unicode_symbols[status->unicode_input]);
        case SET_HELP_COLORS: return SETTING(status->help_colors, u'?');
        case SET_PINNED_SHEET: return SETTING(status->pinned_sheet, u'a');
        case SET_SCENE: return SETTING(false, u'1' + status->scene);
        case QK_BOOT: return (key_view_t){ROLE_ERASE, ICON_FLASH};
        default: return SETTING(false, ICON_SETTINGS); // RGB keys
    }
#undef SETTING
}

/** Look of a fixed character of the Numbers and Navigation layers. */
static key_view_t fixed_character_view(uint16_t keycode) {
    const character_t c = fixed_keycode_character(keycode);
    if (is_digit(c)) return (key_view_t){ROLE_DIGIT, c};
    return (key_view_t){c == u'ê' ? ROLE_LETTER : ROLE_SIGN, c};
}

/** Look of a key that each system does its own way. */
static key_view_t editing_key_view(uint16_t keycode) {
    switch (keycode) {
        case WORD_LEFT: return (key_view_t){ROLE_NAVIGATION, ICON_WORD_LEFT};
        case WORD_RIGHT: return (key_view_t){ROLE_NAVIGATION, ICON_WORD_RIGHT};
        case ERASE_WORD: return (key_view_t){ROLE_ERASE, ICON_WORD_LEFT};
        case LINE_START: return (key_view_t){ROLE_NAVIGATION, ICON_HOME};
        case LINE_END: return (key_view_t){ROLE_NAVIGATION, ICON_END};
        default: return (key_view_t){ROLE_SHORTCUT, u'P'}; // SCREENSHOT
    }
}

/** Finds the look of Ctrl and of the Windows key, which trade places on a Mac. Returns false for other keys. */
static bool find_modifier_view(uint8_t keycode, const keyboard_status_t *status, key_view_t *view) {
    const bool is_ctrl = keycode == KC_LCTL || keycode == KC_RCTL;
    const bool is_gui  = keycode == KC_LGUI || keycode == KC_RGUI;
    if (!is_ctrl && !is_gui) return false;
    const bool acts_as_ctrl = is_ctrl != (status->host_system == SYSTEM_MACOS);
    *view                   = (key_view_t){ROLE_MODIFIER, acts_as_ctrl ? ICON_CTRL : legend_of_gui(status)};
    return true;
}

/** Finds the look of a key that always does the same thing. Returns false if it is not one. */
static bool find_fixed_view(uint8_t keycode, bool is_seen_through, const keyboard_status_t *status, key_view_t *view) {
    for (uint8_t i = 0; i < ARRAY_SIZE(fixed_views); i++) {
        if (fixed_views[i].keycode != keycode) continue;
        *view                    = fixed_views[i].view;
        const bool stays_visible = view->role == ROLE_SHIFT || view->role == ROLE_MODIFIER || view->role == ROLE_ALTGR;
        if (is_seen_through && !stays_visible) {
            view->role = ROLE_BACKGROUND;
        } else if (view->role == ROLE_MOVED && status->layout == LAYOUT_ERGOL) {
            view->role = ROLE_LETTER; // Tab is at its usual place in Ergo-L
        }
        return true;
    }
    return false;
}

/** Chooses the role of a key that types an ordinary character. */
static key_role_t character_role(character_t c, uint8_t keycode, bool is_seen_through, const keyboard_status_t *status) {
    if (is_seen_through) return ROLE_BACKGROUND;
    if (status->pending_accent) return ROLE_OFF; // does not go with the accent
    if (is_digit(c)) return ROLE_DIGIT;
    if (status->altgr || get_highest_layer(layer_state) == LAYER_NUMBERS) return ROLE_SIGN;
    if (keycode == BP_W) return ROLE_MOVED;
    if ((status->mods & MOD_MASK_SHIFT) && !is_capital(c)) return ROLE_SIGN;
    return is_home_key(keycode) ? ROLE_HOME : ROLE_LETTER;
}

/** Look of a key that goes with the pending accent. */
static key_view_t accented_view(character_t accented, uint8_t keycode, uint8_t extra_mods, const keyboard_status_t *status) {
    if (!font_find(accented)) { // the font lacks this letter: show the bare one
        keyboard_status_t without_accent = *status;
        without_accent.pending_accent    = NO_CHARACTER;
        return (key_view_t){ROLE_ACCENTED, legend_of_key(keycode, extra_mods, &without_accent).character};
    }
    // After ★, accented letters stand out and the other signs stay discreet.
    const bool stands_out = status->pending_accent != DEAD_STAR || is_accented_letter(accented);
    return (key_view_t){stands_out ? ROLE_ACCENTED : ROLE_SIGN, accented};
}

/** Look of a key that types a character. */
static key_view_t typing_view(uint8_t keycode, uint8_t extra_mods, bool is_seen_through, const keyboard_status_t *status) {
    const legend_t legend = legend_of_key(keycode, extra_mods, status);
    switch (legend.kind) {
        case LEGEND_PLAIN:
            return (key_view_t){character_role(legend.character, keycode, is_seen_through, status), legend.character};
        case LEGEND_DEAD_KEY:
            return (key_view_t){is_seen_through ? ROLE_BACKGROUND : ROLE_DEAD_KEY, legend.character};
        case LEGEND_ACCENTED:
            return accented_view(legend.character, keycode, extra_mods, status);
        default:
            return nothing;
    }
}

/** Look of a key that sends a basic keycode, possibly with modifiers. */
static key_view_t basic_view(uint8_t keycode, uint8_t extra_mods, bool is_seen_through, const keyboard_status_t *status) {
    key_view_t view;
    if (find_modifier_view(keycode, status, &view)) return view;
    if (find_fixed_view(keycode, is_seen_through, status, &view)) return view;
    if (keycode >= KC_F1 && keycode <= KC_F12) return (key_view_t){ROLE_FUNCTION, u'0' + (keycode - KC_F1 + 1) % 10};
    return typing_view(keycode, extra_mods, is_seen_through, status);
}

/** Look of a key that opens a layer when held. */
static key_view_t layer_tap_view(uint16_t keycode) {
    const bool to_navigation = QK_LAYER_TAP_GET_LAYER(keycode) == LAYER_NAVIGATION;
    return to_navigation ? (key_view_t){ROLE_TO_NAVIGATION, ICON_BACKSPACE} : (key_view_t){ROLE_TO_NUMBERS, ICON_ENTER};
}

/** Look of any keycode of the keymap. */
static key_view_t keycode_view(uint16_t keycode, bool is_seen_through) {
    const keyboard_status_t *status     = current_status();
    const uint8_t            basic      = keycode & 0xFF;
    const uint8_t            extra_mods = IS_QK_MODS(keycode) ? keycode_modifiers(keycode) : 0;

    if (keycode == KC_NO) return nothing;
    if (IS_QK_LAYER_TAP(keycode)) return layer_tap_view(keycode);
    if (IS_QK_ONE_SHOT_MOD(keycode)) return (key_view_t){ROLE_SHIFT, ICON_SHIFT};
    if (IS_QK_MOMENTARY(keycode)) return (key_view_t){ROLE_SETTING, ICON_SETTINGS};
    if (IS_QK_MOD_TAP(keycode) && basic == KC_ESC) return basic_view(KC_LCTL, 0, is_seen_through, status);
    if (IS_EDITING_KEY(keycode)) return editing_key_view(keycode);
    if (IS_CTRL_LETTER(keycode)) return (key_view_t){ROLE_SHORTCUT, u'A' + keycode - CTRL_LETTER('a')};
    if (IS_FIXED_CHARACTER(keycode)) return fixed_character_view(keycode);
    if (IS_QK_BASIC(keycode) || IS_QK_MODS(keycode) || IS_QK_MOD_TAP(keycode)) return basic_view(basic, extra_mods, is_seen_through, status);
    return setting_view(keycode, status);
}

key_view_t key_view(uint8_t row, uint8_t column) {
    const keypos_t position = {.row = row, .col = column};
    const uint8_t  layer    = layer_switch_get_layer(position);
    // A transparent key shows the layer below. It stays in the background, so that the keys of
    // the open layer stand out.
    const bool is_seen_through = layer < get_highest_layer(layer_state);
    return keycode_view(keymap_key_to_keycode(layer, position), is_seen_through);
}
