// SPDX-License-Identifier: GPL-2.0-or-later
#include "visuel.h"
#include "police.h"
#include "transactions.h"
#include "sync_timer.h"

// ---------------------------------------------------------------------------
// État partagé : la moitié branchée en USB l'envoie à l'autre
// ---------------------------------------------------------------------------

static bepo_etat_t etat;
static bool        etat_connu = false; // faux tant que l'autre moitié n'a rien envoyé

static void recevoir_etat(uint8_t in_len, const void *in, uint8_t out_len, void *out) {
    if (in_len == sizeof(etat)) {
        memcpy(&etat, in, sizeof(etat));
        etat_connu = true;
    }
}

// ---------------------------------------------------------------------------
// Changement de disposition : une vague de couleur, le nom sur les écrans.
// Rien n'attend : le clavier tape déjà dans la nouvelle disposition.
// ---------------------------------------------------------------------------

#define VAGUE_LED 1000     // durée de la vague, ms
#define VAGUE_ECRAN 1900   // durée du nom sur les écrans, ms

static bool     vague = false;
static uint32_t vague_debut;

static uint16_t vague_age(void) {
    const int32_t age = sync_timer_read32() - vague_debut;
    return age < 0 ? 0 : age > VAGUE_ECRAN ? VAGUE_ECRAN : age; // l'heure commune peut reculer un peu
}

static void vague_suivre(void) {
    static bool    connue = false;
    static uint8_t avant;
    if (!etat_connu) return;
    const uint8_t dispo = etat.dispo;
    if (connue && dispo != avant) { // pas de vague au branchement
        vague       = true;
        vague_debut = sync_timer_read32();
    }
    connue = true;
    avant  = dispo;
    if (vague && vague_age() >= VAGUE_ECRAN) vague = false;
}

void visuel_init(void) {
    transaction_register_rpc(SYNC_BEPO, recevoir_etat);
}

void visuel_sync(void) {
    if (!is_keyboard_master()) {
        vague_suivre();
        return;
    }
    static uint32_t    dernier = 0;
    static bepo_etat_t envoye;
    bepo_etat_lire(&etat);
    etat_connu = true;
    vague_suivre();
    // À chaque changement, et toutes les 500 ms si l'autre moitié a redémarré
    if (memcmp(&etat, &envoye, sizeof(etat)) || timer_elapsed32(dernier) > 500) {
        if (transaction_rpc_send(SYNC_BEPO, sizeof(etat), &etat)) envoye = etat;
        dernier = timer_read32();
    }
}

// ---------------------------------------------------------------------------
// Ce que fait une touche en ce moment
// ---------------------------------------------------------------------------

typedef enum {
    T_ETEINTE, // rien ici
    T_FOND,    // inchangée par rapport à la couche de base
    T_LETTRE,
    T_REPOS,   // rangée de repos
    T_SIGNE,   // signe obtenu avec Maj ou AltGr
    T_CHIFFRE,
    T_DEPLACEE, // W et Tab : pas à leur place du TypeMatrix
    T_MORTE,
    T_ACCENT,
    T_RARE,
    T_MAJ,
    T_MOD,
    T_NAV,
    T_FONCTION,
    T_RACCOURCI,
    T_EFFACER,
    T_ENTREE,
    T_VERS_NAV,
    T_VERS_NUM,
    T_ALTGR,
    T_REGLAGE,
    T_CHOISI, // réglage actif
} type_t;

typedef struct {
    type_t   type;
    uint16_t dessin; // caractère ou pictogramme pour l'écran
} touche_t;

static const struct {
    uint8_t  kc;
    uint8_t  type;
    uint16_t dessin;
} PROGMEM speciales[] = {
    {KC_UP, T_NAV, 0xE100},      {KC_DOWN, T_NAV, 0xE101},   {KC_LEFT, T_NAV, 0xE102},    {KC_RGHT, T_NAV, 0xE103},
    {KC_PGUP, T_NAV, 0xE104},    {KC_PGDN, T_NAV, 0xE105},   {KC_HOME, T_NAV, 0xE106},    {KC_END, T_NAV, 0xE107},
    {KC_BSPC, T_EFFACER, 0xE108}, {KC_DEL, T_EFFACER, 0xE109}, {KC_ENT, T_ENTREE, 0xE10A}, {KC_TAB, T_DEPLACEE, 0xE10B},
    {KC_LSFT, T_MAJ, 0xE10C},    {KC_RSFT, T_MAJ, 0xE10C},   {KC_LCTL, T_MOD, 0xE10E},    {KC_RCTL, T_MOD, 0xE10E},
    {KC_LALT, T_MOD, 0xE10F},    {KC_LGUI, T_MOD, 0xE110},   {KC_RGUI, T_MOD, 0xE110},    {KC_RALT, T_ALTGR, 'G'},
    {KC_ESC, T_EFFACER, 0xE111}, {KC_CAPS, T_MAJ, 0xE112},   {KC_INS, T_RACCOURCI, 'I'},  {KC_PSCR, T_RACCOURCI, 'P'},
    {KC_APP, T_RACCOURCI, '='},  {KC_MUTE, T_REGLAGE, 0xE115}, {KC_VOLD, T_REGLAGE, '-'}, {KC_VOLU, T_REGLAGE, '+'},
    {KC_MPRV, T_REGLAGE, 0xAB},  {KC_MNXT, T_REGLAGE, 0xBB}, {KC_MPLY, T_REGLAGE, '>'},
};

