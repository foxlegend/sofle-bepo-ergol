// SPDX-License-Identifier: GPL-2.0-or-later
// Aurora Sofle v2 : bépo et Ergo-L traduits par le clavier (voir LISEZMOI.md)
#include QMK_KEYBOARD_H
#include "bepo_host.h"
#include "visuel.h"

// Les deux dispositions d'abord ; visuel.h reprend les numéros des autres couches
enum couches { _BEPO = 0, _ERGOL = 1, _NAV = 2, _NUM = 3, _REGL = 4 };

// Pouces : un appui bref fait la touche, un appui maintenu ouvre la couche.
#define TH_NAV LT(_NAV, KC_BSPC) // Retour arrière / navigation
#define TH_NUM LT(_NUM, KC_ENT)  // Entrée / chiffres
#define TH_MAJ OSM(MOD_LSFT)     // Maj : tapée (vaut pour la lettre suivante) ou maintenue
#define CTL_ESC LCTL_T(KC_ESC)    // Ctrl à la place du TypeMatrix ; tapée seule : Échap

// Modificateurs sur la rangée de repos : option, voir MODS_REPOS dans config.h
#ifdef MODS_REPOS
#    define RP_A LGUI_T(BP_A)
#    define RP_U LALT_T(BP_U)
#    define RP_I LCTL_T(BP_I)
#    define RP_E LSFT_T(BP_E)
#    define RP_T RSFT_T(BP_T)
#    define RP_S RCTL_T(BP_S)
#    define RP_R LALT_T(BP_R)
#    define RP_N RGUI_T(BP_N)
#else
#    define RP_A BP_A
#    define RP_U BP_U
#    define RP_I BP_I
#    define RP_E BP_E
#    define RP_T BP_T
#    define RP_S BP_S
#    define RP_R BP_R
#    define RP_N BP_N
#endif

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
// Mêmes positions que sur le TypeMatrix 2030. Sa 7e colonne de droite (%, W,
// Maj) n'existe pas ici : W passe à côté de B, Maj au pouce, % sur AltGr+=
// (voir bepo_host.c). Tab laisse sa place à W et passe au pouce gauche.
[_BEPO] = LAYOUT(
    BP_DLR,  BP_DQUO, BP_LDAQ, BP_RDAQ, BP_LPRN, BP_RPRN,                   BP_AT,   BP_PLUS, BP_MINS, BP_SLSH, BP_ASTR, BP_EQL,
    BP_W,    BP_B,    BP_EACU, BP_P,    BP_O,    BP_EGRV,                   BP_DCIR, BP_V,    BP_D,    BP_L,    BP_J,    BP_Z,
    KC_LSFT, RP_A,    RP_U,    RP_I,    RP_E,    BP_COMM,                   BP_C,    RP_T,    RP_S,    RP_R,    RP_N,    BP_M,
    CTL_ESC, BP_AGRV, BP_Y,    BP_X,    BP_DOT,  BP_K,    KC_MUTE, KC_ENT,  BP_QUOT, BP_Q,    BP_G,    BP_H,    BP_F,    BP_CCED,
                      KC_LGUI, KC_LALT, KC_TAB,  TH_MAJ,  TH_NAV,  KC_SPC,  KC_RALT, TH_NUM,  KC_LALT, KC_RCTL
),
// Ergo-L : mêmes codes que ci-dessus, car un code désigne ici une place. Le
// moteur y met les caractères d'Ergo-L. Q C O P W tombent sur B É P O È.
[_ERGOL] = LAYOUT(
    KC_GRV,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                      KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
    KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                      KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_EQL,
    KC_LSFT, RP_A,    RP_U,    RP_I,    RP_E,    KC_G,                      KC_H,    RP_T,    RP_S,    RP_R,    RP_N,    KC_QUOT,
    CTL_ESC, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_MUTE, KC_ENT,  KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, KC_BSLS,
                      KC_LGUI, KC_LALT, KC_LCTL, TH_MAJ,  TH_NAV,  KC_SPC,  KC_RALT, TH_NUM,  KC_LALT, KC_RCTL
),
[_NAV] = LAYOUT(
    KC_ESC,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                     KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,
    KC_TAB,  XXXXXXX, CH_ECIR, XXXXXXX, XXXXXXX, KC_CAPS,                   KC_PGUP, KC_HOME, KC_UP,   KC_END,  KC_DEL,  KC_F12,
    _______, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, XXXXXXX,                   KC_PGDN, KC_LEFT, KC_DOWN, KC_RGHT, KC_BSPC, KC_INS,
    _______, CT_Z, CT_X, CT_C, CT_V, XXXXXXX, _______, _______, KC_PSCR, C(KC_LEFT), KC_APP, C(KC_RGHT), C(KC_BSPC), XXXXXXX,
                      _______, _______, _______, _______, _______, _______, MO(_REGL), KC_ENT, _______, _______
),
[_NUM] = LAYOUT(
    _______, _______, _______, _______, _______, _______,                   _______, _______, _______, _______, _______, _______,
    KC_TAB,  CH_PLUS, CH_7,    CH_8,    CH_9,    CH_SLSH,                   _______, _______, _______, _______, _______, _______,
    CH_PERC, CH_MINS, CH_4,    CH_5,    CH_6,    CH_COMM,                   _______, _______, _______, _______, _______, _______,
    CH_EURO, CH_ASTR, CH_1,    CH_2,    CH_3,    CH_DOT,  _______, _______, CH_PRIM, CH_DPRM, CH_DEG,  CH_PERM, _______, _______,
                      _______, _______, KC_BSPC, CH_EQL,  CH_0,    _______, _______, _______, _______, _______
),
[_REGL] = LAYOUT(
    QK_BOOT, BH_BEPO, BH_ERGOL, XXXXXXX, XXXXXXX, XXXXXXX,                   XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
    XXXXXXX, BH_US,   BH_FR,   BH_OS,   BH_WINC, BH_AIDE,                   XXXXXXX, KC_VOLD, KC_MUTE, KC_VOLU, XXXXXXX, XXXXXXX,
    XXXXXXX, RM_TOGG, RM_HUEU, RM_SATU, RM_VALU, BH_FICHE,                   XXXXXXX, KC_MPRV, KC_MPLY, KC_MNXT, XXXXXXX, XXXXXXX,
    XXXXXXX, RM_NEXT, RM_HUED, RM_SATD, RM_VALD, BH_DECOR, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                      _______, _______, _______, _______, _______, _______, _______, _______, _______, _______
),
};

