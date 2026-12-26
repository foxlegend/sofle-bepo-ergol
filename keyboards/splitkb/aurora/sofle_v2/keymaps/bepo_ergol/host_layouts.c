// SPDX-License-Identifier: GPL-2.0-or-later
#include "host_layouts.h"

#include QMK_KEYBOARD_H
#include "layouts.h"

// Short names, for the tables below only.
#define SHIFT HOST_KEY_SHIFT
#define ALTGR HOST_KEY_ALTGR
#define DEAD HOST_KEY_DEAD

/** One line of a host table: a character and the key press that types it. */
typedef struct {
    character_t character;
    host_key_t  key;
} host_entry_t;

/** An accented letter that a host can build with one of its own dead keys. */
typedef struct {
    character_t dead_key;
    char        letter;
    character_t result;
} host_accent_t;

// clang-format off

/** Windows "United States-International", letters excepted. */
static const host_entry_t us_international[] = {
    {u'1', KC_1}, {u'2', KC_2}, {u'3', KC_3}, {u'4', KC_4}, {u'5', KC_5}, {u'6', KC_6}, {u'7', KC_7}, {u'8', KC_8},
    {u'9', KC_9}, {u'0', KC_0}, {u'!', SHIFT | KC_1}, {u'@', SHIFT | KC_2}, {u'#', SHIFT | KC_3},
    {u'$', SHIFT | KC_4}, {u'%', SHIFT | KC_5}, {u'^', DEAD | SHIFT | KC_6}, {u'&', SHIFT | KC_7},
    {u'*', SHIFT | KC_8}, {u'(', SHIFT | KC_9}, {u')', SHIFT | KC_0}, {u'-', KC_MINS}, {u'_', SHIFT | KC_MINS},
    {u'=', KC_EQL}, {u'+', SHIFT | KC_EQL}, {u'[', KC_LBRC}, {u'{', SHIFT | KC_LBRC}, {u']', KC_RBRC},
    {u'}', SHIFT | KC_RBRC}, {u'\\', KC_BSLS}, {u'|', SHIFT | KC_BSLS}, {u';', KC_SCLN}, {u':', SHIFT | KC_SCLN},
    {u'\'', DEAD | KC_QUOT}, {u'"', DEAD | SHIFT | KC_QUOT}, {u'`', DEAD | KC_GRV}, {u'~', DEAD | SHIFT | KC_GRV},
    {u',', KC_COMM}, {u'<', SHIFT | KC_COMM}, {u'.', KC_DOT}, {u'>', SHIFT | KC_DOT}, {u'/', KC_SLSH},
    {u'?', SHIFT | KC_SLSH}, {u' ', KC_SPC}, {u'é', ALTGR | KC_E}, {u'É', ALTGR | SHIFT | KC_E},
    {u'ç', ALTGR | KC_COMM}, {u'Ç', ALTGR | SHIFT | KC_COMM}, {u'á', ALTGR | KC_A}, {u'Á', ALTGR | SHIFT | KC_A},
    {u'í', ALTGR | KC_I}, {u'Í', ALTGR | SHIFT | KC_I}, {u'ó', ALTGR | KC_O}, {u'Ó', ALTGR | SHIFT | KC_O},
    {u'ú', ALTGR | KC_U}, {u'Ú', ALTGR | SHIFT | KC_U}, {u'ä', ALTGR | KC_Q}, {u'Ä', ALTGR | SHIFT | KC_Q},
    {u'ö', ALTGR | KC_P}, {u'Ö', ALTGR | SHIFT | KC_P}, {u'ü', ALTGR | KC_Y}, {u'Ü', ALTGR | SHIFT | KC_Y},
    {u'å', ALTGR | KC_W}, {u'Å', ALTGR | SHIFT | KC_W}, {u'ñ', ALTGR | KC_N}, {u'Ñ', ALTGR | SHIFT | KC_N},
    {u'æ', ALTGR | KC_Z}, {u'Æ', ALTGR | SHIFT | KC_Z}, {u'ø', ALTGR | KC_L}, {u'Ø', ALTGR | SHIFT | KC_L},
    {u'ð', ALTGR | KC_D}, {u'Ð', ALTGR | SHIFT | KC_D}, {u'þ', ALTGR | KC_T}, {u'Þ', ALTGR | SHIFT | KC_T},
    {u'ß', ALTGR | KC_S}, {u'§', ALTGR | SHIFT | KC_S}, {u'«', ALTGR | KC_LBRC}, {u'»', ALTGR | KC_RBRC},
    {u'€', ALTGR | KC_5}, {u'¤', ALTGR | KC_4}, {u'‘', ALTGR | KC_9}, {u'’', ALTGR | KC_0}, {u'¡', ALTGR | KC_1},
    {u'¿', ALTGR | KC_SLSH}, {u'¼', ALTGR | KC_6}, {u'½', ALTGR | KC_7}, {u'¾', ALTGR | KC_8}, {u'×', ALTGR | KC_EQL},
    {u'÷', ALTGR | SHIFT | KC_EQL}, {u'®', ALTGR | KC_R}, {u'©', ALTGR | KC_C}, {u'µ', ALTGR | KC_M},
    {u'¶', ALTGR | KC_SCLN}, {u'°', ALTGR | SHIFT | KC_SCLN}, {u'¬', ALTGR | KC_BSLS},
    {u'¦', ALTGR | SHIFT | KC_BSLS}, {u'´', ALTGR | KC_QUOT}, {u'¨', ALTGR | SHIFT | KC_QUOT},
};

