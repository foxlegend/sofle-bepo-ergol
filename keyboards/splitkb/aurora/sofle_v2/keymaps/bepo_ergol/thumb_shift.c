// SPDX-License-Identifier: GPL-2.0-or-later
#include "thumb_shift.h"

#ifndef NO_ACTION_ONESHOT

/** Tells whether this event types a space, on its own or as the tap side of a dual-role key. */
static bool types_space(uint16_t keycode, const keyrecord_t *record) {
    if (keycode == KC_SPC) return true;
    const bool is_dual_role = IS_QK_LAYER_TAP(keycode) || IS_QK_MOD_TAP(keycode);
    return is_dual_role && record->tap.count && (keycode & 0xFF) == KC_SPC;
}

/** Handles the Shift key itself. Same return value as thumb_shift_process(). */
static bool process_shift_key(keyrecord_t *record, bool shift_is_pending) {
    const bool was_tapped = record->event.pressed && record->tap.count;
    if (!was_tapped) return true; // released, or held: QMK treats it as a plain Shift
    if (shift_is_pending) {
        clear_oneshot_mods();
        return false;
    }
    // QMK only arms the first tap of a quick series. Make every tap look like the first one, so
    // that a third tap arms Shift again.
    record->tap.count = 1;
    return true;
}

bool thumb_shift_process(uint16_t keycode, keyrecord_t *record) {
    const bool shift_is_pending = get_oneshot_mods() & MOD_MASK_SHIFT;
    if (keycode == OSM(MOD_LSFT)) return process_shift_key(record, shift_is_pending);
    if (shift_is_pending && record->event.pressed && types_space(keycode, record)) del_oneshot_mods(MOD_MASK_SHIFT);
    return true;
}

#else // one-shot modifiers are compiled out: nothing to refine

bool thumb_shift_process(uint16_t keycode, keyrecord_t *record) {
    return true;
}

#endif
