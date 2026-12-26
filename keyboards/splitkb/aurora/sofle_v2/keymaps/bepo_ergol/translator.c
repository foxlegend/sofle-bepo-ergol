// SPDX-License-Identifier: GPL-2.0-or-later
#include "translator.h"

#include "auto_repeat.h"
#include "character_sender.h"
#include "custom_keycodes.h"
#include "dead_keys.h"
#include "editing_keys.h"
#include "layouts.h"
#include "setting_keys.h"
#include "thumb_shift.h"

/** Modifiers that make a shortcut. AltGr is not one of them: it selects a level. */
#define SHORTCUT_MODS (MOD_MASK_CTRL | MOD_BIT(KC_LALT) | MOD_MASK_GUI)

/** What the translator remembers between two key events. */
static struct {
    bool        altgr_held;
    bool        caps_lock;
    bool        star_pending;                     // ★ was just typed
    character_t pending_dead_key;                 // accent waiting for a letter. Can coexist with ★: ¯ ★ z = ǣ
    uint8_t     host_key_of_key[KEY_INDEX_COUNT]; // keycode each key keeps down on the computer, or 0
    uint8_t     host_key_of_fixed[FIXED_COUNT];   // same, for the fixed characters of the layers
} state;

/** Modifiers in play when a key is pressed. */
typedef struct {
    uint8_t held;   // really held down; put back after each character
    uint8_t active; // held, or waiting for this key (one-shot, or part of the keycode)
} active_mods_t;

/** What remains of a keycode once its layer or modifier side is set apart. */
typedef struct {
    uint8_t keycode;    // basic keycode
    uint8_t extra_mods; // modifiers the keycode itself asks for, as in S(KC_1)
    bool    is_typed;   // false when QMK must handle it: layer keys, held dual-role keys...
} typed_key_t;

// ---------------------------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------------------------

/** Releases everything on the computer and forgets pending accents, before a change of layout. */
static void reset_typing(void) {
    clear_keyboard();
    auto_repeat_stop();
    memset(&state, 0, sizeof(state));
}

/** Makes the base layer of the current layout the default one. */
static void select_base_layer(void) {
    default_layer_set((layer_state_t)1 << user_settings()->layout);
}

/**
 * On a Mac, exchanges Ctrl and Command: the finger that copies on a PC also copies there. QMK does
 * it for every key that gives a modifier.
 */
static void arrange_modifiers(void) {
    const bool is_mac            = user_settings()->host.system == SYSTEM_MACOS;
    keymap_config.swap_lctl_lgui = is_mac;
    keymap_config.swap_rctl_rgui = is_mac;
}

void translator_init(void) {
    select_base_layer();
    arrange_modifiers();
}

void translator_task(void) {
    auto_repeat_task();
}

void translator_set_host(host_t host) {
    reset_typing();
    user_settings_t settings = *user_settings();
    settings.host            = host;
    if (!unicode_input_is_possible(host, settings.unicode_input)) settings.unicode_input = UNICODE_INPUT_OFF;
    user_settings_save(settings);
    arrange_modifiers();
}

void translator_set_layout(typing_layout_t layout) {
    reset_typing();
    user_settings_t settings = *user_settings();
    settings.layout          = layout;
    user_settings_save(settings);
    select_base_layer();
}

// ---------------------------------------------------------------------------------------------
// Reading a key event
// ---------------------------------------------------------------------------------------------

/** Returns the modifiers waiting for the next key. None when the option is compiled out. */
static uint8_t waiting_mods(void) {
#ifndef NO_ACTION_ONESHOT
    return get_oneshot_mods();
#else
    return 0;
#endif
}

/** Reads the modifiers in play, and uses up the ones that were waiting for this key. */
static active_mods_t consume_mods(void) {
    active_mods_t mods = {.held = get_mods()};
    mods.active        = mods.held | get_weak_mods() | waiting_mods();
#ifndef NO_ACTION_ONESHOT
    clear_oneshot_mods();
#endif
    clear_weak_mods();
    return mods;
}

