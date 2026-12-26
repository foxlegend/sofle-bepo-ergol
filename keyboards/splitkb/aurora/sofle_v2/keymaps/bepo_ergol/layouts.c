// SPDX-License-Identifier: GPL-2.0-or-later
#include "layouts.h"

#include QMK_KEYBOARD_H
#include "keymap_bepo.h"

#define FIRST_CHARACTER_KEY KC_A
#define LAST_CHARACTER_KEY KC_SLSH
#define INDEX(keycode) ((keycode) - FIRST_CHARACTER_KEY)

/** The "<>" key of ISO keyboards lies outside the range above: it borrows the unused Enter rank. */
#define EXTRA_KEY_INDEX INDEX(KC_ENTER)

_Static_assert(INDEX(LAST_CHARACTER_KEY) + 1 == KEY_INDEX_COUNT, "KEY_INDEX_COUNT must cover every character key");

// clang-format off

/** Bépo 1.0. Columns: plain, Shift, AltGr, AltGr+Shift. */
static const character_t bepo[KEY_INDEX_COUNT][BEPO_LEVEL_COUNT] = {
    [INDEX(BP_DLR)]     = {u'$' , u'#' , u'–' , u'¶'},
    [INDEX(BP_DQUO)]    = {u'"' , u'1' , u'—' , u'„'},
    [INDEX(BP_LDAQ)]    = {u'«' , u'2' , u'<' , u'“'},
    [INDEX(BP_RDAQ)]    = {u'»' , u'3' , u'>' , u'”'},
    [INDEX(BP_LPRN)]    = {u'(' , u'4' , u'[' , u'≤'},
    [INDEX(BP_RPRN)]    = {u')' , u'5' , u']' , u'≥'},
    [INDEX(BP_AT)]      = {u'@' , u'6' , u'^' , 0},
    [INDEX(BP_PLUS)]    = {u'+' , u'7' , u'±' , u'¬'},
    [INDEX(BP_MINS)]    = {u'-' , u'8' , u'−' , u'¼'},
    [INDEX(BP_SLSH)]    = {u'/' , u'9' , u'÷' , u'½'},
    [INDEX(BP_ASTR)]    = {u'*' , u'0' , u'×' , u'¾'},
    [INDEX(BP_EQL)]     = {u'=' , u'°' , u'≠' , u'′'},
    [INDEX(BP_PERC)]    = {u'%' , u'`' , u'‰' , u'″'},

    [INDEX(BP_B)]       = {u'b' , u'B' , u'|' , u'¦'},
    [INDEX(BP_EACU)]    = {u'é' , u'É' , DEAD_ACUTE, DEAD_DOUBLE_ACUTE},
    [INDEX(BP_P)]       = {u'p' , u'P' , u'&' , u'§'},
    [INDEX(BP_O)]       = {u'o' , u'O' , u'œ' , u'Œ'},
    [INDEX(BP_EGRV)]    = {u'è' , u'È' , DEAD_GRAVE, u'`'},
    [INDEX(BP_DCIR)]    = {DEAD_CIRCUMFLEX, u'!' , u'¡' , 0},
    [INDEX(BP_V)]       = {u'v' , u'V' , DEAD_CARON, 0},
    [INDEX(BP_D)]       = {u'd' , u'D' , u'ð' , u'Ð'},
    [INDEX(BP_L)]       = {u'l' , u'L' , DEAD_STROKE, 0},
    [INDEX(BP_J)]       = {u'j' , u'J' , u'ĳ' , u'Ĳ'},
    [INDEX(BP_Z)]       = {u'z' , u'Z' , u'ə' , u'Ə'},
    [INDEX(BP_W)]       = {u'w' , u'W' , DEAD_BREVE, 0},

    [INDEX(BP_A)]       = {u'a' , u'A' , u'æ' , u'Æ'},
    [INDEX(BP_U)]       = {u'u' , u'U' , u'ù' , u'Ù'},
    [INDEX(BP_I)]       = {u'i' , u'I' , DEAD_DIAERESIS, DEAD_DOT_ABOVE},
    [INDEX(BP_E)]       = {u'e' , u'E' , u'€' , DEAD_CURRENCY},
    [INDEX(BP_COMM)]    = {u',' , u';' , u'’' , DEAD_HORN},
    [INDEX(BP_C)]       = {u'c' , u'C' , u'©' , u'ſ'},
    [INDEX(BP_T)]       = {u't' , u'T' , u'þ' , u'Þ'},
    [INDEX(BP_S)]       = {u's' , u'S' , u'ß' , u'ẞ'},
    [INDEX(BP_R)]       = {u'r' , u'R' , u'®' , u'™'},
    [INDEX(BP_N)]       = {u'n' , u'N' , DEAD_TILDE, 0},
    [INDEX(BP_M)]       = {u'm' , u'M' , DEAD_MACRON, u'º'},
    [INDEX(BP_CCED)]    = {u'ç' , u'Ç' , DEAD_CEDILLA, DEAD_COMMA_BELOW},

    [EXTRA_KEY_INDEX]   = {u'ê' , u'Ê' , u'/' , 0},
    [INDEX(BP_AGRV)]    = {u'à' , u'À' , u'\\', 0},
    [INDEX(BP_Y)]       = {u'y' , u'Y' , u'{' , u'‘'},
    [INDEX(BP_X)]       = {u'x' , u'X' , u'}' , u'’'},
    [INDEX(BP_DOT)]     = {u'.' , u':' , u'…' , u'·'},
    [INDEX(BP_K)]       = {u'k' , u'K' , u'~' , 0},
    [INDEX(BP_QUOT)]    = {u'\'', u'?' , u'¿' , DEAD_HOOK},
    [INDEX(BP_Q)]       = {u'q' , u'Q' , DEAD_RING, DEAD_DOT_BELOW},
    [INDEX(BP_G)]       = {u'g' , u'G' , DEAD_GREEK, 0},
    [INDEX(BP_H)]       = {u'h' , u'H' , u'†' , u'‡'},
    [INDEX(BP_F)]       = {u'f' , u'F' , DEAD_OGONEK, u'ª'},
    [INDEX(KC_SPC)]     = {u' ' , NO_BREAK_SPACE, u'_' , NARROW_NO_BREAK_SPACE},
};

