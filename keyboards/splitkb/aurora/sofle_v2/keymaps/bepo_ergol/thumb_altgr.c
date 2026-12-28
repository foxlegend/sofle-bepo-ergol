// SPDX-License-Identifier: GPL-2.0-or-later
#include "thumb_altgr.h"

static struct {
    bool     is_held;
    bool     may_be_tap; // nothing else was pressed since it went down
    bool     is_waiting; // it was tapped: the next character takes it
    uint16_t pressed_at;
    uint32_t tapped_at;
} altgr;

/** Handles AltGr going down. A second tap only cancels the first one. */
static void press_altgr(uint16_t time) {
    altgr.is_held    = true;
    altgr.may_be_tap = !altgr.is_waiting;
    altgr.is_waiting = false;
    altgr.pressed_at = time;
}

/** Handles AltGr going up. */
static void release_altgr(uint16_t time) {
    const bool was_tapped = altgr.is_held && altgr.may_be_tap && TIMER_DIFF_16(time, altgr.pressed_at) < TAPPING_TERM;
    altgr.is_held         = false;
    altgr.is_waiting      = was_tapped;
    altgr.tapped_at       = timer_read32();
}

void thumb_altgr_process(uint16_t keycode, const keyrecord_t *record) {
    if (keycode != KC_RALT) {
        if (record->event.pressed) altgr.may_be_tap = false;
    } else if (record->event.pressed) {
        press_altgr(record->event.time);
    } else {
        release_altgr(record->event.time);
    }
}

bool thumb_altgr_is_active(void) {
    return altgr.is_held || altgr.is_waiting;
}

void thumb_altgr_clear_tap(void) {
    altgr.is_waiting = false;
}

void thumb_altgr_reset(void) {
    memset(&altgr, 0, sizeof(altgr));
}

void thumb_altgr_task(void) {
    if (altgr.is_waiting && timer_elapsed32(altgr.tapped_at) >= ONESHOT_TIMEOUT) altgr.is_waiting = false;
}
