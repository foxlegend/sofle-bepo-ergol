// SPDX-License-Identifier: GPL-2.0-or-later
#include "user_settings.h"

#include QMK_KEYBOARD_H

// QMK gives a keymap 32 bits of persistent memory. The upper bits hold a signature, so that a
// value written by another firmware is ignored. New bits were added at the end, 0 being the former
// behavior, so that settings saved by an older version still load. Hence the layout of the
// computer and the Unicode input in two parts.
//
// All the bits are taken: another setting needs a shorter signature, or EECONFIG_USER_DATA_SIZE.
#define SIGNATURE 0xBE900000UL
#define SIGNATURE_MASK 0xFFFFF000UL

#define HOST_LOW_SHIFT 0 // 2 bits
#define UNICODE_LOW_SHIFT 2
#define NO_HELP_COLORS_SHIFT 3
#define PINNED_SHEET_SHIFT 4
#define SCENE_SHIFT 5 // 2 bits
#define LAYOUT_SHIFT 7
#define UNICODE_HIGH_SHIFT 8
#define SYSTEM_SHIFT 9 // 2 bits
#define HOST_HIGH_SHIFT 11

_Static_assert(HOST_LAYOUT_COUNT <= 8, "the layout of the computer has 3 bits");
_Static_assert(UNICODE_INPUT_COUNT <= 4, "the Unicode input has 2 bits");
_Static_assert(SCENE_COUNT <= 4, "the scene has 2 bits");
_Static_assert(SYSTEM_COUNT <= 4, "the system has 2 bits");

static user_settings_t current = {
    .host          = {SYSTEM_WINDOWS, HOST_US},
    .layout        = LAYOUT_BEPO,
    .unicode_input = UNICODE_INPUT_OFF,
    .scene         = SCENE_AURORA,
    .help_colors   = true,
    .pinned_sheet  = false,
};

/** Packs the settings into the 32 bits of persistent memory. */
static uint32_t encode(const user_settings_t *settings) {
    uint32_t raw = SIGNATURE;
    raw |= (settings->host.layout & 3) << HOST_LOW_SHIFT;
    raw |= (settings->host.layout >> 2) << HOST_HIGH_SHIFT;
    raw |= (settings->unicode_input & 1) << UNICODE_LOW_SHIFT;
    raw |= (settings->unicode_input >> 1) << UNICODE_HIGH_SHIFT;
    raw |= !settings->help_colors << NO_HELP_COLORS_SHIFT;
    raw |= settings->pinned_sheet << PINNED_SHEET_SHIFT;
    raw |= settings->scene << SCENE_SHIFT;
    raw |= settings->layout << LAYOUT_SHIFT;
    raw |= settings->host.system << SYSTEM_SHIFT;
    return raw;
}

/** Unpacks persistent memory. Leaves the settings untouched when the value is not ours. */
static void decode(uint32_t raw, user_settings_t *settings) {
    const uint8_t layout = (raw >> HOST_LOW_SHIFT & 3) | (raw >> HOST_HIGH_SHIFT & 1) << 2;
    const uint8_t system = raw >> SYSTEM_SHIFT & 3;
    const host_t  host   = {system, layout};
    if ((raw & SIGNATURE_MASK) != SIGNATURE || system >= SYSTEM_COUNT || !host_exists(host)) return;

    const uint8_t unicode_input = (raw >> UNICODE_LOW_SHIFT & 1) | (raw >> UNICODE_HIGH_SHIFT & 1) << 1;

    settings->host          = host;
    settings->unicode_input = unicode_input_is_possible(settings->host, unicode_input) ? unicode_input : UNICODE_INPUT_OFF;
    settings->help_colors   = !(raw >> NO_HELP_COLORS_SHIFT & 1);
    settings->pinned_sheet  = raw >> PINNED_SHEET_SHIFT & 1;
    settings->scene         = raw >> SCENE_SHIFT & 3;
    settings->layout        = raw >> LAYOUT_SHIFT & 1;
}

const user_settings_t *user_settings(void) {
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        decode(eeconfig_read_user(), &current);
    }
    return &current;
}

void user_settings_save(user_settings_t settings) {
    current = settings;
    eeconfig_update_user(encode(&current));
}