#ifdef CHORDAL_HOLD
// Une lettre maintenue ne devient modificateur qu'avec une touche de l'autre
// main. '*' = pouces et Ctrl/Échap, sans restriction.
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    '*', 'L', 'L', 'L', 'L', 'L', '*', '*', 'R', 'R', 'R', 'R', 'R', 'R',
              '*', '*', '*', '*', '*', '*', '*', '*', '*', '*'
);
#endif
// clang-format on

// Pas de répétition pour Entrée : on peut enchaîner Entrée puis les chiffres.
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    return keycode == TH_NUM ? 0 : QUICK_TAP_TERM;
}

// Ctrl/Échap : Ctrl dès qu'une autre touche est enfoncée, sans attendre.
bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    return keycode == CTL_ESC;
}

#ifdef FLOW_TAP_TERM
// En pleine frappe, une lettre reste une lettre.
bool is_flow_tap_key(uint16_t keycode) {
    if (get_mods() & (MOD_MASK_CG | MOD_BIT(KC_LALT))) return false;
    uint8_t kc = get_tap_keycode(keycode);
    return (kc >= KC_A && kc <= KC_0) || (kc >= KC_SPC && kc <= KC_SLSH);
}
#endif

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (!process_record_bepo_host(keycode, record)) return false;
    // Tes propres macros viennent ici.
    return true;
}

// --- Couleurs et écrans : voir visuel.c -------------------------------------
void keyboard_post_init_user(void) {
    bepo_host_init();
    visuel_init();
}

void housekeeping_task_user(void) {
    bepo_host_tache();
    visuel_sync();
}

#ifdef RGB_MATRIX_ENABLE
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    visuel_leds(led_min, led_max);
    return false;
}
#endif

#ifdef OLED_ENABLE
bool oled_task_user(void) {
    visuel_oled();
    return false; // remplace l'affichage splitkb d'origine
}
#endif
