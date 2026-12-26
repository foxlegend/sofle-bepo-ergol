// SPDX-License-Identifier: GPL-2.0-or-later
#include "bepo_host.h"

// ---------------------------------------------------------------------------
// 1. Les dispositions : le caractère de chaque touche.
//    Colonnes : seule, Maj, AltGr, Maj+AltGr
// ---------------------------------------------------------------------------

// Touches mortes du bépo (codes internes)
enum {
    D_CIRC = 0xE000, // ^
    D_ACUT,          // ´
    D_GRAV,          // `
    D_DIAE,          // ¨
    D_TILD,          // ~
    D_CEDL,          // ¸
    D_RING,          // ˚
    D_CARN,          // ˇ
    D_STRK,          // /
    D_MACR,          // ¯
    D_BREV,          // ˘
    D_OGON,          // ˛
    D_DOTA,          // ˙
    D_DACU,          // ˝
    D_COMB,          // virgule souscrite
    D_DOTB,          // point souscrit
    D_GREC,          // alphabet grec
    D_CURR,          // monnaies
    D_CORN,          // cornu : ơ ư
    D_CROC,          // crochet : ả ɓ
    D_LAST = D_CROC,
    D_1DK  = 0xE100, // la touche morte d'Ergo-L (★)
};
#define IS_DEAD(c) ((c) >= D_CIRC && (c) <= D_LAST)

#define FIRST_KC KC_A
#define LAST_KC KC_SLSH
#define IDX(kc) ((kc)-FIRST_KC)
#define IDX_NUBS IDX(KC_ENTER) // case libre du tableau, réutilisée pour Ê

// clang-format off
static const uint16_t PROGMEM bepo[LAST_KC - FIRST_KC + 1][4] = {
    [IDX(BP_DLR)]  = {'$',    '#',    0x2013, 0x00B6}, // – ¶
    [IDX(BP_DQUO)] = {'"',    '1',    0x2014, 0x201E}, // — „
    [IDX(BP_LDAQ)] = {0x00AB, '2',    '<',    0x201C}, // « “
    [IDX(BP_RDAQ)] = {0x00BB, '3',    '>',    0x201D}, // » ”
    [IDX(BP_LPRN)] = {'(',    '4',    '[',    0x2264}, // ≤
    [IDX(BP_RPRN)] = {')',    '5',    ']',    0x2265}, // ≥
    [IDX(BP_AT)]   = {'@',    '6',    '^',    0     },
    [IDX(BP_PLUS)] = {'+',    '7',    0x00B1, 0x00AC}, // ± ¬
    [IDX(BP_MINS)] = {'-',    '8',    0x2212, 0x00BC}, // − ¼
    [IDX(BP_SLSH)] = {'/',    '9',    0x00F7, 0x00BD}, // ÷ ½
    [IDX(BP_ASTR)] = {'*',    '0',    0x00D7, 0x00BE}, // × ¾
    [IDX(BP_EQL)]  = {'=',    0x00B0, 0x2260, 0x2032}, // ° ≠ ′
    [IDX(BP_PERC)] = {'%',    '`',    0x2030, 0x2033}, // ‰ ″

    [IDX(BP_B)]    = {'b',    'B',    '|',    0x00A6}, // ¦
    [IDX(BP_EACU)] = {0x00E9, 0x00C9, D_ACUT, D_DACU}, // é É
    [IDX(BP_P)]    = {'p',    'P',    '&',    0x00A7}, // §
    [IDX(BP_O)]    = {'o',    'O',    0x0153, 0x0152}, // œ Œ
    [IDX(BP_EGRV)] = {0x00E8, 0x00C8, D_GRAV, '`'   }, // è È
    [IDX(BP_DCIR)] = {D_CIRC, '!',    0x00A1, 0     }, // ¡
    [IDX(BP_V)]    = {'v',    'V',    D_CARN, 0     },
    [IDX(BP_D)]    = {'d',    'D',    0x00F0, 0x00D0}, // ð Ð
    [IDX(BP_L)]    = {'l',    'L',    D_STRK, 0     },
    [IDX(BP_J)]    = {'j',    'J',    0x0133, 0x0132}, // ĳ Ĳ
    [IDX(BP_Z)]    = {'z',    'Z',    0x0259, 0x018F}, // ə Ə
    [IDX(BP_W)]    = {'w',    'W',    D_BREV, 0     },

    [IDX(BP_A)]    = {'a',    'A',    0x00E6, 0x00C6}, // æ Æ
    [IDX(BP_U)]    = {'u',    'U',    0x00F9, 0x00D9}, // ù Ù
    [IDX(BP_I)]    = {'i',    'I',    D_DIAE, D_DOTA},
    [IDX(BP_E)]    = {'e',    'E',    0x20AC, D_CURR}, // € ¤
    [IDX(BP_COMM)] = {',',    ';',    0x2019, D_CORN}, // ’
    [IDX(BP_C)]    = {'c',    'C',    0x00A9, 0x017F}, // © ſ
    [IDX(BP_T)]    = {'t',    'T',    0x00FE, 0x00DE}, // þ Þ
    [IDX(BP_S)]    = {'s',    'S',    0x00DF, 0x1E9E}, // ß ẞ
    [IDX(BP_R)]    = {'r',    'R',    0x00AE, 0x2122}, // ® ™
    [IDX(BP_N)]    = {'n',    'N',    D_TILD, 0     },
    [IDX(BP_M)]    = {'m',    'M',    D_MACR, 0x00BA}, // º
    [IDX(BP_CCED)] = {0x00E7, 0x00C7, D_CEDL, D_COMB}, // ç Ç

    [IDX_NUBS]     = {0x00EA, 0x00CA, '/',    0     }, // ê Ê
    [IDX(BP_AGRV)] = {0x00E0, 0x00C0, '\\',   0     }, // à À
    [IDX(BP_Y)]    = {'y',    'Y',    '{',    0x2018}, // ‘
    [IDX(BP_X)]    = {'x',    'X',    '}',    0x2019}, // ’
    [IDX(BP_DOT)]  = {'.',    ':',    0x2026, 0x00B7}, // … ·
    [IDX(BP_K)]    = {'k',    'K',    '~',    0     },
    [IDX(BP_QUOT)] = {'\'',   '?',    0x00BF, D_CROC}, // ¿
    [IDX(BP_Q)]    = {'q',    'Q',    D_RING, D_DOTB},
    [IDX(BP_G)]    = {'g',    'G',    D_GREC, 0     }, // µ
    [IDX(BP_H)]    = {'h',    'H',    0x2020, 0x2021}, // † ‡
    [IDX(BP_F)]    = {'f',    'F',    D_OGON, 0x00AA}, // ª
    [IDX(KC_SPC)]  = {' ',    0x00A0, '_',    0x202F}, // espaces insécables
};