/** Finds the key behind MT(), LT(), S(), ALGR(), C()... */
static typed_key_t read_typed_key(uint16_t keycode, const keyrecord_t *record) {
    if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
        return (typed_key_t){.keycode = keycode & 0xFF, .is_typed = record->tap.count};
    }
    if (IS_QK_MODS(keycode)) {
        return (typed_key_t){.keycode = keycode & 0xFF, .extra_mods = keycode_modifiers(keycode), .is_typed = true};
    }
    return (typed_key_t){.keycode = keycode & 0xFF, .is_typed = keycode <= 0xFF};
}

// ---------------------------------------------------------------------------------------------
// Typing a character
// ---------------------------------------------------------------------------------------------

/** Types a character, and repeats it for as long as its key is held. Returns the keycode left down. */
static uint8_t type_and_hold(character_t c, uint8_t held_mods, uint16_t key_id) {
    const uint8_t left_down = sender_press(c, 0, held_mods);
    if (!left_down) auto_repeat_start(c, key_id); // the computer will not repeat it by itself
    return left_down;
}

/** Types what the pending accent gives with this character, then forgets the accent. */
static void type_accented(character_t c, uint8_t held_mods) {
    const character_t accent = state.pending_dead_key;
    state.pending_dead_key   = NO_CHARACTER;

    if (c == u' ' && user_settings()->layout == LAYOUT_ERGOL) {
        sender_type(dead_key_followed_by_space(accent), 0, held_mods);
        return;
    }
    if (c == u' ' || c == accent) { // the way to get the sign alone
        sender_type(dead_key_sign(accent), 0, held_mods);
        return;
    }
    const character_t combined = is_dead_key(c) ? NO_CHARACTER : dead_key_combine(accent, c);
    if (combined) {
        sender_type(combined, 0, held_mods);
        return;
    }
    // They do not combine: the sign first, then the character on its own.
    sender_type(dead_key_sign(accent), 0, held_mods);
    if (is_dead_key(c)) {
        state.pending_dead_key = c;
    } else {
        sender_type(c, 0, held_mods);
    }
}

/**
 * Handles shortcuts made with the top row, where bépo and Ergo-L disagree about digits.
 *
 * Ergo-L types digits directly. In bépo they need Shift, so Ctrl+key means the digit, except for
 * + - / * whose shortcuts (zoom, comment) are used as signs. The Windows key always means the digit,
 * and so does Ctrl on a Mac, where it switches desktops.
 *
 * @return false when the key is not a digit shortcut
 */
static bool type_digit_shortcut(key_index_t key, active_mods_t mods) {
    const typing_layout_t layout        = user_settings()->layout;
    const character_t     plain         = layout_character(layout, key, LEVEL_PLAIN);
    const character_t     shifted       = layout_character(layout, key, LEVEL_SHIFT);
    const uint8_t         shortcut_mods = mods.active & SHORTCUT_MODS;
    const uint8_t         shift_mods    = mods.active & MOD_MASK_SHIFT;

    if (is_digit(plain)) {
        sender_type_digit_shortcut(plain, shortcut_mods | shift_mods, mods.held);
        return true;
    }
    const bool    is_mac          = user_settings()->host.system == SYSTEM_MACOS;
    const uint8_t digit_only_mods = is_mac ? MOD_MASK_CTRL : MOD_MASK_GUI;
    const bool    is_useful_sign  = plain == u'+' || plain == u'-' || plain == u'/' || plain == u'*';
    const bool    wants_digit     = shift_mods || (shortcut_mods & digit_only_mods) || !is_useful_sign;
    if (!is_digit(shifted) || !wants_digit) return false;

    sender_type_digit_shortcut(shifted, shortcut_mods, mods.held);
    return true;
}

/** Sends a shortcut on a character: Ctrl+C, Alt+F... */
static void type_shortcut(key_index_t key, character_t c, active_mods_t mods) {
    state.pending_dead_key = NO_CHARACTER;
    if (c >= 0x80) return; // no program has a shortcut on é, « or a dead key

    // Shift already chose the character, for instance ";". Only the space bar still needs it.
    uint8_t shortcut_mods = mods.active & SHORTCUT_MODS;
    if (c == u' ') shortcut_mods |= mods.active & MOD_MASK_SHIFT;
    state.host_key_of_key[key] = sender_press(c, shortcut_mods, mods.held);
}