static uint8_t mods_5vers8(uint8_t m) {
    return (m & 0x10) ? (m & 0xF) << 4 : (m & 0xF);
}

static bool a_un_dessin(uint16_t cp) {
    for (uint16_t i = 0; i < ARRAY_SIZE(glyphes); i++) {
        if (pgm_read_word(&glyphes[i].cp) == cp) return true;
    }
    return false;
}

__attribute__((unused)) static touche_t lire_touche(uint8_t row, uint8_t col) {
    const keypos_t pos    = {.row = row, .col = col};
    const uint8_t  active = get_highest_layer(layer_state);
    const uint8_t  couche = layer_switch_get_layer(pos);
    const uint16_t kc16   = keymap_key_to_keycode(couche, pos);
    const bool     fond   = couche < active; // touche vue « à travers » la couche
    touche_t       t      = {T_ETEINTE, 0};
    uint8_t        kc     = 0;
    uint8_t        extra  = 0;

    if (kc16 == KC_NO) return t;
    if (IS_QK_LAYER_TAP(kc16)) {
        const uint8_t vers = QK_LAYER_TAP_GET_LAYER(kc16);
        t.type             = vers == COUCHE_NAV ? T_VERS_NAV : T_VERS_NUM;
        t.dessin           = (kc16 & 0xFF) == KC_ENT ? 0xE10A : 0xE108;
        return t;
    }
    if (IS_QK_ONE_SHOT_MOD(kc16)) return (touche_t){T_MAJ, 0xE10C};
    if (IS_QK_MOMENTARY(kc16)) return (touche_t){T_REGLAGE, 0xE116};
    if (IS_QK_MOD_TAP(kc16)) {
        kc = kc16 & 0xFF;
        if (kc == KC_ESC) return (touche_t){T_MOD, 0xE10E}; // Ctrl / Échap
    } else if (IS_QK_MODS(kc16)) {
        kc    = kc16 & 0xFF;
        extra = mods_5vers8(QK_MODS_GET_MODS(kc16));
        if (extra & MOD_MASK_CTRL) {
            if (kc == KC_LEFT) return (touche_t){T_NAV, 0xE113};
            if (kc == KC_RGHT) return (touche_t){T_NAV, 0xE114};
            if (kc == KC_BSPC) return (touche_t){T_EFFACER, 0xE113};
            const bepo_etat_t neutre = {.host = etat.host, .dispo = etat.dispo, .mods = MOD_BIT(KC_LSFT)};
            bepo_genre_t      g;
            return (touche_t){T_RACCOURCI, bepo_caractere(kc, 0, &neutre, &g)};
        }
    } else if (kc16 <= 0xFF) {
        kc = kc16;
    } else if (IS_CT(kc16)) {
        return (touche_t){T_RACCOURCI, 'A' + kc16 - CT_BASE};
    } else if (IS_CH(kc16)) {
        const uint16_t c = bepo_code_caractere(kc16);
        if ((c == 0x2032 || c == 0x2033) && etat.uni == UNI_SANS && etat.host != BEPO_HOST_BEPO) return t; // saisie Unicode requise
        return (touche_t){c >= '0' && c <= '9' ? T_CHIFFRE : c == 0xEA ? T_LETTRE : T_SIGNE, c};
    } else {
        // Réglages : LED, cible, mode flash
        t.type = T_REGLAGE;
        switch (kc16) {
            case BH_US: t.dessin = 'U'; if (etat.host == BEPO_HOST_US) t.type = T_CHOISI; break;
            case BH_FR: t.dessin = 'F'; if (etat.host == BEPO_HOST_FR) t.type = T_CHOISI; break;
            case BH_OS: t.dessin = 'B'; if (etat.host == BEPO_HOST_BEPO) t.type = T_CHOISI; break;
            case BH_BEPO: t.dessin = 'b'; if (etat.dispo == DISPO_BEPO) t.type = T_CHOISI; break;
            case BH_ERGOL: t.dessin = 'e'; if (etat.dispo == DISPO_ERGOL) t.type = T_CHOISI; break;
            case BH_WINC: t.dessin = etat.uni == UNI_WINCOMPOSE ? 'W' : etat.uni == UNI_WINDOWS ? 'H' : '-'; if (etat.uni) t.type = T_CHOISI; break;
            case BH_AIDE: t.dessin = '?'; if (etat.aide) t.type = T_CHOISI; break;
            case BH_DECOR: t.dessin = '1' + etat.decor; break;
            case BH_FICHE: t.dessin = 'a'; if (etat.fiche) t.type = T_CHOISI; break;
            case QK_BOOT: t.dessin = 0xE117; t.type = T_EFFACER; break;
            default: t.dessin = 0xE116;
        }
        return t;
    }

    for (uint8_t i = 0; i < ARRAY_SIZE(speciales); i++) {
        if (pgm_read_byte(&speciales[i].kc) != kc) continue;
        t.type   = pgm_read_byte(&speciales[i].type);
        t.dessin = pgm_read_word(&speciales[i].dessin);
        // Au-dessus d'une couche, seules les touches utiles restent en couleur
        if (fond && t.type != T_MAJ && t.type != T_MOD && t.type != T_ALTGR) t.type = T_FOND;
        if (kc == KC_TAB && etat.dispo == DISPO_ERGOL && t.type == T_DEPLACEE) t.type = T_LETTRE; // à sa place
        return t;
    }
    if (kc >= KC_F1 && kc <= KC_F12) {
        const uint8_t n = kc - KC_F1 + 1;
        return (touche_t){T_FONCTION, '0' + n % 10};
    }

    bepo_genre_t genre;
    t.dessin = bepo_caractere(kc, extra, &etat, &genre);
    if (genre == BG_ACCENT && !a_un_dessin(t.dessin)) { // ā, δ... : on montre la touche elle-même
        bepo_etat_t  nue = etat;
        bepo_genre_t g;
        nue.morte = 0;
        t.dessin  = bepo_caractere(kc, extra, &nue, &g);
        t.type    = T_ACCENT;
        return t;
    }
    switch (genre) {
        case BG_AUCUN:
        case BG_VIDE:
            return (touche_t){T_ETEINTE, 0};
        case BG_MORTE:
            t.type = fond ? T_FOND : T_MORTE;
            break;
        case BG_ACCENT: {
            // Après ★, les lettres accentuées ressortent ; les autres signes restent discrets
            const uint16_t c      = t.dessin;
            const bool     lettre = etat.morte != MORTE_1DK || (c >= 0xC0 && c <= 0xFF && c != 0xD7 && c != 0xF7) || c == 0x152 || c == 0x153 || c == 0x1E9E;
            t.type                = lettre ? T_ACCENT : T_SIGNE;
            break;
        }
        case BG_RARE:
            t.type = T_ETEINTE;
            break;
        case BG_NORMAL: {
            const uint16_t c = t.dessin;
            if (fond) {
                t.type = T_FOND;
            } else if (etat.morte) {
                t.type = T_ETEINTE; // ne se combine pas avec l'accent
            } else if (c >= '0' && c <= '9') {
                t.type = T_CHIFFRE;
            } else if (etat.altgr || active == COUCHE_NUM) {
                t.type = T_SIGNE;
            } else if (kc == BP_W) {
                t.type = T_DEPLACEE;
            } else if (etat.mods & MOD_MASK_SHIFT && !((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE))) {
                t.type = T_SIGNE;
            } else {
                switch (kc) {
                    case BP_A: case BP_U: case BP_I: case BP_E:
                    case BP_T: case BP_S: case BP_R: case BP_N:
                        t.type = T_REPOS;
                        break;
                    default:
                        t.type = T_LETTRE;
                }
            }
            break;
        }
    }
    return t;
}