// Ergo-L 1.0, d'après keymaps/fr/ergol.toml (https://ergol.org, licence WTFPL).
// Les touches sont nommées par leur place en QWERTY.
// Colonnes : seule, Maj, AltGr, Maj+AltGr, après ★, après ★ avec Maj
// clang-format off
static const uint16_t PROGMEM ergol[LAST_KC - FIRST_KC + 1][6] = {
    [IDX(KC_GRV)]   = {'`'   , '~'   , 0     , 0     , 0     , 0     },
    [IDX(KC_1)]     = {'1'   , 0x20AC, 0x2081, 0x00B9, 0x201E, 0x201A}, // € ₁ ¹ „ ‚
    [IDX(KC_2)]     = {'2'   , 0x00AB, 0x2082, 0x00B2, 0x201C, 0x2018}, // « ₂ ² “ ‘
    [IDX(KC_3)]     = {'3'   , 0x00BB, 0x2083, 0x00B3, 0x201D, 0x2019}, // » ₃ ³ ” ’
    [IDX(KC_4)]     = {'4'   , '$'   , 0x2084, 0x2074, 0x00A2, 0     }, // ₄ ⁴ ¢
    [IDX(KC_5)]     = {'5'   , '%'   , 0x2085, 0x2075, 0x2030, 0     }, // ₅ ⁵ ‰
    [IDX(KC_6)]     = {'6'   , '^'   , 0x2086, 0x2076, 0     , 0     }, // ₆ ⁶
    [IDX(KC_7)]     = {'7'   , '&'   , 0x2087, 0x2077, 0     , 0     }, // ₇ ⁷
    [IDX(KC_8)]     = {'8'   , '*'   , 0x2088, 0x2078, 0x00A7, 0     }, // ₈ ⁸ §
    [IDX(KC_9)]     = {'9'   , '#'   , 0x2089, 0x2079, 0x00B6, 0     }, // ₉ ⁹ ¶
    [IDX(KC_0)]     = {'0'   , '@'   , 0x2080, 0x2070, 0x00B0, 0     }, // ₀ ⁰ °
    [IDX(KC_MINS)]  = {'/'   , '_'   , 0     , 0     , 0x00F7, 0x2013}, // ÷ –
    [IDX(KC_EQL)]   = {'='   , '+'   , 0     , 0     , 0x2260, 0x00B1}, // ≠ ±
    [IDX(KC_Q)]     = {'q'   , 'Q'   , '^'   , D_CIRC, 0x00E2, 0x00C2}, // â Â
    [IDX(KC_W)]     = {'c'   , 'C'   , '<'   , 0x2264, 0x00E7, 0x00C7}, // ≤ ç Ç
    [IDX(KC_E)]     = {'o'   , 'O'   , '>'   , 0x2265, 0x0153, 0x0152}, // ≥ œ Œ
    [IDX(KC_R)]     = {'p'   , 'P'   , '$'   , D_CURR, 0x00F4, 0x00D4}, // ô Ô
    [IDX(KC_T)]     = {'w'   , 'W'   , '%'   , 0x2030, 0     , 0     }, // ‰
    [IDX(KC_Y)]     = {'j'   , 'J'   , '@'   , D_RING, 0     , 0     },
    [IDX(KC_U)]     = {'m'   , 'M'   , '&'   , 0     , 0x00B5, 0     }, // µ
    [IDX(KC_I)]     = {'d'   , 'D'   , '*'   , 0x00D7, '_'   , '_'   }, // ×
    [IDX(KC_O)]     = {D_1DK , '!'   , '\''  , D_ACUT, D_DIAE, 0x00A1}, // ¡
    [IDX(KC_P)]     = {'y'   , 'Y'   , '`'   , D_GRAV, 0x00FB, 0x00DB}, // û Û
    [IDX(KC_LBRC)]  = {'['   , '{'   , 0     , 0     , 0     , 0     },
    [IDX(KC_RBRC)]  = {']'   , '}'   , 0     , 0     , 0     , 0     },
    [IDX(KC_A)]     = {'a'   , 'A'   , '{'   , D_CARN, 0x00E0, 0x00C0}, // à À
    [IDX(KC_S)]     = {'s'   , 'S'   , '('   , 0     , 0x00E9, 0x00C9}, // é É
    [IDX(KC_D)]     = {'e'   , 'E'   , ')'   , 0     , 0x00E8, 0x00C8}, // è È
    [IDX(KC_F)]     = {'n'   , 'N'   , '}'   , D_DOTA, 0x00EA, 0x00CA}, // ê Ê
    [IDX(KC_G)]     = {'f'   , 'F'   , '='   , 0x2260, 0x00F1, 0x00D1}, // ≠ ñ Ñ
    [IDX(KC_H)]     = {'l'   , 'L'   , '\\'  , D_STRK, '('   , 0     },
    [IDX(KC_J)]     = {'r'   , 'R'   , '+'   , 0x00B1, ')'   , 0     }, // ±
    [IDX(KC_K)]     = {'t'   , 'T'   , '-'   , D_MACR, 0x00EE, 0x00CE}, // î Î
    [IDX(KC_L)]     = {'i'   , 'I'   , '/'   , 0x00F7, 0x00EF, 0x00CF}, // ÷ ï Ï
    [IDX(KC_SCLN)]  = {'u'   , 'U'   , '"'   , D_DACU, 0x00F9, 0x00D9}, // ù Ù
    [IDX(KC_QUOT)]  = {'\''  , '"'   , 0     , 0     , 0     , 0     },
    [IDX(KC_BSLS)]  = {'\\'  , '|'   , 0     , 0     , 0     , 0     },
    [IDX_NUBS]      = {'<'   , '>'   , 0     , 0     , 0     , 0     },
    [IDX(KC_Z)]     = {'z'   , 'Z'   , '~'   , D_TILD, 0x00E6, 0x00C6}, // æ Æ
    [IDX(KC_X)]     = {'x'   , 'X'   , '['   , D_COMB, 0x00DF, 0x1E9E}, // ß ẞ
    [IDX(KC_C)]     = {'-'   , '?'   , ']'   , D_OGON, 0x2011, 0x00BF}, // ¿
    [IDX(KC_V)]     = {'v'   , 'V'   , '_'   , 0x2013, 0x2013, 0     }, // – –
    [IDX(KC_B)]     = {'b'   , 'B'   , '#'   , 0     , 0x2014, 0     }, // —
    [IDX(KC_N)]     = {'.'   , ':'   , '|'   , 0x00A6, 0x2026, 0     }, // ¦ …
    [IDX(KC_M)]     = {'h'   , 'H'   , '!'   , 0x00AC, 0     , 0     }, // ¬
    [IDX(KC_COMM)]  = {'g'   , 'G'   , ';'   , D_CEDL, D_GREC, 0     },
    [IDX(KC_DOT)]   = {','   , ';'   , ':'   , ':'   , 0x00B7, 0x2022}, // · •
    [IDX(KC_SLSH)]  = {'k'   , 'K'   , '?'   , D_BREV, 0     , 0     },
    [IDX(KC_SPC)]   = {' '   , 0x202F, ' '   , 0x00A0, 0x2019, 0x2019}, // ’ ’
};
// clang-format on

