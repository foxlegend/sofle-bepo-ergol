// SPDX-License-Identifier: GPL-2.0-or-later
// Build-time settings. The colors and scenes are chosen on the keyboard, on the Settings layer.
//
// Based on splitkb's configuration, copyright 2023 splitkb.com <support@splitkb.com>
#pragma once

// --- Typing ------------------------------------------------------------------------------------
#define TAPPING_TERM 200   // ms after which a dual-role key counts as held
#define PERMISSIVE_HOLD    // a key typed while a layer key is down uses the layer, however fast
#define QUICK_TAP_TERM 120 // ms: tap then hold at once to repeat the key (Backspace)
#define QUICK_TAP_TERM_PER_KEY
#define HOLD_ON_OTHER_KEY_PRESS_PER_KEY
#define ONESHOT_TIMEOUT 2000 // ms after which a tapped Shift or AltGr is forgotten

// Optional: hold A U I E for Win, Alt, Ctrl, Shift, and T S R N for the mirror image.
// Remove the // on the next line to enable it.
// #define HOME_ROW_MODS

#ifdef HOME_ROW_MODS
#    define CHORDAL_HOLD      // a letter only becomes a modifier with a key of the other hand
#    define FLOW_TAP_TERM 150 // ms: while typing fast, letters stay letters
#endif

// --- Lights and screens ------------------------------------------------------------------------
#define IDLE_TIMEOUT 300000 // ms without a key: five minutes, then the lights and screens go off
#define RGB_MATRIX_TIMEOUT IDLE_TIMEOUT
#define OLED_TIMEOUT 0   // QMK's own timer never ends, as the scenes always move: see screen.c
#define RGB_MATRIX_SLEEP // lights off while the computer sleeps
#define RGB_MATRIX_KEYPRESSES
#define ENABLE_RGB_MATRIX_SOLID_REACTIVE_SIMPLE
#define ENABLE_RGB_MATRIX_SOLID_SPLASH
#define ENABLE_RGB_MATRIX_RAINBOW_BEACON
#define ENABLE_RGB_MATRIX_CYCLE_LEFT_RIGHT
#define OLED_UPDATE_INTERVAL 40 // ms: 25 pictures per second

// The orange light of the Liatris controller, which only tells that it has power.
// Put // in front of the next line to keep it on.
#define POWER_LED_OFF

// --- Link between the halves -------------------------------------------------------------------
#ifndef SPLIT_LAYER_STATE_ENABLE
#    define SPLIT_LAYER_STATE_ENABLE // the other half knows the active layer
#endif
#ifndef SPLIT_ACTIVITY_ENABLE
#    define SPLIT_ACTIVITY_ENABLE // both halves go to rest, and wake up, together
#endif
#define SPLIT_TRANSACTION_IDS_USER SYNC_KEYBOARD_STATUS