// ---------------------------------------------------------------------------
// LED
// ---------------------------------------------------------------------------

#ifdef RGB_MATRIX_ENABLE

typedef struct { uint8_t r, g, b; } coul_t;

// clang-format off
static const coul_t PROGMEM couleurs[] = {
    [T_ETEINTE]   = {  0,   0,   0},
    [T_FOND]      = { 10,  10,  10},
    [T_LETTRE]    = { 70,  70,  60}, // blanc doux
    [T_REPOS]     = {  0,  70, 255}, // bleu
    [T_SIGNE]     = {255, 200,  60}, // blanc chaud
    [T_CHIFFRE]   = {  0, 255,  40}, // vert
    [T_DEPLACEE]  = {255,   0, 110}, // rose
    [T_MORTE]     = {255,  80,   0}, // orange
    [T_ACCENT]    = {255,  80,   0},
    [T_RARE]      = {140,   0, 255}, // violet
    [T_MAJ]       = {255, 170,   0}, // jaune
    [T_MOD]       = { 45,   0,  90}, // violet discret
    [T_NAV]       = {  0, 220, 220}, // cyan
    [T_FONCTION]  = {  0,  60, 255},
    [T_RACCOURCI] = {255,   0, 110},
    [T_EFFACER]   = {255,   0,   0}, // rouge
    [T_ENTREE]    = {  0, 255,  40},
    [T_VERS_NAV]  = {  0, 220, 220}, // couleur de la couche qu'elle ouvre
    [T_VERS_NUM]  = {  0, 255,  40},
    [T_ALTGR]     = {255,  80,   0},
    [T_REGLAGE]   = { 60,  60,  60},
    [T_CHOISI]    = {  0, 255,  40},
};
// clang-format on