/** Windows "French (Legacy, AZERTY)", letters excepted. */
static const host_entry_t azerty[] = {
    {u'1', SHIFT | KC_1}, {u'2', SHIFT | KC_2}, {u'3', SHIFT | KC_3}, {u'4', SHIFT | KC_4}, {u'5', SHIFT | KC_5},
    {u'6', SHIFT | KC_6}, {u'7', SHIFT | KC_7}, {u'8', SHIFT | KC_8}, {u'9', SHIFT | KC_9}, {u'0', SHIFT | KC_0},
    {u'&', KC_1}, {u'"', KC_3}, {u'\'', KC_4}, {u'(', KC_5}, {u'-', KC_6}, {u'_', KC_8}, {u')', KC_MINS},
    {u'=', KC_EQL}, {u'+', SHIFT | KC_EQL}, {u'~', DEAD | ALTGR | KC_2}, {u'#', ALTGR | KC_3}, {u'{', ALTGR | KC_4},
    {u'[', ALTGR | KC_5}, {u'|', ALTGR | KC_6}, {u'`', DEAD | ALTGR | KC_7}, {u'\\', ALTGR | KC_8},
    {u'^', DEAD | KC_LBRC}, {u'@', ALTGR | KC_0}, {u']', ALTGR | KC_MINS}, {u'}', ALTGR | KC_EQL}, {u'$', KC_RBRC},
    {u'%', SHIFT | KC_QUOT}, {u'*', KC_NUHS}, {u'<', KC_NUBS}, {u'>', SHIFT | KC_NUBS}, {u',', KC_M},
    {u'?', SHIFT | KC_M}, {u';', KC_COMM}, {u'.', SHIFT | KC_COMM}, {u':', KC_DOT}, {u'/', SHIFT | KC_DOT},
    {u'!', KC_SLSH}, {u' ', KC_SPC}, {u'é', KC_2}, {u'è', KC_7}, {u'ç', KC_9}, {u'à', KC_0}, {u'ù', KC_QUOT},
    {u'°', SHIFT | KC_MINS}, {u'µ', SHIFT | KC_NUHS}, {u'§', SHIFT | KC_SLSH}, {u'¤', ALTGR | KC_RBRC},
    {u'€', ALTGR | KC_E}, {u'¨', DEAD | SHIFT | KC_LBRC},
};

/** Accented letters made of a host dead key and a letter, in lower case. */
static const host_accent_t host_accents[] = {
    {DEAD_CIRCUMFLEX, 'a', u'â'}, {DEAD_CIRCUMFLEX, 'e', u'ê'}, {DEAD_CIRCUMFLEX, 'i', u'î'}, {DEAD_CIRCUMFLEX, 'o', u'ô'}, {DEAD_CIRCUMFLEX, 'u', u'û'},
    {DEAD_ACUTE, 'a', u'á'}, {DEAD_ACUTE, 'e', u'é'}, {DEAD_ACUTE, 'i', u'í'}, {DEAD_ACUTE, 'o', u'ó'}, {DEAD_ACUTE, 'u', u'ú'}, {DEAD_ACUTE, 'y', u'ý'},
    {DEAD_GRAVE, 'a', u'à'}, {DEAD_GRAVE, 'e', u'è'}, {DEAD_GRAVE, 'i', u'ì'}, {DEAD_GRAVE, 'o', u'ò'}, {DEAD_GRAVE, 'u', u'ù'},
    {DEAD_DIAERESIS, 'a', u'ä'}, {DEAD_DIAERESIS, 'e', u'ë'}, {DEAD_DIAERESIS, 'i', u'ï'}, {DEAD_DIAERESIS, 'o', u'ö'}, {DEAD_DIAERESIS, 'u', u'ü'}, {DEAD_DIAERESIS, 'y', u'ÿ'},
    {DEAD_TILDE, 'a', u'ã'}, {DEAD_TILDE, 'n', u'ñ'}, {DEAD_TILDE, 'o', u'õ'},
};

