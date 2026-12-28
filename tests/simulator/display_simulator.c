// SPDX-License-Identifier: GPL-2.0-or-later
// Runs one half of the real firmware on a PC and prints what its LEDs and its screen show.
//
// Commands, one per line on the standard input:
//   K row column 1|0   press or release a key, then let 40 ms go by
//   T ms               let time go by, drawing 25 pictures per second
//   H host             choose the computer's layout
//   R layout           receive a status with this layout, as the half without the USB cable does
//   Z 1|0              put the computer to sleep, or wake it up
//   S name             print a snapshot
//
// Output, for each snapshot:
//   S name red,green,blue...   the 70 LEDs
//   O byte...                  the 512 bytes of the screen, all 0 when it is off
//
// Environment: RIGHT_HALF simulates the right half, NO_USB the half without the cable. With
// UNPLUGGED, the other half never answers. SAVED_EFFECT is the number of the RGB effect found in
// memory at start-up. The number of exchanges goes to the standard error.
//
// Compiled with -DBENCHMARK, it measures the time taken by a picture instead.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "keyboard_status.h"
#include "led_positions.h"
#include "quantum.h"
#include "sync_timer.h"
#include "transactions.h"
#include "translator.h"
#include "user_settings.h"

#define FRAME_TIME 40 // ms

/** QMK's simulated clock. */
void advance_time(uint32_t ms);

// ---------------------------------------------------------------------------------------------
// Fake hardware
// ---------------------------------------------------------------------------------------------

rgb_config_t rgb_matrix_config = {.enable = 1, .mode = RGB_MATRIX_DEFAULT_MODE};

static matrix_row_t     switches[MATRIX_ROWS];
static uint8_t          led_colors[RGB_MATRIX_LED_COUNT][3];
static uint8_t          screen[OLED_MATRIX_SIZE];
static uint32_t         last_key_time      = 0;
static bool             computer_is_asleep = false;
static bool             is_left, has_usb, other_half_answers;
static int              exchange_count = 0;
static slave_callback_t status_receiver; // what status_sync.c registered

matrix_row_t matrix_get_row(uint8_t row) {
    return switches[row];
}

bool matrix_is_on(uint8_t row, uint8_t column) {
    return switches[row] >> column & 1;
}

bool is_keyboard_left(void) {
    return is_left;
}

bool is_keyboard_master(void) {
    return has_usb;
}

uint32_t sync_timer_read32(void) {
    return timer_read32();
}

void transaction_register_rpc(int8_t id, slave_callback_t callback) {
    status_receiver = callback;
}

bool transaction_rpc_exec(int8_t id, uint8_t length, const void *data, uint8_t reply_length, void *reply) {
    exchange_count++;
    return other_half_answers;
}

void oled_set_cursor(uint8_t column, uint8_t line) {}

void oled_write_raw(const char *data, uint16_t size) {
    memcpy(screen, data, size);
}

bool oled_off(void) {
    memset(screen, 0, sizeof(screen));
    return true;
}

uint32_t last_input_activity_elapsed(void) {
    return timer_elapsed32(last_key_time);
}

bool rgb_matrix_get_suspend_state(void) {
    return computer_is_asleep;
}

uint8_t rgb_matrix_get_val(void) {
    return 128;
}

void rgb_matrix_set_color(int led, uint8_t red, uint8_t green, uint8_t blue) {
    led_colors[led][0] = red;
    led_colors[led][1] = green;
    led_colors[led][2] = blue;
}

void eeconfig_update_rgb_matrix_default(void) {}
void eeconfig_force_flush_rgb_matrix(void) {}
void rgb_matrix_task(void) {}
void rgb_matrix_set_suspend_state(bool state) {}

bool process_underglow(uint16_t keycode, keyrecord_t *record) {
    return true;
}

bool process_rgb_matrix(uint16_t keycode, keyrecord_t *record) {
    return true;
}

static uint8_t no_leds(void) {
    return 0;
}

static void ignore_keyboard(report_keyboard_t *report) {}
static void ignore_nkro(report_nkro_t *report) {}
static void ignore_mouse(report_mouse_t *report) {}
static void ignore_extra(report_extra_t *report) {}

static host_driver_t usb_driver = {no_leds, ignore_keyboard, ignore_nkro, ignore_mouse, ignore_extra};

// ---------------------------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------------------------