static coul_t couleur_dessous(void) {
    const uint8_t couche = get_highest_layer(layer_state);
    if (etat.morte) return couleurs[T_MORTE];
    if (couche == COUCHE_REGL) return (coul_t){120, 120, 120};
    if (couche == COUCHE_NUM) return couleurs[T_CHIFFRE];
    if (couche == COUCHE_NAV) return couleurs[T_NAV];
    if (etat.altgr) return couleurs[T_ALTGR];
    if (etat.caps) return couleurs[T_EFFACER];
    if (etat.mods & MOD_MASK_SHIFT) return couleurs[T_MAJ];
    switch (etat.host) { // au repos : la disposition réglée sur le PC
        case BEPO_HOST_US: return (coul_t){0, 40, 255};
        case BEPO_HOST_FR: return (coul_t){130, 130, 130};
        default: return (coul_t){140, 0, 255};
    }
}

// Respiration entre 45 % et 100 %, période 1 s
static uint8_t respiration(void) {
    const uint16_t t = timer_read() & 1023;
    const uint16_t v = t < 512 ? t / 2 : (1023 - t) / 2;
    return 115 + v * 140 / 256;
}

// La vague : bleue de droite à gauche pour le bépo, orange de gauche à droite
// pour Ergo-L. Devant elle les touches s'assombrissent, derrière elle les
// nouvelles couleurs apparaissent.
static bool     vague_led = false;
static uint16_t vague_temps;

#    define VAGUE_CRETE 14 // montée, en unités QMK : le clavier fait 224 de large
#    define VAGUE_TRAINE 80

// Force de la vague sur une LED ; sombre = part de sa couleur normale
static uint8_t vague_force(uint8_t led, uint8_t *sombre) {
    const int16_t x     = etat.dispo == DISPO_ERGOL ? g_led_config.point[led].x : 224 - g_led_config.point[led].x;
    const int16_t recul = (int32_t)vague_temps * (224 + VAGUE_CRETE + VAGUE_TRAINE) / VAGUE_LED - VAGUE_CRETE - x;
    if (recul <= -VAGUE_CRETE) { // pas encore passée
        *sombre = 255 - MIN(200, vague_temps * 4 / 3);
        return 0;
    }
    *sombre = 255;
    if (recul < 0) return (recul + VAGUE_CRETE) * 255 / VAGUE_CRETE;
    if (recul < VAGUE_TRAINE) return (VAGUE_TRAINE - recul) * 255 / VAGUE_TRAINE;
    return 0;
}

static void poser(uint8_t led, coul_t c, uint8_t force) {
    if (vague_led) {
        static const coul_t teintes[] = {[DISPO_BEPO] = {0, 50, 255}, [DISPO_ERGOL] = {255, 80, 0}};
        const coul_t        n         = teintes[etat.dispo];
        uint8_t             sombre;
        const uint8_t       f     = vague_force(led, &sombre);
        const uint8_t       ecume = f > 215 ? (f - 215) * 2 : 0; // la crête blanchit
        const uint16_t      reste = (uint16_t)force * sombre / 255 * (255 - f) / 255;
        c.r   = MIN(255, c.r * reste / 255 + n.r * f / 255 + ecume);
        c.g   = MIN(255, c.g * reste / 255 + n.g * f / 255 + ecume);
        c.b   = MIN(255, c.b * reste / 255 + n.b * f / 255 + ecume);
        force = 255;
    }
    const uint16_t v = (uint16_t)rgb_matrix_get_val() * force / 255;
    rgb_matrix_set_color(led, c.r * v / 255, c.g * v / 255, c.b * v / 255);
}

