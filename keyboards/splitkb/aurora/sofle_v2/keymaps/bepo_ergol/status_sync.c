// SPDX-License-Identifier: GPL-2.0-or-later
#include "status_sync.h"

#include QMK_KEYBOARD_H
#include "layout_wave.h"
#include "transactions.h"
#include "translator.h"

/** The status is sent again at this rate even if nothing changed, in case the other half restarted. */
#define REFRESH_PERIOD 500 // ms

/**
 * Shortest time between two failed attempts. Without it, a half used on its own would wait for
 * the missing one on every pass, and typing would lag.
 */
#define RETRY_PERIOD 100 // ms

static keyboard_status_t status;
static bool              has_status = false; // false until the other half sent something

/** Receives the status on the half that is not plugged into the computer. */
static void receive_status(uint8_t length, const void *data, uint8_t reply_length, void *reply) {
    if (length != sizeof(status)) return; // the halves run different firmwares
    memcpy(&status, data, sizeof(status));
    has_status = true;
}

/** Sends the status to the other half when it changed, or when a refresh is due. */
static void send_status(void) {
    static keyboard_status_t sent;
    static uint32_t          last_attempt        = 0;
    static bool              last_attempt_failed = false;

    const uint32_t elapsed     = timer_elapsed32(last_attempt);
    const bool     has_changed = memcmp(&status, &sent, sizeof(status)) != 0;
    const bool     may_retry   = !last_attempt_failed || elapsed > RETRY_PERIOD;
    if (!(has_changed && may_retry) && elapsed <= REFRESH_PERIOD) return;

    last_attempt_failed = !transaction_rpc_send(SYNC_KEYBOARD_STATUS, sizeof(status), &status);
    last_attempt        = timer_read32();
    if (!last_attempt_failed) sent = status;
}

void status_sync_init(void) {
    transaction_register_rpc(SYNC_KEYBOARD_STATUS, receive_status);
}

void status_sync_task(void) {
    if (is_keyboard_master()) {
        status     = translator_status();
        has_status = true;
    }
    if (has_status) layout_wave_follow(status.layout);
    if (is_keyboard_master()) send_status();
}

const keyboard_status_t *current_status(void) {
    return &status;
}