#define NIV_1DK 4

// Caractère d'une touche. Seul endroit où nous nous écartons des dispositions.
static uint16_t car(uint8_t dispo, uint8_t idx, uint8_t niv) {
    if (dispo == DISPO_ERGOL) return pgm_read_word(&ergol[idx][niv]);
    if (niv >= NIV_1DK) return 0;
    // % n'a pas de touche sur deux fois six colonnes : il va sur AltGr+=,
    // et ≠ sur AltGr+Maj+=
    if (idx == IDX(BP_EQL) && niv == 2) return '%';
    if (idx == IDX(BP_EQL) && niv == 3) return 0x2260;
    // µ de « micro » : la touche morte grecque donne la lettre μ, un autre caractère
    if (idx == IDX(BP_G) && niv == 3) return 0x00B5;
    return pgm_read_word(&bepo[idx][niv]);
}

// ---------------------------------------------------------------------------
// 2. Les accents : touche morte + lettre = caractère
// ---------------------------------------------------------------------------

#include "mortes.h"

// Caractère obtenu, ou 0 si la touche morte d ne se combine pas avec base
static uint16_t composer(uint8_t d, uint16_t base) {
    const uint16_t fin = pgm_read_word(&paires_debut[d + 1]);
    for (uint16_t i = pgm_read_word(&paires_debut[d]); i < fin; i++) {
        if (pgm_read_word(&paires[i].base) == base) return pgm_read_word(&paires[i].cp);
    }
    return 0;
}

// Combinaisons que les touches mortes du PC savent faire, elles aussi

typedef struct { uint8_t dead; char base; uint16_t cp; } compose_t;
#define CMP(d, b, cp) {(d) - D_CIRC, b, cp}
static const compose_t PROGMEM compose[] = {
    CMP(D_CIRC,'a',0xE2), CMP(D_CIRC,'e',0xEA), CMP(D_CIRC,'i',0xEE), CMP(D_CIRC,'o',0xF4), CMP(D_CIRC,'u',0xFB),
    CMP(D_ACUT,'a',0xE1), CMP(D_ACUT,'e',0xE9), CMP(D_ACUT,'i',0xED), CMP(D_ACUT,'o',0xF3), CMP(D_ACUT,'u',0xFA), CMP(D_ACUT,'y',0xFD),
    CMP(D_GRAV,'a',0xE0), CMP(D_GRAV,'e',0xE8), CMP(D_GRAV,'i',0xEC), CMP(D_GRAV,'o',0xF2), CMP(D_GRAV,'u',0xF9),
    CMP(D_DIAE,'a',0xE4), CMP(D_DIAE,'e',0xEB), CMP(D_DIAE,'i',0xEF), CMP(D_DIAE,'o',0xF6), CMP(D_DIAE,'u',0xFC), CMP(D_DIAE,'y',0xFF),
    CMP(D_TILD,'a',0xE3), CMP(D_TILD,'n',0xF1), CMP(D_TILD,'o',0xF5),
};
#undef CMP

// ---------------------------------------------------------------------------
// 3. Les PC cibles : caractère -> touche(s) à envoyer
// ---------------------------------------------------------------------------

#define H_S 0x100 // avec Maj
#define H_G 0x200 // avec AltGr
#define H_D 0x400 // touche morte côté PC : suivie d'une espace pour l'obtenir seule

typedef struct { uint16_t cp; uint16_t key; } hostkey_t;

static const hostkey_t PROGMEM host_us[] = {
    {'1',KC_1},{'2',KC_2},{'3',KC_3},{'4',KC_4},{'5',KC_5},{'6',KC_6},{'7',KC_7},{'8',KC_8},{'9',KC_9},{'0',KC_0},
    {'!',H_S|KC_1},{'@',H_S|KC_2},{'#',H_S|KC_3},{'$',H_S|KC_4},{'%',H_S|KC_5},{'^',H_D|H_S|KC_6},
    {'&',H_S|KC_7},{'*',H_S|KC_8},{'(',H_S|KC_9},{')',H_S|KC_0},
    {'-',KC_MINS},{'_',H_S|KC_MINS},{'=',KC_EQL},{'+',H_S|KC_EQL},
    {'[',KC_LBRC},{'{',H_S|KC_LBRC},{']',KC_RBRC},{'}',H_S|KC_RBRC},{'\\',KC_BSLS},{'|',H_S|KC_BSLS},
    {';',KC_SCLN},{':',H_S|KC_SCLN},{'\'',H_D|KC_QUOT},{'"',H_D|H_S|KC_QUOT},{'`',H_D|KC_GRV},{'~',H_D|H_S|KC_GRV},
    {',',KC_COMM},{'<',H_S|KC_COMM},{'.',KC_DOT},{'>',H_S|KC_DOT},{'/',KC_SLSH},{'?',H_S|KC_SLSH},{' ',KC_SPC},
    {0xE9,H_G|KC_E},{0xC9,H_G|H_S|KC_E},{0xE7,H_G|KC_COMM},{0xC7,H_G|H_S|KC_COMM},   // é É ç Ç
    {0xE1,H_G|KC_A},{0xC1,H_G|H_S|KC_A},{0xED,H_G|KC_I},{0xCD,H_G|H_S|KC_I},         // á Á í Í
    {0xF3,H_G|KC_O},{0xD3,H_G|H_S|KC_O},{0xFA,H_G|KC_U},{0xDA,H_G|H_S|KC_U},         // ó Ó ú Ú
    {0xE4,H_G|KC_Q},{0xC4,H_G|H_S|KC_Q},{0xF6,H_G|KC_P},{0xD6,H_G|H_S|KC_P},         // ä Ä ö Ö
    {0xFC,H_G|KC_Y},{0xDC,H_G|H_S|KC_Y},{0xE5,H_G|KC_W},{0xC5,H_G|H_S|KC_W},         // ü Ü å Å
    {0xF1,H_G|KC_N},{0xD1,H_G|H_S|KC_N},{0xE6,H_G|KC_Z},{0xC6,H_G|H_S|KC_Z},         // ñ Ñ æ Æ
    {0xF8,H_G|KC_L},{0xD8,H_G|H_S|KC_L},{0xF0,H_G|KC_D},{0xD0,H_G|H_S|KC_D},         // ø Ø ð Ð
    {0xFE,H_G|KC_T},{0xDE,H_G|H_S|KC_T},{0xDF,H_G|KC_S},{0xA7,H_G|H_S|KC_S},         // þ Þ ß §
    {0xAB,H_G|KC_LBRC},{0xBB,H_G|KC_RBRC},{0x20AC,H_G|KC_5},{0xA4,H_G|KC_4},         // « » € ¤
    {0x2018,H_G|KC_9},{0x2019,H_G|KC_0},{0xA1,H_G|KC_1},{0xBF,H_G|KC_SLSH},          // ‘ ’ ¡ ¿
    {0xBC,H_G|KC_6},{0xBD,H_G|KC_7},{0xBE,H_G|KC_8},{0xD7,H_G|KC_EQL},{0xF7,H_G|H_S|KC_EQL}, // ¼ ½ ¾ × ÷
    {0xAE,H_G|KC_R},{0xA9,H_G|KC_C},{0xB5,H_G|KC_M},{0xB6,H_G|KC_SCLN},{0xB0,H_G|H_S|KC_SCLN}, // ® © µ ¶ °
    {0xAC,H_G|KC_BSLS},{0xA6,H_G|H_S|KC_BSLS},{0xB4,H_G|KC_QUOT},{0xA8,H_G|H_S|KC_QUOT}, // ¬ ¦ ´ ¨
};