/** Draws a picture, unless the keymap is compiled without screens. */
static void draw_screen(void) {
#ifdef OLED_ENABLE
    oled_task_user();
#endif
}

/** Lets time go by, one picture at a time. */
static void wait(int ms) {
    for (int elapsed = 0; elapsed < ms; elapsed += FRAME_TIME) {
        advance_time(FRAME_TIME);
        action_exec(MAKE_TICK_EVENT);
        housekeeping_task_user();
        draw_screen();
    }
}

/** Presses or releases a key. */
static void send_key_event(int row, int column, int pressed) {
    const matrix_row_t bit = 1 << column;
    switches[row]          = pressed ? switches[row] | bit : switches[row] & ~bit;
    last_key_time          = timer_read32();
    action_exec(MAKE_KEYEVENT(row, column, pressed));
    wait(FRAME_TIME);
}

/** Pretends that the half plugged into the computer sent its status. */
static void receive_layout(typing_layout_t layout) {
    const keyboard_status_t status = {.layout = layout, .help_colors = true};
    default_layer_set((layer_state_t)1 << layout); // QMK shares it on its own
    status_receiver(sizeof(status), &status, 0, NULL);
}

#ifdef RGB_MATRIX_ENABLE
/** Draws the LEDs in batches, like QMK, which stops after the first one if it lacks the effect. */
static void draw_lights(void) {
    const bool effect_exists = rgb_matrix_config.mode < RGB_MATRIX_EFFECT_MAX;
    for (int first = 0; first < RGB_MATRIX_LED_COUNT; first += RGB_MATRIX_LED_PROCESS_LIMIT) {
        rgb_matrix_indicators_advanced_user(first, MIN(first + RGB_MATRIX_LED_PROCESS_LIMIT, RGB_MATRIX_LED_COUNT));
        if (!effect_exists) return;
    }
}
#endif

/** Prints the LEDs and the screen. */
static void print_snapshot(const char *name) {
    housekeeping_task_user();
#ifdef RGB_MATRIX_ENABLE
    draw_lights();
#endif

    printf("S %s", name);
    for (int i = 0; i < RGB_MATRIX_LED_COUNT; i++)
        printf(" %d,%d,%d", led_colors[i][0], led_colors[i][1], led_colors[i][2]);
    printf("\nO");
    for (int i = 0; i < OLED_MATRIX_SIZE; i++)
        printf(" %d", screen[i]);
    printf("\n");
}

/** Runs one command. */
static void run_command(const char *line) {
    char name[99];
    int  row, column, value;
    if (sscanf(line, "K %d %d %d", &row, &column, &value) == 3) {
        send_key_event(row, column, value);
    } else if (sscanf(line, "T %d", &value) == 1) {
        wait(value);
    } else if (sscanf(line, "H %d", &value) == 1) {
        translator_set_host((host_t){user_settings()->host.system, value});
    } else if (sscanf(line, "R %d", &value) == 1) {
        receive_layout(value);
    } else if (sscanf(line, "Z %d", &value) == 1) {
        computer_is_asleep = value;
    } else if (sscanf(line, "S %98s", name) == 1) {
        print_snapshot(name);
    }
}

/** Measures the time taken by a picture. */
static void run_benchmark(void) {
    const int    pictures = 20000;
    const double start    = clock();
    for (int i = 0; i < pictures; i++) {
        advance_time(FRAME_TIME);
        draw_screen();
    }
    printf("%.1f us per picture on this PC\n", (clock() - start) * 1e6 / CLOCKS_PER_SEC / pictures);
}

int main(void) {
    is_left            = !getenv("RIGHT_HALF");
    has_usb            = !getenv("NO_USB");
    other_half_answers = !getenv("UNPLUGGED");

    eeconfig_init();
    eeconfig_read_keymap(&keymap_config);
    host_set_driver(&usb_driver);
    layer_state_set(0);
    default_layer_set(1);
    if (getenv("SAVED_EFFECT")) rgb_matrix_config.mode = atoi(getenv("SAVED_EFFECT"));
    keyboard_post_init_user();

#ifdef BENCHMARK
    run_benchmark();
    return 0;
#endif
    (void)run_benchmark;
    char line[256];
    while (fgets(line, sizeof line, stdin))
        run_command(line);
    fprintf(stderr, "exchanges %d\n", exchange_count);
    return 0;
}