void visuel_leds(uint8_t led_min, uint8_t led_max) {
    vague_temps = vague ? vague_age() : VAGUE_LED;
    vague_led   = vague_temps < VAGUE_LED;
    if (!etat.aide) { // sans les couleurs d'aide, seule la vague passe sur l'effet choisi
        uint8_t sombre;
        for (uint8_t i = led_min; vague_led && i < led_max; i++) {
            if (vague_force(i, &sombre) > 60) poser(i, (coul_t){0, 0, 0}, 0);
        }
        return;
    }
    const uint8_t souffle = respiration();
    const coul_t  dessous = couleur_dessous();

    for (uint8_t i = led_min; i < led_max; i++) {
        if (g_led_config.flags[i] & LED_FLAG_UNDERGLOW) poser(i, dessous, etat.morte ? souffle : 255);
    }
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            const uint8_t led = g_led_config.matrix_co[row][col];
            if (led == NO_LED || led < led_min || led >= led_max) continue;
            const touche_t t = lire_touche(row, col);
            poser(led, couleurs[t.type], t.type == T_ACCENT ? souffle : 255);
        }
    }
}
#endif // RGB_MATRIX_ENABLE

// ---------------------------------------------------------------------------
// Écrans : 32 x 128 en hauteur, un par moitié
// ---------------------------------------------------------------------------

#ifdef OLED_ENABLE

#    define LARG 32
#    define HAUT 128
static uint8_t image[LARG * HAUT / 8];

static void pixel(int8_t x, int16_t y, bool allume) {
    if (x < 0 || x >= LARG || y < 0 || y >= HAUT) return;
    if (allume) {
        image[x + (y / 8) * LARG] |= 1 << (y % 8);
    } else {
        image[x + (y / 8) * LARG] &= ~(1 << (y % 8));
    }
}

static void bloc(int8_t x, int16_t y, uint8_t l, uint8_t h, bool allume) {
    for (uint8_t i = 0; i < l; i++) {
        for (uint8_t j = 0; j < h; j++) pixel(x + i, y + j, allume);
    }
}

// Dessine un caractère de 5 x 10. inverse = noir sur blanc.
static void glyphe(int8_t x, int16_t y, uint16_t cp, bool inverse) {
    if (inverse) bloc(x - 1, y - 1, 7, 12, true);
    if (cp == 0xA0 || cp == 0x202F || cp == ' ') cp = 0xE10D;
    for (uint16_t i = 0; i < ARRAY_SIZE(glyphes); i++) {
        if (pgm_read_word(&glyphes[i].cp) != cp) continue;
        for (uint8_t c = 0; c < 5; c++) {
            const uint16_t bits = pgm_read_word(&glyphes[i].col[c]);
            for (uint8_t l = 0; l < 10; l++) {
                if (bits >> l & 1) pixel(x + c, y + l, !inverse);
            }
        }
        return;
    }
}

static void texte(int8_t x, int16_t y, const uint16_t *s, uint8_t n, bool inverse) {
    for (uint8_t i = 0; i < n; i++) {
        if (s[i] && s[i] != ' ') glyphe(x + i * 6, y, s[i], inverse);
    }
}

static void touche_ecran(int8_t x, int16_t y, uint8_t row, uint8_t col, bool clignote) {
    const touche_t t       = lire_touche(row, col);
    const bool     appuyee = matrix_is_on(row, col);
    if (t.type == T_FOND || t.type == T_ETEINTE || !t.dessin) {
        if (appuyee) bloc(x - 1, y - 1, 7, 12, true);
        else if (t.type == T_FOND || etat.morte) pixel(x + 2, y + 5, true); // simple point
        return;
    }
    glyphe(x, y, t.dessin, appuyee || (t.type == T_ACCENT && clignote));
}

// ----- Outils ---------------------------------------------------------------

// Sinus approché : angle 0-255 pour un tour, résultat -127 à 127
static int16_t onde(uint32_t angle) {
    const int16_t a = angle & 127;
    const int16_t v = MIN(127, a * (128 - a) / 32);
    return (angle & 128) ? -v : v;
}

static uint8_t hasard(uint16_t n) {
    uint32_t h = n * 2654435761u;
    h ^= h >> 15;
    h *= 0x85EBCA6Bu;
    return h >> 24;
}

