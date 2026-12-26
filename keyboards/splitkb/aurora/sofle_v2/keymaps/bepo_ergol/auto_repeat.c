// SPDX-License-Identifier: GPL-2.0-or-later
#include "auto_repeat.h"

#include QMK_KEYBOARD_H
#include "character_sender.h"

/** The repetition in progress. */
static struct {
    character_t character; // NO_CHARACTER when nothing repeats
    uint16_t    key_id;    // the key that started it
    uint32_t    next_time; // when to send the character again
} repeat;

void auto_repeat_start(character_t c, uint16_t key_id) {
    repeat.character = c;
    repeat.key_id    = key_id;
    repeat.next_time = timer_read32() + AUTO_REPEAT_DELAY;
}

void auto_repeat_stop(void) {
    repeat.character = NO_CHARACTER;
}

void auto_repeat_release(uint16_t key_id) {
    if (repeat.key_id == key_id) auto_repeat_stop();
}

void auto_repeat_task(void) {
    if (!repeat.character || !timer_expired32(timer_read32(), repeat.next_time)) return;
    sender_type(repeat.character, 0, get_mods());
    repeat.next_time = timer_read32() + AUTO_REPEAT_PERIOD;
}