static const hostkey_t PROGMEM host_fr[] = {
    {'1',H_S|KC_1},{'2',H_S|KC_2},{'3',H_S|KC_3},{'4',H_S|KC_4},{'5',H_S|KC_5},
    {'6',H_S|KC_6},{'7',H_S|KC_7},{'8',H_S|KC_8},{'9',H_S|KC_9},{'0',H_S|KC_0},
    {'&',KC_1},{'"',KC_3},{'\'',KC_4},{'(',KC_5},{'-',KC_6},{'_',KC_8},{')',KC_MINS},{'=',KC_EQL},{'+',H_S|KC_EQL},
    {'~',H_D|H_G|KC_2},{'#',H_G|KC_3},{'{',H_G|KC_4},{'[',H_G|KC_5},{'|',H_G|KC_6},{'`',H_D|H_G|KC_7},
    {'\\',H_G|KC_8},{'^',H_D|KC_LBRC},{'@',H_G|KC_0},{']',H_G|KC_MINS},{'}',H_G|KC_EQL},
    {'$',KC_RBRC},{'%',H_S|KC_QUOT},{'*',KC_NUHS},{'<',KC_NUBS},{'>',H_S|KC_NUBS},
    {',',KC_M},{'?',H_S|KC_M},{';',KC_COMM},{'.',H_S|KC_COMM},{':',KC_DOT},{'/',H_S|KC_DOT},{'!',KC_SLSH},{' ',KC_SPC},
    {0xE9,KC_2},{0xE8,KC_7},{0xE7,KC_9},{0xE0,KC_0},{0xF9,KC_QUOT},                  // é è ç à ù
    {0xB0,H_S|KC_MINS},{0xB5,H_S|KC_NUHS},{0xA7,H_S|KC_SLSH},{0xA4,H_G|KC_RBRC},     // ° µ § ¤
    {0x20AC,H_G|KC_E},{0xA8,H_D|H_S|KC_LBRC},                                        // € ¨
};

// Touches mortes du PC, dans l'ordre D_CIRC, D_ACUT, D_GRAV, D_DIAE, D_TILD (0 = absente)
static const uint16_t PROGMEM host_dead[3][5] = {
    {H_S|KC_6, KC_QUOT, KC_GRV, H_S|KC_QUOT, H_S|KC_GRV},
    {KC_LBRC,  0,       H_G|KC_7, H_S|KC_LBRC, H_G|KC_2},
    {BP_DCIR,  H_G|BP_EACU, H_G|BP_EGRV, H_G|BP_I, H_G|BP_N},
};

// Codes Alt 0128 à 0159 (page de code Windows-1252)
static const uint16_t PROGMEM cp1252_high[32] = {
    0x20AC,0,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,0x02C6,0x2030,0x0160,0x2039,0x0152,0,0x017D,0,
    0,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,0x02DC,0x2122,0x0161,0x203A,0x0153,0,0x017E,0x0178,
};
// clang-format on

// ---------------------------------------------------------------------------
// 4. Réglages mémorisés
// ---------------------------------------------------------------------------

#define CFG_MAGIC 0xBE900000UL
#define CFG_MASK 0xFFFFFE00UL

static bool     cfg_loaded = false;
static uint8_t  cfg_host   = BEPO_HOST_US;
static uint8_t  cfg_uni    = UNI_SANS; // comment envoyer ≠, ā, ₂...
static bool     cfg_aide   = true; // couleurs d'aide sur les LED
static bool     cfg_fiche  = false; // aide-mémoire permanent à l'écran
static uint8_t  cfg_decor  = DECOR_AURORE;
static uint8_t  cfg_dispo  = DISPO_BEPO;
static bool     altgr_down = false;
static bool     caps_on    = false;
static uint16_t dead       = 0;                          // touche morte en attente
static bool     apres_1dk  = false;                      // ★ vient d'être tapée ; peut suivre un accent
static uint8_t  held[LAST_KC - FIRST_KC + 1];            // touche -> code maintenu côté PC
static uint8_t  held_ch[0x80];                           // idem pour les codes CH_*

static uint16_t rep_cp    = 0; // caractère à répéter
static uint16_t rep_cle   = 0; // la touche qui répète
static uint32_t rep_heure = 0;

static void cfg_load(void) {
    if (cfg_loaded) return;
    cfg_loaded   = true;
    uint32_t raw = eeconfig_read_user();
    if ((raw & CFG_MASK) == CFG_MAGIC && (raw & 3) <= BEPO_HOST_BEPO) {
        cfg_host = raw & 3;
        cfg_uni = (raw >> 2 & 1) | (raw >> 7 & 2);
        if (cfg_uni >= UNI_NOMBRE) cfg_uni = UNI_SANS;
        cfg_aide = !(raw & 8);
        cfg_fiche = raw & 16;
        cfg_decor = (raw >> 5) & 3;
        cfg_dispo = (raw >> 7) & 1;
    }
}