/**
 * Ergo-L 1.0, from https://ergol.org (WTFPL). Keys are named after their QWERTY position.
 * Columns: plain, Shift, AltGr, AltGr+Shift, after star, after star with Shift.
 */
static const character_t ergol[KEY_INDEX_COUNT][LEVEL_COUNT] = {
    [INDEX(KC_GRV)]     = {u'`' , u'~' , 0    , 0    , 0    , 0},
    [INDEX(KC_1)]       = {u'1' , u'€' , u'₁' , u'¹' , u'„' , u'‚'},
    [INDEX(KC_2)]       = {u'2' , u'«' , u'₂' , u'²' , u'“' , u'‘'},
    [INDEX(KC_3)]       = {u'3' , u'»' , u'₃' , u'³' , u'”' , u'’'},
    [INDEX(KC_4)]       = {u'4' , u'$' , u'₄' , u'⁴' , u'¢' , 0},
    [INDEX(KC_5)]       = {u'5' , u'%' , u'₅' , u'⁵' , u'‰' , 0},
    [INDEX(KC_6)]       = {u'6' , u'^' , u'₆' , u'⁶' , 0    , 0},
    [INDEX(KC_7)]       = {u'7' , u'&' , u'₇' , u'⁷' , 0    , 0},
    [INDEX(KC_8)]       = {u'8' , u'*' , u'₈' , u'⁸' , u'§' , 0},
    [INDEX(KC_9)]       = {u'9' , u'#' , u'₉' , u'⁹' , u'¶' , 0},
    [INDEX(KC_0)]       = {u'0' , u'@' , u'₀' , u'⁰' , u'°' , 0},
    [INDEX(KC_MINS)]    = {u'/' , u'_' , 0    , 0    , u'÷' , u'–'},
    [INDEX(KC_EQL)]     = {u'=' , u'+' , 0    , 0    , u'≠' , u'±'},
    [INDEX(KC_Q)]       = {u'q' , u'Q' , u'^' , DEAD_CIRCUMFLEX, u'â' , u'Â'},
    [INDEX(KC_W)]       = {u'c' , u'C' , u'<' , u'≤' , u'ç' , u'Ç'},
    [INDEX(KC_E)]       = {u'o' , u'O' , u'>' , u'≥' , u'œ' , u'Œ'},
    [INDEX(KC_R)]       = {u'p' , u'P' , u'$' , DEAD_CURRENCY, u'ô' , u'Ô'},
    [INDEX(KC_T)]       = {u'w' , u'W' , u'%' , u'‰' , 0    , 0},
    [INDEX(KC_Y)]       = {u'j' , u'J' , u'@' , DEAD_RING, 0    , 0},
    [INDEX(KC_U)]       = {u'm' , u'M' , u'&' , 0    , u'µ' , 0},
    [INDEX(KC_I)]       = {u'd' , u'D' , u'*' , u'×' , u'_' , u'_'},
    [INDEX(KC_O)]       = {DEAD_STAR, u'!' , u'\'', DEAD_ACUTE, DEAD_DIAERESIS, u'¡'},
    [INDEX(KC_P)]       = {u'y' , u'Y' , u'`' , DEAD_GRAVE, u'û' , u'Û'},
    [INDEX(KC_LBRC)]    = {u'[' , u'{' , 0    , 0    , 0    , 0},
    [INDEX(KC_RBRC)]    = {u']' , u'}' , 0    , 0    , 0    , 0},
    [INDEX(KC_A)]       = {u'a' , u'A' , u'{' , DEAD_CARON, u'à' , u'À'},
    [INDEX(KC_S)]       = {u's' , u'S' , u'(' , 0    , u'é' , u'É'},
    [INDEX(KC_D)]       = {u'e' , u'E' , u')' , 0    , u'è' , u'È'},
    [INDEX(KC_F)]       = {u'n' , u'N' , u'}' , DEAD_DOT_ABOVE, u'ê' , u'Ê'},
    [INDEX(KC_G)]       = {u'f' , u'F' , u'=' , u'≠' , u'ñ' , u'Ñ'},
    [INDEX(KC_H)]       = {u'l' , u'L' , u'\\', DEAD_STROKE, u'(' , 0},
    [INDEX(KC_J)]       = {u'r' , u'R' , u'+' , u'±' , u')' , 0},
    [INDEX(KC_K)]       = {u't' , u'T' , u'-' , DEAD_MACRON, u'î' , u'Î'},
    [INDEX(KC_L)]       = {u'i' , u'I' , u'/' , u'÷' , u'ï' , u'Ï'},
    [INDEX(KC_SCLN)]    = {u'u' , u'U' , u'"' , DEAD_DOUBLE_ACUTE, u'ù' , u'Ù'},
    [INDEX(KC_QUOT)]    = {u'\'', u'"' , 0    , 0    , 0    , 0},
    [INDEX(KC_BSLS)]    = {u'\\', u'|' , 0    , 0    , 0    , 0},
    [EXTRA_KEY_INDEX]   = {u'<' , u'>' , 0    , 0    , 0    , 0},
    [INDEX(KC_Z)]       = {u'z' , u'Z' , u'~' , DEAD_TILDE, u'æ' , u'Æ'},
    [INDEX(KC_X)]       = {u'x' , u'X' , u'[' , DEAD_COMMA_BELOW, u'ß' , u'ẞ'},
    [INDEX(KC_C)]       = {u'-' , u'?' , u']' , DEAD_OGONEK, NO_BREAK_HYPHEN, u'¿'},
    [INDEX(KC_V)]       = {u'v' , u'V' , u'_' , u'–' , u'–' , 0},
    [INDEX(KC_B)]       = {u'b' , u'B' , u'#' , 0    , u'—' , 0},
    [INDEX(KC_N)]       = {u'.' , u':' , u'|' , u'¦' , u'…' , 0},
    [INDEX(KC_M)]       = {u'h' , u'H' , u'!' , u'¬' , 0    , 0},
    [INDEX(KC_COMM)]    = {u'g' , u'G' , u';' , DEAD_CEDILLA, DEAD_GREEK, 0},
    [INDEX(KC_DOT)]     = {u',' , u';' , u':' , u':' , u'·' , u'•'},
    [INDEX(KC_SLSH)]    = {u'k' , u'K' , u'?' , DEAD_BREVE, 0    , 0},
    [INDEX(KC_SPC)]     = {u' ' , NARROW_NO_BREAK_SPACE, u' ' , NO_BREAK_SPACE, u'’' , u'’'},
};