// Trame 8 x 8 : donne des demi-teintes à un écran qui n'a que noir et blanc
static uint8_t trame(uint8_t x, uint8_t y) {
    static const uint8_t PROGMEM t[8][8] = {
        {0, 48, 12, 60, 3, 51, 15, 63}, {32, 16, 44, 28, 35, 19, 47, 31},
        {8, 56, 4, 52, 11, 59, 7, 55},  {40, 24, 36, 20, 43, 27, 39, 23},
        {2, 50, 14, 62, 1, 49, 13, 61}, {34, 18, 46, 30, 33, 17, 45, 29},
        {10, 58, 6, 54, 9, 57, 5, 53},  {42, 26, 38, 22, 41, 25, 37, 21},
    };
    return pgm_read_byte(&t[y & 7][x & 7]) * 4 + 2;
}

static bool allume(uint8_t x, uint8_t y) {
    return image[x + (y / 8) * LARG] >> (y % 8) & 1;
}

// Grand caractère : la police 5 x 10 doublée, avec les diagonales adoucies
static void grand_glyphe(int8_t x, int16_t y, uint16_t cp) {
    for (uint16_t i = 0; i < ARRAY_SIZE(glyphes); i++) {
        if (pgm_read_word(&glyphes[i].cp) != cp) continue;
#    define POINT(cx, cy) ((cx) >= 0 && (cx) < 5 && (cy) >= 0 && (cy) < 10 && (pgm_read_word(&glyphes[i].col[cx]) >> (cy) & 1))
        for (int8_t cx = 0; cx < 5; cx++) {
            for (int8_t cy = 0; cy < 10; cy++) {
                const bool p = POINT(cx, cy), h = POINT(cx, cy - 1), b = POINT(cx, cy + 1), g = POINT(cx - 1, cy), d = POINT(cx + 1, cy);
                bool       e[4] = {p, p, p, p};
                if (h != b && g != d) {
                    e[0] = g == h ? g : p;
                    e[1] = h == d ? d : p;
                    e[2] = g == b ? g : p;
                    e[3] = b == d ? d : p;
                }
                for (uint8_t k = 0; k < 4; k++) {
                    if (e[k]) pixel(x + cx * 2 + (k & 1), y + cy * 2 + (k >> 1), true);
                }
            }
        }
#    undef POINT
        return;
    }
}

// ----- Le décor --------------------------------------------------------------

#    include "decors.h"

// ----- L'aide-mémoire --------------------------------------------------------

typedef enum { V_PAYSAGE, V_BEPO, V_MAJ, V_ALTGR, V_ACCENT, V_NAV, V_NUM, V_REGL } vue_t;

static vue_t vue_demandee(uint8_t couche) {
    if (couche == COUCHE_REGL) return V_REGL;
    if (etat.morte) return V_ACCENT;
    if (couche == COUCHE_NAV) return V_NAV;
    if (couche == COUCHE_NUM) return V_NUM;
    if (etat.altgr) return V_ALTGR;
    if ((etat.mods & MOD_MASK_SHIFT) && !(etat.mods & (MOD_MASK_CTRL | MOD_BIT(KC_LALT) | MOD_MASK_GUI))) return V_MAJ;
    return etat.fiche ? V_BEPO : V_PAYSAGE;
}

static void dessiner_fiche(vue_t vue, bool gauche, uint8_t base, uint32_t age, bool clignote) {
    static const uint16_t PROGMEM titres[][3] = {
        [V_PAYSAGE] = {0, 0, 0},     [V_BEPO] = {'a', 'b', 'c'}, [V_MAJ] = {'M', 'A', 'J'}, [V_ALTGR] = {'{', '@', '}'},
        [V_ACCENT] = {0, 0, 0},      [V_NAV] = {'N', 'A', 'V'},  [V_NUM] = {'1', '2', '3'}, [V_REGL] = {'R', 0xC9, 'G'},
    };
    bloc(0, 0, LARG, 103, false);

    // Titre en grand : les lettres tombent l'une après l'autre
    if (vue == V_ACCENT) {
        grand_glyphe(1, 0, bepo_signe_mort(&etat));
        glyphe(13, 5, '+', false);
        if (clignote) grand_glyphe(21, -1, '?');
    } else {
        for (uint8_t i = 0; i < 3; i++) {
            const int32_t a = (int32_t)age - i * 50;
            if (a > 0) grand_glyphe(i * 11, -1 - (a < 120 ? (120 - a) / 6 : 0), pgm_read_word(&titres[vue][i]));
        }
    }
    // Filet qui s'étire depuis le centre
    const uint8_t demi = MIN(16, age / 10);
    bloc(16 - demi, 19, demi * 2, 1, true);

    for (uint8_t r = 0; r < 4; r++) {
        for (uint8_t c = 0; c < 5; c++) {
            // Les touches s'allument en vague depuis le centre du clavier
            const uint8_t loin = (gauche ? 4 - c : c) + r;
            if (age > loin * 28) touche_ecran(1 + c * 6, 24 + r * 12, base + r, gauche ? 4 - c : c, clignote);
        }
    }
    bloc(16 - demi, 72, demi * 2, 1, true);
    for (uint8_t c = 0; c < 5; c++) {
        if (age > 180) touche_ecran(1 + c * 6, 76, base + 4, gauche ? 5 - c : c + 1, clignote);
    }
    for (uint8_t x = 0; x < demi * 2; x += 2) pixel(x, 88, true);
    if (age > 220) {
        glyphe(1, 91, 0xE118, false);
        for (uint8_t r = 0; r < 4; r++) touche_ecran(7 + r * 6, 91, base + r, 5, clignote);
    }
}

