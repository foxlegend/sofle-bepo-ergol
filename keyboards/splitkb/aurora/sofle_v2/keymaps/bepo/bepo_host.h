// SPDX-License-Identifier: GPL-2.0-or-later
//
// bepo_host : taper en bépo ou en Ergo-L sur un PC réglé en
// US International ou en AZERTY. C'est le clavier qui fait la traduction.
//
// La keymap s'écrit comme pour un PC en bépo : codes BP_* de keymap_bepo.h.

#pragma once

#include QMK_KEYBOARD_H
#include "keymap_bepo.h"

// Touches à placer dans la keymap. Le choix est mémorisé dans le clavier.
#define BH_US (QK_USER + 0x60)   // PC réglé en « États-Unis (international) »
#define BH_FR (QK_USER + 0x61)   // PC réglé en « Français (AZERTY) » classique
#define BH_OS (QK_USER + 0x62)   // PC déjà réglé en bépo : aucune traduction
#define BH_WINC (QK_USER + 0x63) // caractères rares : sans, WinCompose, code Windows
#define BH_AIDE (QK_USER + 0x64) // couleurs d'aide, ou effets RGB habituels
#define BH_FICHE (QK_USER + 0x65) // écrans : aide-mémoire permanent, ou décor
#define BH_DECOR (QK_USER + 0x66) // écrans : décor suivant
#define BH_BEPO (QK_USER + 0x67)  // taper en bépo
#define BH_ERGOL (QK_USER + 0x68) // taper en Ergo-L

// Caractères indépendants de la disposition, pour les couches NAV et Chiffres
#define CT_BASE (QK_USER + 0x80) // Ctrl + lettre
#define CT_C (CT_BASE + 2)
#define CT_V (CT_BASE + 21)
#define CT_X (CT_BASE + 23)
#define CT_Z (CT_BASE + 25)
#define IS_CT(kc) ((kc) >= CT_BASE && (kc) < CT_BASE + 26)
#define CH_BASE (QK_USER + 0x100) // CH_BASE + code ASCII
#define IS_CH(kc) ((kc) >= CH_BASE && (kc) < CH_BASE + 0x80)
#define CH_EURO (CH_BASE + 1)
#define CH_ECIR (CH_BASE + 2)
#define CH_PERM (CH_BASE + 3) // ‰
#define CH_PRIM (CH_BASE + 4) // ′
#define CH_DPRM (CH_BASE + 5) // ″
#define CH_DEG (CH_BASE + 6)  // °
#define CH_PERC (CH_BASE + '%')
#define CH_ASTR (CH_BASE + '*')
#define CH_PLUS (CH_BASE + '+')
#define CH_COMM (CH_BASE + ',')
#define CH_MINS (CH_BASE + '-')
#define CH_DOT (CH_BASE + '.')
#define CH_SLSH (CH_BASE + '/')
#define CH_EQL (CH_BASE + '=')
#define CH_0 (CH_BASE + '0')
#define CH_1 (CH_BASE + '1')
#define CH_2 (CH_BASE + '2')
#define CH_3 (CH_BASE + '3')
#define CH_4 (CH_BASE + '4')
#define CH_5 (CH_BASE + '5')
#define CH_6 (CH_BASE + '6')
#define CH_7 (CH_BASE + '7')
#define CH_8 (CH_BASE + '8')
#define CH_9 (CH_BASE + '9')

typedef enum { BEPO_HOST_US = 0, BEPO_HOST_FR = 1, BEPO_HOST_BEPO = 2 } bepo_host_t;

// Pause (ms) entre les étapes d'une combinaison. À augmenter (10, 15...) si
// des caractères sautent ou perdent leur accent.
#ifndef BEPO_HOST_DELAY
#    define BEPO_HOST_DELAY 5
#endif

// Répétition des caractères obtenus par combinaison : délai, puis période (ms)
#ifndef BEPO_REP_DELAI
#    define BEPO_REP_DELAI 500
#endif
#ifndef BEPO_REP_PERIODE
#    define BEPO_REP_PERIODE 45
#endif

// Touche Compose à choisir aussi dans WinCompose. Ne pas utiliser Alt droite :
// c'est AltGr, dont US International et AZERTY ont besoin.
#ifndef BEPO_WINCOMPOSE_KEY
#    define BEPO_WINCOMPOSE_KEY KC_SCROLL_LOCK
#endif

// À appeler dans process_record_user(). Renvoie false si la touche est traitée.
bool process_record_bepo_host(uint16_t keycode, keyrecord_t *record);

bepo_host_t bepo_host_get(void);
void        bepo_host_set(bepo_host_t host);

// Disposition tapée ; la valeur est aussi le numéro de sa couche de base
typedef enum { DISPO_BEPO = 0, DISPO_ERGOL = 1 } dispo_t;
void        bepo_dispo_set(dispo_t dispo);
void        bepo_host_init(void);  // à appeler dans keyboard_post_init_user()
void        bepo_host_tache(void); // à appeler dans housekeeping_task_user()
bool        bepo_wincompose_enabled(void);
bool        bepo_caps_enabled(void);

// --- Pour les LED et les écrans -------------------------------------------

// Façon d'envoyer les caractères absents du PC et de Windows-1252
typedef enum { UNI_SANS, UNI_WINCOMPOSE, UNI_WINDOWS, UNI_NOMBRE } unicode_t;

typedef enum { DECOR_AURORE, DECOR_JARDIN, DECOR_LUCIOLES, DECOR_GALAXIE, DECOR_NOMBRE } decor_t;

typedef struct __attribute__((packed)) {
    uint8_t host : 2;
    uint8_t uni : 2; // unicode_t
    uint8_t aide : 1;
    uint8_t caps : 1;
    uint8_t altgr : 1;
    uint8_t fiche : 1;
    uint8_t dispo : 1; // dispo_t
    uint8_t decor; // voir decor_t
    uint8_t mods;  // modificateurs tenus ou en attente
    uint8_t morte; // accent en attente : 0 = aucun
#define MORTE_1DK 31 // la touche ★ d'Ergo-L
} bepo_etat_t;

typedef enum {
    BG_AUCUN,  // pas une touche de caractère
    BG_VIDE,   // rien à cet endroit du bépo
    BG_NORMAL, // caractère direct
    BG_MORTE,  // touche morte
    BG_ACCENT, // se combine avec l'accent en attente
    BG_RARE,   // demande WinCompose ou le code Windows, pas activés
} bepo_genre_t;

void     bepo_etat_lire(bepo_etat_t *e);
uint16_t bepo_caractere(uint8_t kc, uint8_t extra, const bepo_etat_t *e, bepo_genre_t *genre);
uint16_t bepo_signe_mort(const bepo_etat_t *e);
uint16_t bepo_code_caractere(uint16_t keycode); // d'un code CH_*
