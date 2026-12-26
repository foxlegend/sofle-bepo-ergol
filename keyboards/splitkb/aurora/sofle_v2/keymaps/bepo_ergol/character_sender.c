// SPDX-License-Identifier: GPL-2.0-or-later
#include "character_sender.h"

#include QMK_KEYBOARD_H
#include "host_layouts.h"
#include "replacements.h"
#include "user_settings.h"

/** Changes the modifiers seen by the computer, and gives it time to notice. */
static void set_host_mods(uint8_t mods) {
    if (get_mods() == mods) return;
    set_mods(mods);
    send_keyboard_report();
    wait_ms(SENDER_STEP_DELAY);
}

/** Presses and releases a key, under the current modifiers. */
static void tap_key(uint8_t keycode) {
    if (is_key_pressed(keycode)) { // still down from fast typing: release it to strike it again
        unregister_code(keycode);
        wait_ms(SENDER_STEP_DELAY);
    }
    register_code(keycode);
    wait_ms(SENDER_STEP_DELAY);
    unregister_code(keycode);
    wait_ms(SENDER_STEP_DELAY);
}

/** Computes the modifiers a key press needs, reusing the Shift the user holds if there is one. */
static uint8_t mods_for_key(host_key_t key, uint8_t shortcut_mods, uint8_t held_mods) {
    const uint8_t held_shift = held_mods & MOD_MASK_SHIFT;
    uint8_t       mods       = shortcut_mods;
    if (key & HOST_KEY_SHIFT) mods |= held_shift ? held_shift : MOD_BIT(KC_LSFT);
    if (key & HOST_KEY_ALTGR) mods |= MOD_BIT(KC_RALT);
    return mods;
}

/** Taps a key with exactly the modifiers it needs. */
static void tap_host_key(host_key_t key) {
    set_host_mods(mods_for_key(key, 0, 0));
    tap_key(HOST_KEYCODE(key));
}

/** Types an accented letter with a dead key of the computer. Returns false if it has none. */
static bool type_with_host_dead_key(character_t c) {
    host_sequence_t sequence;
    if (!host_find_accent_sequence(user_settings()->host, c, &sequence)) return false;
    tap_host_key(sequence.dead_key);
    tap_host_key(sequence.letter);
    return true;
}

/**
 * Starts a code on the number pad: Num Lock on, Alt held.
 *
 * @return true if Num Lock had to be switched on, to be passed to end_alt_code()
 */
static bool begin_alt_code(void) {
    const bool num_lock_was_off = !host_keyboard_led_state().num_lock;
    set_host_mods(0);
    if (num_lock_was_off) tap_key(KC_NUM_LOCK);
    set_host_mods(MOD_BIT(KC_LALT));
    return num_lock_was_off;
}

/** Ends a code on the number pad: releasing Alt makes Windows type the character. */
static void end_alt_code(bool num_lock_was_off) {
    set_host_mods(0);
    if (num_lock_was_off) tap_key(KC_NUM_LOCK);
}

/** Returns the number pad key of a digit from 0 to 9. */
static uint8_t keypad_digit(uint8_t digit) {
    return digit ? KC_KP_1 + digit - 1 : KC_KP_0;
}

/** Types Alt+0nnn, which Windows understands without any setting. Returns false if there is no code. */
static bool type_windows_1252_code(character_t c) {
    const uint8_t code = windows_1252_code(c);
    if (!code) return false;

    const bool num_lock_was_off = begin_alt_code();
    tap_key(keypad_digit(0));
    tap_key(keypad_digit(code / 100));
    tap_key(keypad_digit(code / 10 % 10));
    tap_key(keypad_digit(code % 10));
    end_alt_code(num_lock_was_off);
    return true;
}

/** Returns one of the four hexadecimal digits of a character, the leftmost being rank 0. */
static uint8_t hex_digit(character_t c, uint8_t rank) {
    return c >> (12 - 4 * rank) & 0xF;
}