/** Types a character outside any shortcut: starts an accent, completes one, or sends it. */
static void type_text(key_index_t key, character_t c, active_mods_t mods) {
    if (c == DEAD_STAR) {
        state.star_pending = true;
    } else if (state.pending_dead_key) {
        type_accented(c, mods.held);
    } else if (is_dead_key(c)) {
        state.pending_dead_key = c;
    } else {
        state.host_key_of_key[key] = type_and_hold(c, mods.held, key);
    }
}

/** Handles the press of a key that types a character. */
static void press_character_key(key_index_t key, active_mods_t mods) {
    const typing_layout_t layout      = user_settings()->layout;
    const bool            altgr       = state.altgr_held || (mods.active & MOD_BIT(KC_RALT));
    const bool            is_shortcut = mods.active & SHORTCUT_MODS;

    if (is_shortcut && !altgr && type_digit_shortcut(key, mods)) return;

    const uint8_t level = layout_level(layout, key, altgr, state.star_pending && !is_shortcut);
    state.star_pending  = false;

    bool shift = mods.active & MOD_MASK_SHIFT;
    if (state.caps_lock && !is_shortcut && layout_caps_lock_affects(layout, key, level)) shift = !shift;

    character_t c = layout_character(layout, key, level + shift);
    if (is_shortcut && (c == NO_BREAK_SPACE || c == NARROW_NO_BREAK_SPACE)) c = u' '; // Ctrl+Shift+Space
    if (!c) return;

    if (is_shortcut) {
        type_shortcut(key, c, mods);
    } else {
        type_text(key, c, mods);
    }
}

/** Handles the release of a key that types a character. */
static void release_character_key(key_index_t key) {
    auto_repeat_release(key);
    if (state.host_key_of_key[key]) unregister_code(state.host_key_of_key[key]);
    state.host_key_of_key[key] = 0;
}

/**
 * Lets keys such as Enter, arrows or F1 through, dropping any pending accent.
 *
 * @return false when the key only cancelled the accent (Backspace, Escape)
 */
static bool process_other_key(uint8_t keycode, bool pressed) {
    const bool accent_pending = state.pending_dead_key || state.star_pending;
    if (!pressed || !accent_pending || IS_MODIFIER_KEYCODE(keycode)) return true;

    state.pending_dead_key = NO_CHARACTER;
    state.star_pending     = false;
    return keycode != KC_BSPC && keycode != KC_ESC;
}

// ---------------------------------------------------------------------------------------------
// Keys that do not depend on the layout
// ---------------------------------------------------------------------------------------------

/** Handles Ctrl (or Command) + a fixed letter: the clipboard keys of the Navigation layer. */
static void press_ctrl_letter(uint16_t keycode) {
    const active_mods_t mods   = consume_mods();
    character_t         letter = u'a' + keycode - CTRL_LETTER('a');
    if (mods.active & MOD_MASK_SHIFT) letter = to_upper_case(letter);
    sender_type(letter, (mods.active & SHORTCUT_MODS) | main_shortcut_mod(user_settings()->host.system), mods.held);
}

/** Handles a key such as "previous word". A pending accent is dropped. */
static void process_editing_key(uint16_t keycode, bool pressed) {
    if (pressed) {
        state.pending_dead_key = NO_CHARACTER;
        state.star_pending     = false;
    }
    editing_key_send(keycode, user_settings()->host.system, pressed);
}

/** Handles a fixed character: the number pad, and ê on the Navigation layer. */
static void process_fixed_character(uint16_t keycode, bool pressed) {
    uint8_t *host_key = &state.host_key_of_fixed[keycode - FIXED_FIRST];
    if (!pressed) {
        auto_repeat_release(keycode);
        if (*host_key) unregister_code(*host_key);
        *host_key = 0;
        return;
    }
    const active_mods_t mods          = consume_mods();
    const uint8_t       shortcut_mods = mods.active & SHORTCUT_MODS;
    character_t         c             = fixed_keycode_character(keycode);
    if (mods.active & MOD_MASK_SHIFT) c = to_upper_case(c);
    state.star_pending = false;

    if (shortcut_mods && is_digit(c)) {
        sender_type_digit_shortcut(c, shortcut_mods, mods.held);
    } else if (shortcut_mods) {
        *host_key = sender_press(c, shortcut_mods, mods.held);
    } else if (state.pending_dead_key) {
        type_accented(c, mods.held);
    } else {
        *host_key = type_and_hold(c, mods.held, keycode);
    }
}