/** A place where a version of a layout differs from another. */
typedef struct {
    key_index_t key;
    uint8_t     level;
    character_t character;
} layout_change_t;

/**
 * What bépo 1.1 changed. NO_CHARACTER hides what is gone, and what Windows 11 and the drivers of
 * bepo.fr do not put at the same place.
 */
static const layout_change_t bepo_1_1_changes[] = {
    {INDEX(BP_QUOT), LEVEL_PLAIN, u'’'},      {INDEX(BP_QUOT), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_COMM), LEVEL_ALTGR, u'\''},     {INDEX(BP_COMM), LEVEL_ALTGR_SHIFT, DEAD_COMMA_BELOW},
    {INDEX(KC_SPC), LEVEL_SHIFT, NARROW_NO_BREAK_SPACE}, {INDEX(KC_SPC), LEVEL_ALTGR_SHIFT, NO_BREAK_SPACE},
    {INDEX(BP_C), LEVEL_ALTGR, DEAD_CEDILLA}, {INDEX(BP_C), LEVEL_ALTGR_SHIFT, u'©'},
    {INDEX(BP_T), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_T), LEVEL_ALTGR_SHIFT, u'™'},
    {INDEX(BP_S), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_S), LEVEL_ALTGR_SHIFT, u'ſ'},
    {INDEX(BP_R), LEVEL_ALTGR, DEAD_BREVE},   {INDEX(BP_R), LEVEL_ALTGR_SHIFT, u'®'},
    {INDEX(BP_G), LEVEL_ALTGR_SHIFT, u'†'}, {INDEX(BP_PLUS), LEVEL_ALTGR_SHIFT, NO_CHARACTER},   {INDEX(BP_H), LEVEL_ALTGR, DEAD_DOT_BELOW},
    {INDEX(BP_L), LEVEL_ALTGR_SHIFT, u'£'},   {INDEX(BP_K), LEVEL_ALTGR_SHIFT, NO_BREAK_HYPHEN},
    {INDEX(BP_LPRN), LEVEL_ALTGR_SHIFT, NO_CHARACTER}, {INDEX(BP_RPRN), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_B), LEVEL_ALTGR_SHIFT, NO_CHARACTER},    {INDEX(BP_EACU), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_D), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_D), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_J), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_J), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_Z), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_Z), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_W), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_M), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_CCED), LEVEL_ALTGR, NO_CHARACTER}, {INDEX(BP_CCED), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
    {INDEX(BP_Q), LEVEL_ALTGR_SHIFT, NO_CHARACTER}, {INDEX(BP_F), LEVEL_ALTGR_SHIFT, NO_CHARACTER},
};