static void cfg_save(void) {
    eeconfig_update_user(CFG_MAGIC | cfg_host | ((uint32_t)(cfg_uni & 1) << 2) | ((uint32_t)(cfg_uni >> 1) << 8) | (cfg_aide ? 0 : 8) | (cfg_fiche ? 16 : 0) | ((uint32_t)cfg_decor << 5) | ((uint32_t)cfg_dispo << 7));
}

bepo_host_t bepo_host_get(void) {
    cfg_load();
    return cfg_host;
}

static void tout_relacher(void) { // avant de changer de cible ou de disposition
    clear_keyboard();
    memset(held, 0, sizeof(held));
    memset(held_ch, 0, sizeof(held_ch));
    altgr_down = false;
    caps_on    = false;
    dead       = 0;
    apres_1dk  = false;
    rep_cp     = 0;
}

void bepo_host_set(bepo_host_t host) {
    cfg_load();
    tout_relacher();
    cfg_host = host;
    cfg_save();
}

// Chaque disposition a sa couche de base, de même numéro
void bepo_dispo_set(dispo_t dispo) {
    cfg_load();
    tout_relacher();
    cfg_dispo = dispo;
    cfg_save();
    default_layer_set((layer_state_t)1 << cfg_dispo);
}

void bepo_host_init(void) {
    cfg_load();
    default_layer_set((layer_state_t)1 << cfg_dispo);
}

bool bepo_wincompose_enabled(void) {
    cfg_load();
    return cfg_uni == UNI_WINCOMPOSE;
}

bool bepo_caps_enabled(void) {
    return caps_on;
}

// ---------------------------------------------------------------------------
// 5. Envoi vers le PC
// ---------------------------------------------------------------------------

static bool is_lower(uint16_t c) {
    return (c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7) || c == 0x153;
}

static uint16_t to_upper(uint16_t c) {
    if (c == 0xFF) return 0x178;                     // ÿ
    if (c == 0x161 || c == 0x17E || c == 0x153) return c - 1; // š ž œ
    return is_lower(c) ? c - 0x20 : c;
}

static void put_mods(uint8_t mods) {
    if (get_mods() == mods) return;
    set_mods(mods);
    send_keyboard_report();
    wait_ms(BEPO_HOST_DELAY);
}

static uint8_t mods_for(uint16_t key, uint8_t keep, uint8_t real) {
    uint8_t mods = keep;
    if (key & H_S) mods |= (real & MOD_MASK_SHIFT) ? (real & MOD_MASK_SHIFT) : MOD_BIT(KC_LSFT);
    if (key & H_G) mods |= MOD_BIT(KC_RALT);
    return mods;
}

static void tap_plain(uint8_t kc) {
    // Une touche encore enfoncée doit d'abord être relâchée pour être « refrappée »
    if (is_key_pressed(kc)) {
        unregister_code(kc);
        wait_ms(BEPO_HOST_DELAY);
    }
    register_code(kc);
    wait_ms(BEPO_HOST_DELAY);
    unregister_code(kc);
    wait_ms(BEPO_HOST_DELAY);
}

static void chord(uint16_t key, uint8_t keep, uint8_t real) {
    put_mods(mods_for(key, keep, real));
    tap_plain(key & 0xFF);
}

static uint16_t host_lookup(uint8_t host, uint16_t cp) {
    if (host == BEPO_HOST_BEPO) { // on relit le tableau du bépo à l'envers
        for (uint8_t niv = 0; niv < 4; niv++) {
            for (uint8_t i = 0; i < ARRAY_SIZE(bepo); i++) {
                if (pgm_read_word(&bepo[i][niv]) != cp) continue;
                return (i == IDX_NUBS ? KC_NUBS : FIRST_KC + i) | (niv & 1 ? H_S : 0) | (niv & 2 ? H_G : 0);
            }
        }
        return 0;
    }
    bool fr = host == BEPO_HOST_FR;
    if (cp < 0x80) {
        uint8_t low = cp | 0x20;
        if (low >= 'a' && low <= 'z') {
            uint16_t shift = (cp & 0x20) ? 0 : H_S;
            if (fr) {
                switch (low) {
                    case 'a': return shift | KC_Q;
                    case 'q': return shift | KC_A;
                    case 'z': return shift | KC_W;
                    case 'w': return shift | KC_Z;
                    case 'm': return shift | KC_SCLN;
                }
            }
            return shift | (KC_A + low - 'a');
        }
    }
    const hostkey_t *table = fr ? host_fr : host_us;
    uint8_t          count = fr ? ARRAY_SIZE(host_fr) : ARRAY_SIZE(host_us);
    for (uint8_t i = 0; i < count; i++) {
        if (pgm_read_word(&table[i].cp) == cp) return pgm_read_word(&table[i].key);
    }
    return 0;
}

// Accents obtenus par une touche morte du PC (^ puis e, ` puis a...)
static bool send_with_dead(uint16_t cp) {
    for (uint8_t i = 0; i < ARRAY_SIZE(compose); i++) {
        uint8_t  d     = pgm_read_byte(&compose[i].dead);
        uint16_t lower = pgm_read_word(&compose[i].cp);
        if (d >= 5 || (cp != lower && cp != to_upper(lower))) continue;
        uint16_t key = pgm_read_word(&host_dead[cfg_host][d]);
        if (!key) continue;
        char base = pgm_read_byte(&compose[i].base);
        chord(key, 0, 0);
        chord(host_lookup(cfg_host, cp == lower ? base : base - 0x20), 0, 0);
        return true;
    }
    return false;
}

// Alt+0xxx au pavé numérique : fonctionne sous Windows sans logiciel
static bool send_alt_code(uint16_t cp) {
    uint8_t code = 0;
    if (cp >= 0xA0 && cp <= 0xFF) {
        code = cp;
    } else {
        for (uint8_t i = 0; i < 32; i++) {
            if (pgm_read_word(&cp1252_high[i]) == cp) code = 0x80 + i;
        }
    }
    if (!code) return false;

    bool num_off = !host_keyboard_led_state().num_lock;
    put_mods(0);
    if (num_off) tap_plain(KC_NUM_LOCK);
    put_mods(MOD_BIT(KC_LALT));
    tap_plain(KC_KP_0);
    for (uint8_t div = 100; div; div /= 10) {
        uint8_t digit = (code / div) % 10;
        tap_plain(digit ? KC_KP_1 + digit - 1 : KC_KP_0);
    }
    put_mods(0);
    if (num_off) tap_plain(KC_NUM_LOCK);
    return true;
}

