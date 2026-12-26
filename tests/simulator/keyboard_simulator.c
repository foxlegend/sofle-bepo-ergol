// SPDX-License-Identifier: GPL-2.0-or-later
// Runs the real firmware on a PC and prints what the keyboard would send over USB.
//
// Commands, one per line on the standard input:
//   K row column 1|0   press or release a key, then let 20 ms go by
//   T ms               let time go by
//   S system           choose the computer's system (see host_system_t)
//   H host             choose the computer's layout (see host_layout_t)
//   D layout           choose the typing layout (see typing_layout_t)
//   W mode             choose the Unicode input (see unicode_input_t)
//   P                  print the saved settings, as a line "P number"
//   B number           start the keyboard with these saved settings. Must come first
//   N 1|0              set the computer's Num Lock
//   C 1|0              set the computer's Caps Lock
//   # text             copied to the output, to separate the tests
//
// Output, one line per USB report:
//   R modifiers key...
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "quantum.h"
#include "translator.h"
#include "user_settings.h"

/** QMK's simulated clock. */
void advance_time(uint32_t ms);

/** Time the computer takes to update its lights, as a real one does. */
#define LIGHT_DELAY 40 // ms

/** The computer's keyboard lights: what they will be, and what the keyboard still sees. */
static led_t    computer_leds, visible_leds;
static uint32_t last_change = 0;

/** Tells whether a report contains a key. */
static bool report_has(const uint8_t keys[KEYBOARD_REPORT_KEYS], uint8_t keycode) {
    for (uint8_t i = 0; i < KEYBOARD_REPORT_KEYS; i++) {
        if (keys[i] == keycode) return true;
    }
    return false;
}

/** Lets the keyboard see the lights once the delay is over. */
static void update_lights(void) {
    if (timer_elapsed32(last_change) >= LIGHT_DELAY) visible_leds = computer_leds;
}

/** Plays the computer's part: Num Lock and Caps Lock toggle their lights. */
static void follow_locks(const report_keyboard_t *report) {
    static uint8_t previous_keys[KEYBOARD_REPORT_KEYS];
    const bool     num_lock_pressed  = report_has(report->keys, KC_NUM_LOCK) && !report_has(previous_keys, KC_NUM_LOCK);
    const bool     caps_lock_pressed = report_has(report->keys, KC_CAPS_LOCK) && !report_has(previous_keys, KC_CAPS_LOCK);
    memcpy(previous_keys, report->keys, sizeof(previous_keys));
    if (!num_lock_pressed && !caps_lock_pressed) return;

    update_lights();
    computer_leds.num_lock ^= num_lock_pressed;
    computer_leds.caps_lock ^= caps_lock_pressed;
    last_change = timer_read32();
}

/** Receives a USB report and prints it. */
static void print_report(report_keyboard_t *report) {
    follow_locks(report);
    printf("R %d", report->mods);
    for (uint8_t i = 0; i < KEYBOARD_REPORT_KEYS; i++) {
        if (report->keys[i]) printf(" %d", report->keys[i]);
    }
    printf("\n");
}

/** Gives QMK the state of the computer's lights. */
static uint8_t read_leds(void) {
    update_lights();
    return visible_leds.raw;
}

static void ignore_nkro(report_nkro_t *report) {}
static void ignore_mouse(report_mouse_t *report) {}
static void ignore_extra(report_extra_t *report) {}

static host_driver_t usb_driver = {read_leds, print_report, ignore_nkro, ignore_mouse, ignore_extra};

/** QMK reads the real switches through this function. Here, keys come from the commands. */
matrix_row_t matrix_get_row(uint8_t row) {
    return 0;
}

// The lights and screens have their own simulator: these replace status_sync.c.
void status_sync_init(void) {}
void status_sync_task(void) {}

/** Presses or releases a key. */
static void send_key_event(int row, int column, int pressed) {
    action_exec(MAKE_KEYEVENT(row, column, pressed));
    advance_time(20);
    action_exec(MAKE_TICK_EVENT);
}

/** Lets time go by, 10 ms at a time. */
static void wait(int ms) {
    for (int elapsed = 0; elapsed < ms; elapsed += 10) {
        advance_time(10);
        action_exec(MAKE_TICK_EVENT);
        translator_task();
    }
}

/** Changes the Unicode input. */
static void set_unicode_input(unicode_input_t mode) {
    user_settings_t settings = *user_settings();
    settings.unicode_input   = mode;
    user_settings_save(settings);
}

/** Starts the keyboard as if it had been unplugged with these settings in memory. */
static void boot_with(uint32_t saved_settings) {
    eeconfig_update_user(saved_settings);
    keyboard_post_init_user();
}

/** Runs one command. */
static void run_command(const char *line) {
    int      row, column, value;
    unsigned saved_settings;
    if (sscanf(line, "K %d %d %d", &row, &column, &value) == 3) {
        send_key_event(row, column, value);
    } else if (sscanf(line, "T %d", &value) == 1) {
        wait(value);
    } else if (sscanf(line, "H %d", &value) == 1) {
        translator_set_host((host_t){user_settings()->host.system, value});
    } else if (sscanf(line, "S %d", &value) == 1) {
        translator_set_host((host_t){value, user_settings()->host.layout});
    } else if (sscanf(line, "D %d", &value) == 1) {
        translator_set_layout(value);
    } else if (sscanf(line, "W %d", &value) == 1) {
        set_unicode_input(value);
    } else if (sscanf(line, "N %d", &value) == 1) {
        computer_leds.num_lock = visible_leds.num_lock = value;
    } else if (sscanf(line, "C %d", &value) == 1) {
        computer_leds.caps_lock = visible_leds.caps_lock = value;
    } else if (sscanf(line, "B %u", &saved_settings) == 1) {
        boot_with(saved_settings);
    } else if (line[0] == 'P') {
        printf("P %u\n", (unsigned)eeconfig_read_user());
    } else if (line[0] == '#') {
        fputs(line, stdout);
    }
}

int main(void) {
    eeconfig_init();
    eeconfig_read_keymap(&keymap_config);
    host_set_driver(&usb_driver);
    layer_state_set(0);
    default_layer_set(1);

    char line[256];
    while (fgets(line, sizeof line, stdin))
        run_command(line);
    return 0;
}