/** Types the sequence WinCompose expects: Compose, u, four hexadecimal digits, Enter. */
static void type_with_wincompose(character_t c) {
    const host_layout_t host = user_settings()->host;
    set_host_mods(0);
    tap_key(WINCOMPOSE_KEY);
    tap_host_key(host_find_key(host, u'u'));
    for (uint8_t rank = 0; rank < 4; rank++) {
        const uint8_t digit = hex_digit(c, rank);
        tap_host_key(host_find_key(host, digit < 10 ? u'0' + digit : u'a' + digit - 10));
    }
    set_host_mods(0);
    tap_key(KC_ENTER);
}

/**
 * Types Alt, keypad +, then the hexadecimal code: Windows' own Unicode input. It has to be
 * enabled once in the registry, see README.md.
 */
static void type_with_windows_hex_input(character_t c) {
    const bool num_lock_was_off = begin_alt_code();
    tap_key(KC_KP_PLUS);
    for (uint8_t rank = 0; rank < 4; rank++) {
        const uint8_t digit = hex_digit(c, rank);
        // The letters a to f are typed on the main keys, wherever the computer puts them.
        tap_key(digit < 10 ? keypad_digit(digit) : HOST_KEYCODE(host_find_key(user_settings()->host, u'a' + digit - 10)));
    }
    end_alt_code(num_lock_was_off);
}

/** Types a character through the Unicode input chosen in the settings. Returns false if it is off. */
static bool type_with_unicode_input(character_t c) {
    switch (user_settings()->unicode_input) {
        case UNICODE_INPUT_WINCOMPOSE:
            type_with_wincompose(c);
            return true;
        case UNICODE_INPUT_WINDOWS:
            type_with_windows_hex_input(c);
            return true;
        default:
            return false;
    }
}

/** Sends a character that has its own key on the computer. Returns the keycode left down, or 0. */
static uint8_t press_host_key(host_key_t key, uint8_t shortcut_mods, uint8_t held_mods) {
    const bool    needs_space = (key & HOST_KEY_DEAD) && !shortcut_mods;
    const uint8_t mods        = mods_for_key(key, shortcut_mods, held_mods);

    if (!needs_space && mods == held_mods) {
        register_code(HOST_KEYCODE(key));
        return HOST_KEYCODE(key);
    }
    set_host_mods(mods);
    tap_key(HOST_KEYCODE(key));
    if (needs_space) tap_host_key(KC_SPC);
    set_host_mods(held_mods);
    return 0;
}

/** Types the plain characters that stand for another one, if there are any. Same return value as sender_press(). */
static uint8_t press_replacement(character_t c, uint8_t held_mods) {
    const character_t *text = replacement_for(c);
    if (!text) return 0;

    const bool is_single = !text[1];
    if (is_single) return sender_press(text[0], 0, held_mods);
    for (; *text; text++) sender_type(*text, 0, held_mods); // nothing stays down: "<=" must repeat as a whole
    return 0;
}

uint8_t sender_press(character_t c, uint8_t shortcut_mods, uint8_t held_mods) {
    if (!c) return 0;

    const host_key_t key = host_find_key(user_settings()->host, c);
    if (key) return press_host_key(key, shortcut_mods, held_mods);
    if (shortcut_mods) return 0; // a shortcut on a character the computer does not know: ignore it

    const bool was_typed = type_with_host_dead_key(c) || type_windows_1252_code(c) || type_with_unicode_input(c);
    set_host_mods(held_mods);
    return was_typed ? 0 : press_replacement(c, held_mods);
}

void sender_type(character_t c, uint8_t shortcut_mods, uint8_t held_mods) {
    unregister_code(sender_press(c, shortcut_mods, held_mods));
}

void sender_type_digit_shortcut(character_t digit, uint8_t shortcut_mods, uint8_t held_mods) {
    set_host_mods(shortcut_mods);
    tap_key(digit == u'0' ? KC_0 : KC_1 + digit - u'1');
    set_host_mods(held_mods);
}
