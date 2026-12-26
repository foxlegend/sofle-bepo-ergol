// SPDX-License-Identifier: GPL-2.0-or-later
#include "host_locks.h"

#include QMK_KEYBOARD_H
#include "character_sender.h"

/** Longest time a computer takes to update its lights. */
#define LIGHT_DELAY 200 // ms

/** How long Caps Lock must be held: a Mac ignores a short press. */
#define CAPS_LOCK_HOLD 80 // ms

/** What we last did to a lock. */
typedef struct {
    bool     was_tapped; // false until the first tap
    bool     is_on;      // after that tap
    uint32_t tap_time;
} lock_memory_t;

static lock_memory_t memories[LOCK_COUNT];

/** Reads a light of the computer. */
static bool light_is_on(host_lock_t lock) {
    const led_t lights = host_keyboard_led_state();
    return lock == LOCK_CAPS ? lights.caps_lock : lights.num_lock;
}

bool host_lock_is_on(host_lock_t lock) {
    const lock_memory_t *memory     = &memories[lock];
    const bool           light_lags = memory->was_tapped && timer_elapsed32(memory->tap_time) < LIGHT_DELAY;
    return light_lags ? memory->is_on : light_is_on(lock);
}

void host_lock_tap(host_lock_t lock) {
    const uint8_t keycode = lock == LOCK_CAPS ? KC_CAPS_LOCK : KC_NUM_LOCK;
    const bool    will_be = !host_lock_is_on(lock);
    register_code(keycode);
    wait_ms(SENDER_STEP_DELAY);
    unregister_code(keycode);
    wait_ms(SENDER_STEP_DELAY);
    memories[lock] = (lock_memory_t){.was_tapped = true, .is_on = will_be, .tap_time = timer_read32()};
}

void host_locks_release_caps(void) {
    static bool has_tried = false; // the key may do something else there: do not insist
    if (!host_lock_is_on(LOCK_CAPS)) {
        has_tried = false;
        return;
    }
    if (has_tried) return;
    has_tried = true;

    const uint8_t mods = get_mods();
    clear_mods();
    register_code(KC_CAPS_LOCK);
    wait_ms(CAPS_LOCK_HOLD);
    unregister_code(KC_CAPS_LOCK);
    memories[LOCK_CAPS] = (lock_memory_t){.was_tapped = true, .is_on = false, .tap_time = timer_read32()};
    set_mods(mods);
    send_keyboard_report();
    wait_ms(SENDER_STEP_DELAY);
}
