// SPDX-License-Identifier: GPL-2.0-or-later
#include "setting_keys.h"

#include "custom_keycodes.h"
#include "translator.h"
#include "user_settings.h"

void setting_key_apply(uint16_t keycode) {
    user_settings_t settings = *user_settings();
    switch (keycode) {
        case SET_HOST_FR:
            translator_set_host((host_t){settings.host.system, host_next_azerty(settings.host)});
            return;
        case SET_HOST_US:
        case SET_HOST_BEPO:
        case SET_HOST_ERGOL:
            translator_set_host((host_t){settings.host.system, HOST_US + keycode - SET_HOST_US});
            return;
        case SET_SYSTEM_WINDOWS:
        case SET_SYSTEM_LINUX:
        case SET_SYSTEM_MACOS:
            translator_set_host((host_t){SYSTEM_WINDOWS + keycode - SET_SYSTEM_WINDOWS, settings.host.layout});
            return;
        case SET_LAYOUT_BEPO:
            translator_set_layout(LAYOUT_BEPO);
            return;
        case SET_LAYOUT_ERGOL:
            translator_set_layout(LAYOUT_ERGOL);
            return;
        case SET_UNICODE:
            settings.unicode_input = next_unicode_input(settings.host, settings.unicode_input);
            break;
        case SET_HELP_COLORS:
            settings.help_colors = !settings.help_colors;
            break;
        case SET_PINNED_SHEET:
            settings.pinned_sheet = !settings.pinned_sheet;
            break;
        case SET_SCENE:
            settings.scene = (settings.scene + 1) % SCENE_COUNT;
            break;
        default:
            return;
    }
    user_settings_save(settings);
}