/** Characters 0x80 to 0x9F of the Windows-1252 code page. */
static const character_t windows_1252_specials[] = {
    u'€', 0, u'‚', u'ƒ', u'„', u'…', u'†', u'‡',
    u'ˆ', u'‰', u'Š', u'‹', u'Œ', 0, u'Ž', 0,
    0, u'‘', u'’', u'“', u'”', u'•', u'–', u'—',
    u'˜', u'™', u'š', u'›', u'œ', 0, u'ž', u'Ÿ',
};

// clang-format on

/**
 * Letters that AZERTY moves away from their US place. Returns the basic keycode, which QMK names
 * after the US letter printed there.
 */
static uint8_t azerty_letter_key(char letter) {
    switch (letter) {
        case 'a': return KC_Q;
        case 'q': return KC_A;
        case 'z': return KC_W;
        case 'w': return KC_Z;
        case 'm': return KC_SCLN;
        default: return KC_A + letter - 'a';
    }
}

/** Finds an unaccented letter, or returns NO_HOST_KEY when the character is not one. */
static host_key_t find_letter(host_layout_t host, character_t c) {
    const bool lower = c >= u'a' && c <= u'z';
    const bool upper = c >= u'A' && c <= u'Z';
    if (!lower && !upper) return NO_HOST_KEY;

    const char    letter  = lower ? c : c - u'A' + u'a';
    const uint8_t keycode = host == HOST_AZERTY ? azerty_letter_key(letter) : KC_A + letter - 'a';
    return keycode | (upper ? SHIFT : 0);
}

/** Finds a character in one of the tables above. */
static host_key_t find_in_table(const host_entry_t *table, uint8_t length, character_t c) {
    for (uint8_t i = 0; i < length; i++) {
        if (table[i].character == c) return table[i].key;
    }
    return NO_HOST_KEY;
}

/** Finds a character on a computer already set to bépo. */
static host_key_t find_on_bepo(character_t c) {
    uint8_t keycode, level;
    if (!bepo_find_character(c, &keycode, &level)) return NO_HOST_KEY;
    return keycode | (level & LEVEL_SHIFT ? SHIFT : 0) | (level & LEVEL_ALTGR ? ALTGR : 0);
}

host_key_t host_find_key(host_layout_t host, character_t c) {
    if (host == HOST_BEPO) return find_on_bepo(c);

    const host_key_t letter = find_letter(host, c);
    if (letter) return letter;
    if (host == HOST_AZERTY) return find_in_table(azerty, ARRAY_SIZE(azerty), c);
    return find_in_table(us_international, ARRAY_SIZE(us_international), c);
}

/** Finds the dead key of a host, or NO_HOST_KEY when the host lacks it. */
static host_key_t find_dead_key(host_layout_t host, character_t dead_key) {
    if (host == HOST_BEPO) return find_on_bepo(dead_key);

    const bool is_azerty = host == HOST_AZERTY;
    switch (dead_key) {
        case DEAD_CIRCUMFLEX: return is_azerty ? KC_LBRC : SHIFT | KC_6;
        case DEAD_ACUTE: return is_azerty ? NO_HOST_KEY : KC_QUOT;
        case DEAD_GRAVE: return is_azerty ? ALTGR | KC_7 : KC_GRV;
        case DEAD_DIAERESIS: return is_azerty ? SHIFT | KC_LBRC : SHIFT | KC_QUOT;
        case DEAD_TILDE: return is_azerty ? ALTGR | KC_2 : SHIFT | KC_GRV;
        default: return NO_HOST_KEY;
    }
}

bool host_find_accent_sequence(host_layout_t host, character_t c, host_sequence_t *sequence) {
    for (uint8_t i = 0; i < ARRAY_SIZE(host_accents); i++) {
        const host_accent_t *accent   = &host_accents[i];
        const bool           is_upper = c == to_upper_case(accent->result);
        if (c != accent->result && !is_upper) continue;

        const host_key_t dead_key = find_dead_key(host, accent->dead_key);
        if (!dead_key) continue;

        sequence->dead_key = dead_key;
        sequence->letter   = host_find_key(host, is_upper ? to_upper_case(accent->letter) : accent->letter);
        return true;
    }
    return false;
}

uint8_t windows_1252_code(character_t c) {
    if (c >= 0xA0 && c <= 0xFF) return c; // same codes as Unicode in this range
    for (uint8_t i = 0; i < ARRAY_SIZE(windows_1252_specials); i++) {
        if (windows_1252_specials[i] == c) return 0x80 + i;
    }
    return 0;
}
