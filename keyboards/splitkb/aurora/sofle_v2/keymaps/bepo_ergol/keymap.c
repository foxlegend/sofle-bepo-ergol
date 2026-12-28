// SPDX-License-Identifier: GPL-2.0-or-later
// The keymap: what sits on each key of the Aurora Sofle v2, and the hooks QMK calls.
//
// Keycodes only name places. The characters come from the tables of layouts.c, through
// translator.c. See README.md for a guided tour.
#include QMK_KEYBOARD_H
#include "custom_keycodes.h"
#include "keymap_bepo.h"
#include "layers.h"
#include "lights.h"
#include "screen.h"
#include "status_sync.h"
#include "translator.h"

// Dual-role keys: tap for the key, hold for the layer or the modifier.
#define THUMB_BACKSPACE LT(LAYER_NAVIGATION, KC_BSPC)
#define THUMB_ENTER LT(LAYER_NUMBERS, KC_ENT)
#define THUMB_SHIFT OSM(MOD_LSFT) // tap: next letter only (see thumb_shift.c)
#define CTRL_ESCAPE LCTL_T(KC_ESC)

// The home row, under the resting fingers. With HOME_ROW_MODS (config.h), holding one of these
// keys gives a modifier.
#ifdef HOME_ROW_MODS
#    define LEFT_PINKY LGUI_T(KC_A)
#    define LEFT_RING LALT_T(KC_S)
#    define LEFT_MIDDLE LCTL_T(KC_D)
#    define LEFT_INDEX LSFT_T(KC_F)
#    define RIGHT_INDEX RSFT_T(KC_J)
#    define RIGHT_MIDDLE RCTL_T(KC_K)
#    define RIGHT_RING LALT_T(KC_L)
#    define RIGHT_PINKY RGUI_T(KC_SCLN)
#else
#    define LEFT_PINKY KC_A
#    define LEFT_RING KC_S
#    define LEFT_MIDDLE KC_D
#    define LEFT_INDEX KC_F
#    define RIGHT_INDEX KC_J
#    define RIGHT_MIDDLE KC_K
#    define RIGHT_RING KC_L
#    define RIGHT_PINKY KC_SCLN
#endif

// clang-format off
/** The layers, as seen from above. The two lonely keys of the fourth row are the encoders. */
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    // Same places as on a TypeMatrix 2030. Its extra column on the right (%, W, Shift) does not
    // exist here: W sits beside B, Shift is under the thumb, and % is on AltGr + = (layouts.c).
    [LAYER_BEPO] = LAYOUT(
        BP_DLR,      BP_DQUO,    BP_LDAQ,   BP_RDAQ,     BP_LPRN,    BP_RPRN,                              BP_AT,   BP_PLUS,     BP_MINS,      BP_SLSH,    BP_ASTR,     BP_EQL,
        BP_W,        BP_B,       BP_EACU,   BP_P,        BP_O,       BP_EGRV,                              BP_DCIR, BP_V,        BP_D,         BP_L,       BP_J,        BP_Z,
        KC_LSFT,     LEFT_PINKY, LEFT_RING, LEFT_MIDDLE, LEFT_INDEX, BP_COMM,                              BP_C,    RIGHT_INDEX, RIGHT_MIDDLE, RIGHT_RING, RIGHT_PINKY, BP_M,
        CTRL_ESCAPE, BP_AGRV,    BP_Y,      BP_X,        BP_DOT,     BP_K,        KC_MUTE,         KC_ENT, BP_QUOT, BP_Q,        BP_G,         BP_H,       BP_F,        BP_CCED,
                                 KC_LGUI,   KC_LALT,     KC_TAB,     THUMB_SHIFT, THUMB_BACKSPACE, KC_SPC, KC_RALT, THUMB_ENTER, KC_LALT,      KC_RCTL
    ),
    // Keycodes name places here: the translator puts the characters of Ergo-L on them. The number
    // row, the letters and the accents are those of the official layout.
    [LAYER_ERGOL] = LAYOUT(
        KC_GRV,      KC_1,       KC_2,      KC_3,        KC_4,       KC_5,                                 KC_6,    KC_7,        KC_8,         KC_9,       KC_0,        KC_MINS,
        KC_TAB,      KC_Q,       KC_W,      KC_E,        KC_R,       KC_T,                                 KC_Y,    KC_U,        KC_I,         KC_O,       KC_P,        KC_EQL,
        KC_LSFT,     LEFT_PINKY, LEFT_RING, LEFT_MIDDLE, LEFT_INDEX, KC_G,                                 KC_H,    RIGHT_INDEX, RIGHT_MIDDLE, RIGHT_RING, RIGHT_PINKY, KC_QUOT,
        CTRL_ESCAPE, KC_Z,       KC_X,      KC_C,        KC_V,       KC_B,        KC_MUTE,         KC_ENT, KC_N,    KC_M,        KC_COMM,      KC_DOT,     KC_SLSH,     KC_BSLS,
                                 KC_LGUI,   KC_LALT,     KC_LCTL,    THUMB_SHIFT, THUMB_BACKSPACE, KC_SPC, KC_RALT, THUMB_ENTER, KC_LALT,      KC_RCTL
    ),
    // Hold Backspace. Arrows under the right hand; the left one keeps modifiers and clipboard.
    [LAYER_NAVIGATION] = LAYOUT(
        KC_ESC,  KC_F1,   KC_F2,            KC_F3,   KC_F4,   KC_F5,                     KC_F6,              KC_F7,      KC_F8,   KC_F9,      KC_F10,     KC_F11,
        KC_TAB,  XXXXXXX, FIX_E_CIRCUMFLEX, XXXXXXX, XXXXXXX, KC_CAPS,                   KC_PGUP,            LINE_START, KC_UP,   LINE_END,   KC_DEL,     KC_F12,
        _______, KC_LGUI, KC_LALT,          KC_LCTL, KC_LSFT, XXXXXXX,                   KC_PGDN,            KC_LEFT,    KC_DOWN, KC_RGHT,    ERASE_WORD, KC_INS,
        _______, UNDO,    CUT,              COPY,    PASTE,   XXXXXXX, _______, _______, SCREENSHOT,         WORD_LEFT,  KC_APP,  WORD_RIGHT, KC_BSPC,    XXXXXXX,
                          _______,          _______, _______, _______, _______, _______, MO(LAYER_SETTINGS), KC_ENT,     _______, _______
    ),
    // Hold Enter. Number pad under the left hand; typography on the bottom right.
    [LAYER_NUMBERS] = LAYOUT(
        _______,    _______,    _______,    _______,    _______,    _______,                         _______,   _______,          _______,    _______,       _______, _______,
        KC_TAB,     FIXED('+'), FIXED('7'), FIXED('8'), FIXED('9'), FIXED('/'),                      _______,   _______,          _______,    _______,       _______, _______,
        FIXED('%'), FIXED('-'), FIXED('4'), FIXED('5'), FIXED('6'), FIXED(','),                      _______,   _______,          _______,    _______,       _______, _______,
        FIX_EURO,   FIXED('*'), FIXED('1'), FIXED('2'), FIXED('3'), FIXED('.'), _______,    _______, FIX_PRIME, FIX_DOUBLE_PRIME, FIX_DEGREE, FIX_PER_MILLE, _______, _______,
                                _______,    _______,    KC_BSPC,    FIXED('='), FIXED('0'), _______, _______,   _______,          _______,    _______
    ),
    // Hold Backspace, then AltGr. The top left key prepares this half for a new firmware.
    [LAYER_SETTINGS] = LAYOUT(
        QK_BOOT,        SET_LAYOUT_BEPO, SET_LAYOUT_ERGOL, SET_SYSTEM_WINDOWS, SET_SYSTEM_LINUX, SET_SYSTEM_MACOS,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        SET_HOST_ERGOL, SET_HOST_US,     SET_HOST_FR,      SET_HOST_BEPO,      SET_UNICODE,      SET_HELP_COLORS,                    XXXXXXX, KC_VOLD, KC_MUTE, KC_VOLU, XXXXXXX, XXXXXXX,
        XXXXXXX,        RM_TOGG,         RM_HUEU,          RM_SATU,            RM_VALU,          SET_PINNED_SHEET,                   XXXXXXX, KC_MPRV, KC_MPLY, KC_MNXT, XXXXXXX, XXXXXXX,
        XXXXXXX,        RM_NEXT,         RM_HUED,          RM_SATD,            RM_VALD,          SET_SCENE,        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                         _______,          _______,            _______,          _______,          _______, _______, _______, _______, _______, _______
    ),
};

