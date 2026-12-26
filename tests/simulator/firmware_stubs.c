// SPDX-License-Identifier: GPL-2.0-or-later
// Empty versions of the hardware functions that the keymap never relies on.
#include "quantum.h"

void suspend_wakeup_init_kb(void) {}
void suspend_power_down_kb(void) {}
void led_suspend(void) {}
void led_wakeup(void) {}
void led_set(uint8_t leds) {}
void mcu_reset(void) {}
void bootloader_jump(void) {}