// ----- Le nom de la disposition, au changement ----------------------------------

// Lettre de 15 x 30, bordée de noir pour rester lisible sur le décor
static void lettre_geante(int8_t x, int16_t y, uint16_t cp) {
    for (uint16_t i = 0; i < ARRAY_SIZE(glyphes); i++) {
        if (pgm_read_word(&glyphes[i].cp) != cp) continue;
        for (uint8_t passe = 0; passe < 2; passe++) {
            for (uint8_t c = 0; c < 5; c++) {
                const uint16_t bits = pgm_read_word(&glyphes[i].col[c]);
                for (uint8_t l = 0; l < 10; l++) {
                    if (!(bits >> l & 1)) continue;
                    if (passe) bloc(x + c * 3, y + l * 3, 3, 3, true);
                    else bloc(x + c * 3 - 2, y + l * 3 - 2, 7, 7, false);
                }
            }
        }
        return;
    }
}

static void dessiner_nom(bool gauche, uint16_t age, const uint8_t *dessous) {
    static const uint16_t PROGMEM noms[2][3][2] = {
        [DISPO_BEPO]  = {{'B', 0xC9}, {'P', 'O'}, {0, 0}},
        [DISPO_ERGOL] = {{'E', 'R'}, {'G', 'O'}, {'-', 'L'}},
    };
    const bool    ergol  = etat.dispo == DISPO_ERGOL;
    const uint8_t lignes = ergol ? 3 : 2;
    const int16_t haut   = (103 - lignes * 33) / 2;
    // Le décor pâli, puis les lettres
    for (uint8_t y = 0; y < 103; y++) {
        for (uint8_t x = 0; x < LARG; x++) {
            if (trame(x, y) >= 50) pixel(x, y, false);
        }
    }
    for (uint8_t l = 0; l < lignes; l++) {
        for (uint8_t c = 0; c < 2; c++) {
            const uint16_t cp = pgm_read_word(&noms[etat.dispo][l][c]);
            if (cp) lettre_geante(c * 16 + 1, haut + l * 33, cp);
        }
    }
    // Un rideau de lumière traverse les deux écrans, dans le sens de la vague
    // des touches, et découvre les lettres. À la fin, tout se dissout.
    const int16_t front = (int32_t)age * 128 / 700 - 24;
    const uint8_t reste = age > VAGUE_ECRAN - 350 ? (VAGUE_ECRAN - age) * 255 / 350 : 255;
    for (uint8_t y = 0; y < 103; y++) {
        for (uint8_t x = 0; x < LARG; x++) {
            const int16_t panorama = x + (gauche ? 0 : 48);
            const int16_t recul    = front - (ergol ? panorama : 79 - panorama) + onde(y * 3 + age / 4) / 32;
            const uint8_t seuil    = trame(x, y);
            const uint8_t masque   = 1 << (y % 8);
            const uint16_t octet   = x + (y / 8) * LARG;
            if (recul < 0 || seuil >= reste) {
                pixel(x, y, dessous[octet] & masque);
            } else if (recul < 20 && seuil < 255 - recul * 12) {
                pixel(x, y, true);
            }
        }
    }
}

// ----- Assemblage -------------------------------------------------------------

