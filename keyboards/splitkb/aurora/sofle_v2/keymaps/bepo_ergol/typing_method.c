// SPDX-License-Identifier: GPL-2.0-or-later
#include "typing_method.h"

#include "replacements.h"

/** Finds the method that types a character by its code, or METHOD_NONE. */
static typing_method_t code_method(host_system_t system, unicode_input_t unicode_input, character_t c) {
    switch (system) {
        case SYSTEM_LINUX:
            return unicode_input == UNICODE_INPUT_HEX ? METHOD_LINUX_HEX : METHOD_NONE;
        case SYSTEM_MACOS:
            return unicode_input == UNICODE_INPUT_HEX ? METHOD_MACOS_HEX : METHOD_NONE;
        default:
            break;
    }
    if (windows_1252_code(c)) return METHOD_ALT_CODE; // needs no setting
    switch (unicode_input) {
        case UNICODE_INPUT_WINCOMPOSE:
            return METHOD_WINCOMPOSE;
        case UNICODE_INPUT_HEX:
            return METHOD_WINDOWS_HEX;
        default:
            return METHOD_NONE;
    }
}

typing_method_t choose_typing_method(host_t host, unicode_input_t unicode_input, character_t c, host_sequence_t *keys) {
    // On a Mac, the layout that takes codes uses Option for them: ABC's own signs are not there.
    const bool option_is_for_codes = host.system == SYSTEM_MACOS && unicode_input == UNICODE_INPUT_HEX;

    keys->letter = host_find_key(host, c);
    if (keys->letter && !(option_is_for_codes && (keys->letter & HOST_KEY_ALTGR))) return METHOD_KEY;
    if (!option_is_for_codes && host_find_accent_sequence(host, c, keys)) return METHOD_DEAD_KEY;

    const typing_method_t method = code_method(host.system, unicode_input, c);
    if (method != METHOD_NONE) return method;
    return replacement_for(c) ? METHOD_REPLACEMENT : METHOD_NONE;
}

bool unicode_input_is_possible(host_t host, unicode_input_t unicode_input) {
    switch (unicode_input) {
        case UNICODE_INPUT_OFF:
            return true;
        case UNICODE_INPUT_WINCOMPOSE:
            return host.system == SYSTEM_WINDOWS;
        case UNICODE_INPUT_HEX:
            return host.system != SYSTEM_MACOS || host.layout == HOST_US; // the Mac layout that takes codes is a US one
        default:
            return false;
    }
}

unicode_input_t next_unicode_input(host_t host, unicode_input_t unicode_input) {
    do {
        unicode_input = (unicode_input + 1) % UNICODE_INPUT_COUNT;
    } while (!unicode_input_is_possible(host, unicode_input));
    return unicode_input;
}