// Compose, u, code hexadécimal, Entrée : la séquence attendue par WinCompose
static void send_wincompose(uint16_t cp) {
    put_mods(0);
    tap_plain(BEPO_WINCOMPOSE_KEY);
    chord(host_lookup(cfg_host, 'u'), 0, 0);
    for (int8_t s = 12; s >= 0; s -= 4) {
        uint8_t n = (cp >> s) & 0xF;
        chord(host_lookup(cfg_host, n < 10 ? '0' + n : 'a' + n - 10), 0, 0);
    }
    put_mods(0);
    tap_plain(KC_ENTER);
}

// Alt maintenu, + du pavé, code hexadécimal : la saisie intégrée à Windows,
// à activer une fois dans le registre (voir LISEZMOI.md)
static void send_windows_hex(uint16_t cp) {
    const bool num_off = !host_keyboard_led_state().num_lock;
    put_mods(0);
    if (num_off) tap_plain(KC_NUM_LOCK);
    put_mods(MOD_BIT(KC_LALT));
    tap_plain(KC_KP_PLUS);
    for (int8_t s = 12; s >= 0; s -= 4) {
        const uint8_t n = (cp >> s) & 0xF;
        // Les lettres a-f : à leur place dans la disposition du PC
        tap_plain(n == 0 ? KC_KP_0 : n < 10 ? KC_KP_1 + n - 1 : host_lookup(cfg_host, 'a' + n - 10) & 0xFF);
    }
    put_mods(0);
    if (num_off) tap_plain(KC_NUM_LOCK);
}

// Envoie un caractère. Si la touche peut rester enfoncée (répétition
// automatique), renvoie son code et ne la relâche pas ; sinon renvoie 0.
static uint8_t envoyer_car(uint16_t cp, uint8_t keep, uint8_t real) {
    if (!cp) return 0;
    uint8_t  hold = 0;
    uint16_t key  = host_lookup(cfg_host, cp);

    if (key) {
        bool    alone = (key & H_D) && !keep;
        uint8_t mods  = mods_for(key, keep, real);
        if (!alone && mods == real) {
            hold = key & 0xFF;
            register_code(hold);
            return hold;
        }
        chord(key, keep, real);
        if (alone) chord(KC_SPC, 0, 0);
    } else if (keep) {
        // Ctrl/Alt/Win + caractère absent du PC : rien à envoyer
    } else if (send_with_dead(cp) || send_alt_code(cp)) {
        // fait
    } else if (cfg_uni == UNI_WINCOMPOSE) {
        send_wincompose(cp);
    } else if (cfg_uni == UNI_WINDOWS) {
        send_windows_hex(cp);
    } else if (cp == 0x202F) {
        send_alt_code(0xA0); // à défaut, l'espace insécable normale
    } else if (cp == 0x2011) {
        return envoyer_car('-', 0, real); // à défaut, le tiret normal
    }
    put_mods(real);
    return hold;
}

// ---------------------------------------------------------------------------
// 6. Traitement des touches
// ---------------------------------------------------------------------------

// Rang d'une touche dans les tableaux ; 0xFF si ce n'est pas une touche de caractère
static uint8_t idx_de(uint8_t kc) {
    if (kc == KC_NUBS) return IDX_NUBS;
    if (kc == KC_NUHS) return IDX(KC_BSLS);
    if (kc < FIRST_KC || kc > LAST_KC || (kc >= KC_ENTER && kc <= KC_TAB)) return 0xFF;
    return IDX(kc);
}

static bool caps_applies(uint8_t dispo, uint8_t idx, uint8_t niv) {
    const uint16_t shft = car(dispo, idx, niv + 1);
    return is_lower(car(dispo, idx, niv)) || (shft >= '0' && shft <= '9');
}

static void press_dead_then(uint16_t cp, uint8_t real) {
    const uint8_t  d     = dead - D_CIRC;
    const uint16_t alone = pgm_read_word(&dead_alone[d]);
    dead                 = 0;

    if (cp == ' ' && cfg_dispo == DISPO_ERGOL) {
        unregister_code(envoyer_car(pgm_read_word(&dead_espace[d]), 0, real));
        return;
    }
    if (cp == ' ' || cp == D_CIRC + d) { // morte + espace, ou deux fois la même
        unregister_code(envoyer_car(alone, 0, real));
        return;
    }
    const uint16_t compose_ = IS_DEAD(cp) ? 0 : composer(d, cp);
    if (compose_) {
        unregister_code(envoyer_car(compose_, 0, real));
        return;
    }
    // Pas de combinaison : le signe seul, puis le caractère
    unregister_code(envoyer_car(alone, 0, real));
    if (IS_DEAD(cp)) {
        dead = cp;
    } else {
        unregister_code(envoyer_car(cp, 0, real));
    }
}

static uint8_t expand_mods(uint8_t mods5) {
    return (mods5 & 0x10) ? (mods5 & 0xF) << 4 : (mods5 & 0xF);
}

// Ctrl/Alt/Win + chiffre : même touche physique partout, sans Maj ajouté
static void raccourci_chiffre(char digit, uint8_t keep, uint8_t real) {
    put_mods(keep);
    tap_plain(digit == '0' ? KC_0 : KC_1 + digit - '1');
    put_mods(real);
}

// Répétition : le PC répète seul une touche maintenue, mais pas un caractère
// obtenu par une combinaison ( = sous AltGr, é, œ...). On s'en charge.

static uint8_t envoyer_et_tenir(uint16_t cp, uint8_t keep, uint8_t real, uint16_t cle) {
    const uint8_t tenu = envoyer_car(cp, keep, real);
    if (!tenu && !keep) {
        rep_cp    = cp;
        rep_cle   = cle;
        rep_heure = timer_read32() + BEPO_REP_DELAI;
    }
    return tenu;
}

void bepo_host_tache(void) {
    if (!rep_cp || !timer_expired32(timer_read32(), rep_heure)) return;
    unregister_code(envoyer_car(rep_cp, 0, get_mods()));
    rep_heure = timer_read32() + BEPO_REP_PERIODE;
}

static bool est_chiffre(uint16_t c) {
    return c >= '0' && c <= '9';
}

// Modificateurs tenus ou « collants » au moment de la frappe ; consomme ces derniers
static uint8_t lire_mods(void) {
    uint8_t want = get_mods() | get_weak_mods();
#ifndef NO_ACTION_ONESHOT
    want |= get_oneshot_mods();
    clear_oneshot_mods();
#endif
    clear_weak_mods();
    return want;
}