static void suivre_frappe(uint8_t base, bool gauche, uint32_t t) {
    static matrix_row_t avant[MATRIX_ROWS / 2];
    static uint32_t     pas = 0;
    for (uint8_t r = 0; r < MATRIX_ROWS / 2; r++) {
        const matrix_row_t ligne = matrix_get_row(base + r), neuves = ligne & ~avant[r];
        avant[r] = ligne;
        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
            if (!(neuves >> c & 1)) continue;
            // La touche allume un rayon à son aplomb
            const uint8_t x = (gauche ? 5 - c : c) * 5 + 3;
            for (int8_t d = -3; d <= 3; d++) {
                const int8_t  xd = x + d;
                const uint8_t f  = 255 - (d < 0 ? -d : d) * 55;
                if (xd >= 0 && xd < LARG) eclat[xd] = MAX(eclat[xd], f);
            }
            elan = MIN(255, elan + 26);
            decor_touche(x, r, gauche);
            if (++frappes % 40 == 0) filante = t; // une étoile filante toutes les 40 touches
        }
    }
    if (t - pas > 40) {
        pas  = t;
        elan = elan > 3 ? elan - 3 : 0;
        for (uint8_t x = 0; x < LARG; x++) eclat[x] = eclat[x] * 7 / 8;
    }
}

void visuel_oled(void) {
    const bool     gauche   = is_keyboard_left();
    const uint8_t  base     = gauche ? 0 : MATRIX_ROWS / 2;
    const uint32_t t        = sync_timer_read32(); // la même heure des deux côtés : panorama continu
    const uint8_t  couche   = get_highest_layer(layer_state);
    const bool     clignote = t & 256;

    static vue_t    voulue = V_PAYSAGE, montree = V_BEPO;
    static uint32_t depuis = 0, apparition = 0;
    static uint8_t  fondu = 0; // 0 = paysage, 255 = aide-mémoire
    static uint32_t image_avant = 0;

    suivre_frappe(base, gauche, t);

    // En frappe normale, Maj, AltGr et les accents sont brefs : on n'affiche
    // l'aide que si tu hésites. Une couche l'affiche tout de suite.
    const vue_t demande = vue_demandee(couche);
    if (demande != voulue) {
        voulue = demande;
        depuis = t;
    }
    uint16_t delai = 0;
    if (voulue == V_MAJ || voulue == V_ACCENT) delai = 350;
    if (voulue == V_ALTGR) delai = 200;
    if (etat.fiche) delai = 0;
    const bool aide = voulue != V_PAYSAGE && t - depuis >= delai;
    if (aide && (montree != voulue || fondu == 0)) {
        montree    = voulue;
        apparition = t;
    }
    const uint16_t ecart = MIN(200, t - image_avant);
    image_avant          = t;
    if (aide) fondu = MIN(255, fondu + ecart * 3 / 2);
    else fondu = fondu > ecart ? fondu - ecart : 0;

    // 1. Le décor
    memset(image, 0, sizeof(image));
    dessiner_paysage(gauche, t);

    static uint8_t paysage[sizeof(image)];
    memcpy(paysage, image, sizeof(image));

    // 2. L'aide-mémoire, fondu par la trame ; le bas du lac reste visible
    if (fondu) {
        dessiner_fiche(aide || voulue == V_PAYSAGE ? montree : voulue, gauche, base, t - apparition, clignote);
        for (uint8_t y = 0; y < 103; y++) {
            for (uint8_t x = 0; x < LARG; x++) {
                if (trame(x, y) >= fondu) pixel(x, y, paysage[x + (y / 8) * LARG] >> (y % 8) & 1);
            }
        }
    }

    // 3. Le nom de la nouvelle disposition. Une aide demandée entre-temps passe devant.
    if (vague && (!aide || voulue == V_REGL)) {
        static uint8_t dessous[sizeof(image)];
        memcpy(dessous, image, sizeof(image));
        memcpy(image, paysage, sizeof(image));
        dessiner_nom(gauche, vague_age(), dessous);
    }

    // 4. La rive : l'état du clavier
    static const uint16_t cibles[3][2] = {{'U', 'S'}, {'F', 'R'}, {'B', 'P'}};
    bloc(0, RIVE, LARG, 1, true);
    texte(1, RIVE + 3, cibles[etat.host], 2, false);
    glyphe(14, RIVE + 3, etat.dispo == DISPO_ERGOL ? 'e' : 'b', false);
    if (etat.caps) {
        glyphe(26, RIVE + 3, 0xE112, clignote);
    } else if (etat.mods & MOD_MASK_SHIFT) {
        glyphe(26, RIVE + 3, 0xE10C, true);
    }
    if (etat.mods & MOD_MASK_CTRL) glyphe(20, RIVE + 3, 0xE10E, true);
    else if (etat.mods & MOD_BIT(KC_LALT)) glyphe(20, RIVE + 3, 0xE10F, true);
    else if (etat.mods & MOD_MASK_GUI) glyphe(20, RIVE + 3, 0xE110, true);

    oled_set_cursor(0, 0);
    oled_write_raw((const char *)image, sizeof(image));
}
#endif // OLED_ENABLE