#ifdef CHORDAL_HOLD
/**
 * Which hand types each key. A held letter only becomes a modifier together with a key of the
 * other hand. '*' has no restriction: thumbs and Ctrl/Escape.
 */
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    '*', 'L', 'L', 'L', 'L', 'L', '*', '*', 'R', 'R', 'R', 'R', 'R', 'R',
              '*', '*', '*', '*', '*', '*', '*', '*', '*', '*'
);
#endif
// clang-format on

// ---------------------------------------------------------------------------------------------
// Timing of the dual-role keys
// ---------------------------------------------------------------------------------------------

/** QMK hook: time during which tap-then-hold repeats a key. Not on Enter, often followed by digits. */
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    return keycode == THUMB_ENTER ? 0 : QUICK_TAP_TERM;
}

/** QMK hook: Ctrl/Escape becomes Ctrl as soon as another key goes down, without waiting. */
bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    return keycode == CTRL_ESCAPE;
}

#ifdef FLOW_TAP_TERM
/** QMK hook: keys that stay letters while typing fast. */
bool is_flow_tap_key(uint16_t keycode) {
    const bool is_shortcut = get_mods() & (MOD_MASK_CG | MOD_BIT(KC_LALT));
    if (is_shortcut) return false;
    const uint8_t key = get_tap_keycode(keycode);
    return (key >= KC_A && key <= KC_0) || (key >= KC_SPC && key <= KC_SLSH);
}
#endif

// ---------------------------------------------------------------------------------------------
// QMK hooks: each one only hands over to a module
// ---------------------------------------------------------------------------------------------

#if defined(POWER_LED_OFF) && defined(CONVERT_TO_LIATRIS)
#    define LIATRIS_POWER_LED 24 // GPIO of the RP2040, lit when low

/** Called first of all, before the lights and screens start. */
void keyboard_pre_init_user(void) {
    gpio_set_pin_output(LIATRIS_POWER_LED);
    gpio_write_pin_high(LIATRIS_POWER_LED);
}
#endif

/** Called once at start-up. */
void keyboard_post_init_user(void) {
    translator_init();
    status_sync_init();
#ifdef RGB_MATRIX_ENABLE
    lights_init();
#endif
}

/** Called for every key event. Add your own macros after the translator. */
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    return translator_process_record(keycode, record);
}

/** Called continuously. */
void housekeeping_task_user(void) {
    translator_task();
    status_sync_task();
}

#ifdef RGB_MATRIX_ENABLE
/** Called while the LEDs are being drawn. */
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    lights_draw(led_min, led_max);
    return false;
}
#endif

#ifdef OLED_ENABLE
/** Called for each picture of the screens. Returning false replaces splitkb's display. */
bool oled_task_user(void) {
    screen_draw();
    return false;
}
#endif