#define MODS_RACCOURCI (MOD_MASK_CTRL | MOD_BIT(KC_LALT) | MOD_MASK_GUI)

uint16_t bepo_code_caractere(uint16_t keycode) {
    switch (keycode) {
        case CH_EURO: return 0x20AC;
        case CH_ECIR: return 0xEA;
        case CH_PERM: return 0x2030; // ‰
        case CH_PRIM: return 0x2032; // ′
        case CH_DPRM: return 0x2033; // ″
        case CH_DEG: return 0xB0;    // °
        default: return keycode - CH_BASE;
    }
}

// Codes CH_* et CT_* : un caractère précis, quelle que soit la disposition
static bool process_caractere(uint16_t keycode, bool pressed) {
    if (IS_CT(keycode)) {
        if (!pressed) return false;
        const uint8_t real = get_mods(), want = lire_mods();
        const char    l    = 'a' + keycode - CT_BASE;
        unregister_code(envoyer_car(want & MOD_MASK_SHIFT ? l - 0x20 : l, (want & MODS_RACCOURCI) | MOD_BIT(KC_LCTL), real));
        return false;
    }
    const uint8_t fente = keycode - CH_BASE;
    if (!pressed) {
        if (rep_cle == keycode) rep_cp = 0;
        if (held_ch[fente]) unregister_code(held_ch[fente]);
        held_ch[fente] = 0;
        return false;
    }
    uint16_t       cp   = bepo_code_caractere(keycode);
    const uint8_t  real = get_mods(), want = lire_mods(), keep = want & MODS_RACCOURCI;
    apres_1dk           = false;
    if (cp == 0xEA && (want & MOD_MASK_SHIFT)) cp = 0xCA; // Ê
    if (keep && est_chiffre(cp)) raccourci_chiffre(cp, keep, real);
    else if (dead && !keep) press_dead_then(cp, real);
    else held_ch[fente] = envoyer_et_tenir(cp, keep, real, keycode);
    return false;
}

#ifndef NO_ACTION_ONESHOT
// Maj du pouce, quand elle est tapée et non maintenue :
// - un second appui l'annule ;
// - elle ne change pas l'espace. Une espace insécable tapée par accident ne se
//   voit pas et casse du code : pour l'écrire, il faut maintenir Maj.
// Faux : la touche est déjà traitée.
static bool maj_tapee(uint16_t keycode, keyrecord_t *record) {
    static bool annulee  = false;
    const bool  pressed  = record->event.pressed;
    const bool  attendue = get_oneshot_mods() & MOD_MASK_SHIFT;
    if (keycode == OSM(MOD_LSFT)) {
        if (!pressed) {
            const bool a = annulee;
            annulee      = false;
            return !a;
        }
        if (!record->tap.count) return true; // maintenue
        if (attendue) {
            clear_oneshot_mods();
            annulee = true;
            return false;
        }
        record->tap.count = 1; // troisième appui rapide : Maj est de nouveau active
    } else if (pressed && attendue && (keycode == KC_SPC || ((IS_QK_LAYER_TAP(keycode) || IS_QK_MOD_TAP(keycode)) && (keycode & 0xFF) == KC_SPC && record->tap.count))) {
        del_oneshot_mods(MOD_MASK_SHIFT);
    }
    return true;
}
#endif

bool process_record_bepo_host(uint16_t keycode, keyrecord_t *record) {
    const bool pressed = record->event.pressed;
    cfg_load();
    if (pressed) rep_cp = 0; // toute autre touche arrête la répétition
#ifndef NO_ACTION_ONESHOT
    if (!maj_tapee(keycode, record)) return false;
#endif

    switch (keycode) {
        case BH_US:
        case BH_FR:
        case BH_OS:
            if (pressed) bepo_host_set(keycode - BH_US);
            return false;
        case BH_BEPO:
        case BH_ERGOL:
            if (pressed) bepo_dispo_set(keycode - BH_BEPO);
            return false;
        case BH_WINC:
        case BH_AIDE:
        case BH_FICHE:
        case BH_DECOR:
            if (!pressed) return false;
            if (keycode == BH_WINC) cfg_uni = (cfg_uni + 1) % UNI_NOMBRE;
            if (keycode == BH_AIDE) cfg_aide = !cfg_aide;
            if (keycode == BH_FICHE) cfg_fiche = !cfg_fiche;
            if (keycode == BH_DECOR) cfg_decor = (cfg_decor + 1) % DECOR_NOMBRE;
            cfg_save();
            return false;
    }
    if (IS_CT(keycode) || IS_CH(keycode)) return process_caractere(keycode, pressed);

    if (cfg_host == BEPO_HOST_BEPO && cfg_dispo == DISPO_BEPO) {
        // Le PC connaît le bépo, sauf nos trois écarts (voir car()) : AltGr+=,
        // AltGr+Maj+= et AltGr+Maj+G
        const uint8_t real = get_mods(), tous = real | get_oneshot_mods();
        const bool    maj  = tous & MOD_MASK_SHIFT;
        if (pressed && (tous & MOD_BIT(KC_RALT)) && (keycode == BP_EQL || (keycode == BP_G && maj))) {
            clear_oneshot_mods();
            unregister_code(envoyer_car(car(DISPO_BEPO, IDX(keycode), maj ? 3 : 2), 0, real));
            return false;
        }
        return true;
    }

    // Retrouver la touche derrière MT(), LT(), S(), ALGR(), C()...
    uint8_t extra = 0;
    uint8_t kc;
    if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
        if (!record->tap.count) return true; // maintien : modificateur ou couche
        kc = keycode & 0xFF;
    } else if (IS_QK_MODS(keycode)) {
        extra = expand_mods(QK_MODS_GET_MODS(keycode));
        kc    = keycode & 0xFF;
    } else if (keycode <= 0xFF) {
        kc = keycode;
    } else {
        return true;
    }

    if (kc == KC_RALT) {
        altgr_down = pressed;
        return false;
    }
    if (kc == KC_CAPS) {
        if (pressed) caps_on = !caps_on;
        return false;
    }

    const uint8_t idx = idx_de(kc);
    if (idx == 0xFF) {
        // Entrée, flèches, F1... : inchangées
        if (pressed && (dead || apres_1dk) && !IS_MODIFIER_KEYCODE(kc)) {
            dead      = 0;
            apres_1dk = false;
            if (kc == KC_BSPC || kc == KC_ESC) return false; // annule l'accent
        }
        return true;
    }

    if (!pressed) {
        if (rep_cle == idx) rep_cp = 0;
        if (held[idx]) {
            unregister_code(held[idx]);
            held[idx] = 0;
        }
        return false;
    }

    const uint8_t real  = get_mods();
    const uint8_t want  = lire_mods() | extra;
    const bool    shift = want & MOD_MASK_SHIFT;
    const uint8_t altgr = (altgr_down || (want & MOD_BIT(KC_RALT))) ? 2 : 0;
    const uint8_t keep  = want & MODS_RACCOURCI;

    if (keep && !altgr) {
        const uint16_t seul = car(cfg_dispo, idx, 0), maj = car(cfg_dispo, idx, 1);
        if (est_chiffre(seul)) { // Ergo-L : chiffres en accès direct
            raccourci_chiffre(seul, keep | (want & MOD_MASK_SHIFT), real);
            return false;
        }
        // Bépo : Ctrl avec + - / * garde le signe (zoom, commentaire...), les
        // autres touches du haut, et Win+..., donnent le chiffre.
        const bool signe = seul == '+' || seul == '-' || seul == '/' || seul == '*';
        if (est_chiffre(maj) && (shift || (keep & MOD_MASK_GUI) || !signe)) {
            raccourci_chiffre(maj, keep, real);
            return false;
        }
    }

    // Après ★, Ergo-L a deux niveaux de plus. Une touche qui n'y a rien
    // donne simplement son caractère.
    uint8_t niv = altgr;
    if (apres_1dk) {
        apres_1dk = false;
        if (!altgr && !keep && (car(cfg_dispo, idx, NIV_1DK) || car(cfg_dispo, idx, NIV_1DK + 1))) niv = NIV_1DK;
    }
    bool level2 = shift;
    if (caps_on && !keep && caps_applies(cfg_dispo, idx, niv)) level2 = !level2;
    uint16_t cp = car(cfg_dispo, idx, niv + level2);
    if (keep && (cp == 0xA0 || cp == 0x202F)) cp = ' '; // Ctrl+Maj+Espace
    if (!cp) return false;

    if (keep) {
        dead = 0;
        if (cp >= 0x80) return false; // pas de raccourci sur é, « ... ni sur une touche morte
        // Le Maj des raccourcis (Ctrl+Maj+T) est conservé ; pour un signe comme
        // « ; », il a déjà servi à choisir le caractère.
        uint8_t k = keep;
        if (cp == ' ') k |= want & MOD_MASK_SHIFT;
        held[idx] = envoyer_car(cp, k, real);
    } else if (cp == D_1DK) {
        apres_1dk = true; // un accent déjà en attente le reste : ¯ ★ z = ǣ
    } else if (dead) {
        press_dead_then(cp, real);
    } else if (IS_DEAD(cp)) {
        dead = cp;
    } else {
        held[idx] = envoyer_et_tenir(cp, 0, real, idx);
    }
    return false;
}