// clang-format on

key_index_t key_index(uint8_t keycode) {
    if (keycode == KC_NUBS) return EXTRA_KEY_INDEX;
    if (keycode == KC_NUHS) return INDEX(KC_BSLS); // same key, ISO name

    const bool in_range     = keycode >= FIRST_CHARACTER_KEY && keycode <= LAST_CHARACTER_KEY;
    const bool prints_blank = keycode >= KC_ENTER && keycode <= KC_TAB;
    return in_range && !prints_blank ? INDEX(keycode) : NOT_A_CHARACTER_KEY;
}

/**
 * The three places where this keyboard departs from standard bépo, or NO_CHARACTER elsewhere.
 *
 * Two halves of six columns have no room for the % key: % moves to AltGr+=, which pushes
 * "not equal" to AltGr+Shift+=. And since the Greek dead key gives the letter mu, the distinct
 * "micro" sign gets a place of its own.
 */
static character_t bepo_departure(key_index_t key, uint8_t level) {
    if (key == INDEX(BP_EQL) && level == LEVEL_ALTGR) return u'%';
    if (key == INDEX(BP_EQL) && level == LEVEL_ALTGR_SHIFT) return u'≠';
    if (key == INDEX(BP_G) && level == LEVEL_ALTGR_SHIFT) return u'µ';
    return NO_CHARACTER;
}

character_t layout_character(typing_layout_t layout, key_index_t key, uint8_t level) {
    if (layout == LAYOUT_ERGOL) return ergol[key][level];
    if (level >= BEPO_LEVEL_COUNT) return NO_CHARACTER;

    const character_t departure = bepo_departure(key, level);
    return departure ? departure : bepo[key][level];
}

uint8_t layout_level(typing_layout_t layout, key_index_t key, bool altgr, bool after_star) {
    if (altgr) return LEVEL_ALTGR;
    const bool has_star_level = layout_character(layout, key, LEVEL_STAR) || layout_character(layout, key, LEVEL_STAR_SHIFT);
    return after_star && has_star_level ? LEVEL_STAR : LEVEL_PLAIN;
}

bool layout_caps_lock_affects(typing_layout_t layout, key_index_t key, uint8_t level) {
    return is_lower_case(layout_character(layout, key, level)) || is_digit(layout_character(layout, key, level + 1));
}

/** Returns what bépo 1.1 has at a place. */
static character_t bepo_1_1_character(key_index_t key, uint8_t level) {
    for (uint8_t i = 0; i < ARRAY_SIZE(bepo_1_1_changes); i++) {
        const layout_change_t *change = &bepo_1_1_changes[i];
        if (change->key == key && change->level == level) return change->character;
    }
    return bepo[key][level];
}

/** Returns what a published layout has at a place, or NO_CHARACTER. */
static character_t installed_layout_character(installed_layout_t layout, key_index_t key, uint8_t level) {
    if (layout == INSTALLED_ERGOL) return ergol[key][level];
    if (level >= BEPO_LEVEL_COUNT) return NO_CHARACTER;
    return layout == INSTALLED_BEPO_1_1 ? bepo_1_1_character(key, level) : bepo[key][level];
}

bool installed_layout_find(installed_layout_t layout, character_t c, uint8_t *keycode, uint8_t *level) {
    for (*level = 0; *level < LEVEL_COUNT; (*level)++) {
        for (key_index_t key = 0; key < KEY_INDEX_COUNT; key++) {
            if (installed_layout_character(layout, key, *level) != c) continue;
            *keycode = key == EXTRA_KEY_INDEX ? KC_NUBS : FIRST_CHARACTER_KEY + key;
            return true;
        }
    }
    return false;
}