/**
 * Handles the case where the computer already uses bépo and the user types bépo: every key can
 * go through, except where this keyboard departs from the standard.
 *
 * @return false when the key was handled here
 */
static bool process_native_bepo(uint16_t keycode, bool pressed) {
    const uint8_t     mods     = get_mods() | waiting_mods();
    const bool        is_altgr = mods & MOD_BIT(KC_RALT);
    const key_index_t key      = IS_QK_BASIC(keycode) ? key_index(keycode) : NOT_A_CHARACTER_KEY;
    if (!pressed || !is_altgr || key == NOT_A_CHARACTER_KEY) return true;

    const uint8_t level = mods & MOD_MASK_SHIFT ? LEVEL_ALTGR_SHIFT : LEVEL_ALTGR;
    if (!layout_departs_from_bepo(key, level)) return true;
    sender_type(layout_character(LAYOUT_BEPO, key, level), 0, consume_mods().held);
    return false;
}

// ---------------------------------------------------------------------------------------------
// Entry points
// ---------------------------------------------------------------------------------------------

/** Handles the keys whose meaning depends on the layout. Same return value as below. */
static bool process_layout_key(uint16_t keycode, keyrecord_t *record) {
    const bool        pressed = record->event.pressed;
    const typed_key_t typed   = read_typed_key(keycode, record);
    if (!typed.is_typed) return true;

    // AltGr and Caps Lock are kept from the computer: they act on our layout, not on its own.
    if (typed.keycode == KC_RALT) {
        state.altgr_held = pressed;
        return false;
    }
    if (typed.keycode == KC_CAPS) {
        if (pressed) state.caps_lock = !state.caps_lock;
        return false;
    }

    const key_index_t key = key_index(typed.keycode);
    if (key == NOT_A_CHARACTER_KEY) return process_other_key(typed.keycode, pressed);

    if (pressed) {
        active_mods_t mods = consume_mods();
        mods.active |= typed.extra_mods;
        press_character_key(key, mods);
    } else {
        release_character_key(key);
    }
    return false;
}

bool translator_process_record(uint16_t keycode, keyrecord_t *record) {
    const bool pressed = record->event.pressed;
    if (pressed) auto_repeat_stop(); // any other key interrupts the repetition
    if (!thumb_shift_process(keycode, record)) return false;

    if (IS_SETTING_KEY(keycode)) {
        if (pressed) setting_key_apply(keycode);
        return false;
    }
    if (IS_CTRL_LETTER(keycode)) {
        if (pressed) press_ctrl_letter(keycode);
        return false;
    }
    if (IS_EDITING_KEY(keycode)) {
        process_editing_key(keycode, pressed);
        return false;
    }
    if (IS_FIXED_CHARACTER(keycode)) {
        process_fixed_character(keycode, pressed);
        return false;
    }
    const user_settings_t *settings = user_settings();
    if (settings->host.layout == HOST_BEPO && settings->layout == LAYOUT_BEPO) return process_native_bepo(keycode, pressed);
    return process_layout_key(keycode, record);
}

keyboard_status_t translator_status(void) {
    const user_settings_t *settings = user_settings();
    const uint8_t          mods     = get_mods() | waiting_mods();
    keyboard_status_t      status;
    memset(&status, 0, sizeof(status)); // unused bits too: snapshots are compared as raw memory
    status.host_system    = settings->host.system;
    status.host_layout    = settings->host.layout;
    status.unicode_input  = settings->unicode_input;
    status.scene          = settings->scene;
    status.layout         = settings->layout;
    status.help_colors    = settings->help_colors;
    status.pinned_sheet   = settings->pinned_sheet;
    status.caps_lock      = settings->host.layout == HOST_BEPO ? host_keyboard_led_state().caps_lock : state.caps_lock;
    status.altgr          = state.altgr_held || (mods & MOD_BIT(KC_RALT));
    status.mods           = mods;
    status.pending_accent = state.star_pending ? DEAD_STAR : state.pending_dead_key;
    return status;
}