// ---------------------------------------------------------------------------
// 7. Ce que les LED et les écrans ont besoin de savoir
// ---------------------------------------------------------------------------

void bepo_etat_lire(bepo_etat_t *e) {
    cfg_load();
    memset(e, 0, sizeof(*e)); // comparé octet par octet ensuite
    uint8_t mods = get_mods();
#ifndef NO_ACTION_ONESHOT
    mods |= get_oneshot_mods();
#endif
    e->host  = cfg_host;
    e->uni   = cfg_uni;
    e->aide  = cfg_aide;
    e->fiche = cfg_fiche;
    e->decor = cfg_decor;
    e->dispo = cfg_dispo;
    e->caps  = cfg_host == BEPO_HOST_BEPO ? host_keyboard_led_state().caps_lock : caps_on;
    e->altgr = altgr_down || (mods & MOD_BIT(KC_RALT));
    e->morte = apres_1dk ? MORTE_1DK : dead ? dead - D_CIRC + 1 : 0;
    e->mods  = mods;
}

// Le PC peut-il recevoir ce caractère avec les réglages actuels ?
static bool atteignable(const bepo_etat_t *e, uint16_t cp) {
    if (e->uni != UNI_SANS || (cp >= 0xA0 && cp < 0x100)) return true;
    if (cp == 0x202F || cp == 0x2011) return true; // ces deux-là ont un repli
    for (uint8_t i = 0; i < 32; i++) {
        if (pgm_read_word(&cp1252_high[i]) == cp) return true;
    }
    return host_lookup(e->host, cp);
}

// Caractère qu'une touche donnerait maintenant. 0 si ce n'est pas un caractère.
uint16_t bepo_caractere(uint8_t kc, uint8_t extra, const bepo_etat_t *e, bepo_genre_t *genre) {
    *genre            = BG_AUCUN;
    const uint8_t idx = idx_de(kc);
    if (idx == 0xFF) return 0;

    const uint8_t want  = e->mods | extra;
    const uint8_t altgr = (e->altgr || (extra & MOD_BIT(KC_RALT))) ? 2 : 0;
    const bool    un_dk = e->morte == MORTE_1DK && !altgr && (car(e->dispo, idx, NIV_1DK) || car(e->dispo, idx, NIV_1DK + 1));
    const uint8_t niv   = un_dk ? NIV_1DK : altgr;
    bool          level2 = want & MOD_MASK_SHIFT;
    if (e->caps && caps_applies(e->dispo, idx, niv)) level2 = !level2;
    uint16_t cp = car(e->dispo, idx, niv + level2);
    if (!cp) {
        *genre = BG_VIDE;
        return 0;
    }
    if (cp == D_1DK) {
        *genre = BG_MORTE;
        return 0x2605; // ★
    }

    if (e->morte && e->morte != MORTE_1DK && !IS_DEAD(cp)) {
        const uint16_t result = composer(e->morte - 1, cp);
        if (result) {
            *genre = atteignable(e, result) ? BG_ACCENT : BG_RARE;
            return result;
        }
    }
    if (IS_DEAD(cp)) {
        *genre = un_dk ? BG_ACCENT : BG_MORTE;
        return cp == D_CORN ? ',' : cp == D_CROC ? '?' : cp == D_GREC ? 0x3B1 : pgm_read_word(&dead_alone[cp - D_CIRC]);
    }
    *genre = !atteignable(e, cp) ? BG_RARE : un_dk ? BG_ACCENT : BG_NORMAL;
    return cp;
}

uint16_t bepo_signe_mort(const bepo_etat_t *e) {
    if (!e->morte) return 0;
    if (e->morte - 1 == D_CORN - D_CIRC) return ','; // signes combinants : pas de dessin propre
    if (e->morte - 1 == D_CROC - D_CIRC) return '?';
    return e->morte == MORTE_1DK ? 0x2605 : pgm_read_word(&dead_alone[e->morte - 1]);
}
