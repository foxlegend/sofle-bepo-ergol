// SPDX-License-Identifier: GPL-2.0-or-later
#include "host_layouts.h"

#include QMK_KEYBOARD_H
#include "dead_keys.h"
#include "layouts.h"

// Short names, for the tables below only.
#define SHIFT HOST_KEY_SHIFT
#define ALTGR HOST_KEY_ALTGR
#define DEAD HOST_KEY_DEAD
#define CAPS HOST_KEY_CAPS_LOCK

/** One line of a host table: a character or a dead key, and the key press that gives it. */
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

// Unaccented letters are not in these tables: see find_letter().

/** US keys that are the same everywhere. */
static const host_entry_t us_ascii[] = {
    {u'1', KC_1}, {u'2', KC_2}, {u'3', KC_3}, {u'4', KC_4}, {u'5', KC_5}, {u'6', KC_6}, {u'7', KC_7}, {u'8', KC_8},
    {u'9', KC_9}, {u'0', KC_0}, {u'!', SHIFT | KC_1}, {u'@', SHIFT | KC_2}, {u'#', SHIFT | KC_3}, {u'$', SHIFT | KC_4},
    {u'%', SHIFT | KC_5}, {u'^', SHIFT | KC_6}, {u'&', SHIFT | KC_7}, {u'*', SHIFT | KC_8}, {u'(', SHIFT | KC_9},
    {u')', SHIFT | KC_0}, {u'-', KC_MINS}, {u'_', SHIFT | KC_MINS}, {u'=', KC_EQL}, {u'+', SHIFT | KC_EQL},
    {u'[', KC_LBRC}, {u'{', SHIFT | KC_LBRC}, {u']', KC_RBRC}, {u'}', SHIFT | KC_RBRC}, {u'\\', KC_BSLS},
    {u'|', SHIFT | KC_BSLS}, {u';', KC_SCLN}, {u':', SHIFT | KC_SCLN}, {u'\'', KC_QUOT}, {u'"', SHIFT | KC_QUOT},
    {u'`', KC_GRV}, {u'~', SHIFT | KC_GRV}, {u',', KC_COMM}, {u'<', SHIFT | KC_COMM}, {u'.', KC_DOT},
    {u'>', SHIFT | KC_DOT}, {u'/', KC_SLSH}, {u'?', SHIFT | KC_SLSH}, {u' ', KC_SPC},
};

/** The dead keys of "international" US layouts. A Mac hides them behind Option instead. */
static const host_entry_t us_dead_keys[] = {
    {u'^', DEAD | SHIFT | KC_6}, {u'\'', DEAD | KC_QUOT}, {u'"', DEAD | SHIFT | KC_QUOT}, {u'`', DEAD | KC_GRV},
    {u'~', DEAD | SHIFT | KC_GRV}, {DEAD_CIRCUMFLEX, SHIFT | KC_6}, {DEAD_ACUTE, KC_QUOT}, {DEAD_GRAVE, KC_GRV},
    {DEAD_DIAERESIS, SHIFT | KC_QUOT}, {DEAD_TILDE, SHIFT | KC_GRV},
};

/** AltGr in US International, on Windows and Linux. */
static const host_entry_t us_altgr[] = {
    {u'é', ALTGR | KC_E}, {u'É', ALTGR | SHIFT | KC_E}, {u'ç', ALTGR | KC_COMM}, {u'Ç', ALTGR | SHIFT | KC_COMM},
    {u'á', ALTGR | KC_A}, {u'Á', ALTGR | SHIFT | KC_A}, {u'í', ALTGR | KC_I}, {u'Í', ALTGR | SHIFT | KC_I},
    {u'ó', ALTGR | KC_O}, {u'Ó', ALTGR | SHIFT | KC_O}, {u'ú', ALTGR | KC_U}, {u'Ú', ALTGR | SHIFT | KC_U},
    {u'ä', ALTGR | KC_Q}, {u'Ä', ALTGR | SHIFT | KC_Q}, {u'ö', ALTGR | KC_P}, {u'Ö', ALTGR | SHIFT | KC_P},
    {u'ü', ALTGR | KC_Y}, {u'Ü', ALTGR | SHIFT | KC_Y}, {u'å', ALTGR | KC_W}, {u'Å', ALTGR | SHIFT | KC_W},
    {u'ñ', ALTGR | KC_N}, {u'Ñ', ALTGR | SHIFT | KC_N}, {u'æ', ALTGR | KC_Z}, {u'Æ', ALTGR | SHIFT | KC_Z},
    {u'ø', ALTGR | KC_L}, {u'Ø', ALTGR | SHIFT | KC_L}, {u'ð', ALTGR | KC_D}, {u'Ð', ALTGR | SHIFT | KC_D},
    {u'þ', ALTGR | KC_T}, {u'Þ', ALTGR | SHIFT | KC_T}, {u'ß', ALTGR | KC_S}, {u'§', ALTGR | SHIFT | KC_S},
    {u'«', ALTGR | KC_LBRC}, {u'»', ALTGR | KC_RBRC}, {u'€', ALTGR | KC_5}, {u'¤', ALTGR | KC_4}, {u'‘', ALTGR | KC_9},
    {u'’', ALTGR | KC_0}, {u'¡', ALTGR | KC_1}, {u'¿', ALTGR | KC_SLSH}, {u'¼', ALTGR | KC_6}, {u'½', ALTGR | KC_7},
    {u'¾', ALTGR | KC_8}, {u'×', ALTGR | KC_EQL}, {u'÷', ALTGR | SHIFT | KC_EQL}, {u'®', ALTGR | KC_R},
    {u'©', ALTGR | KC_C}, {u'µ', ALTGR | KC_M}, {u'¶', ALTGR | KC_SCLN}, {u'°', ALTGR | SHIFT | KC_SCLN},
    {u'¬', ALTGR | KC_BSLS}, {u'¦', ALTGR | SHIFT | KC_BSLS},
};

/** What only Windows has in US International. */
static const host_entry_t windows_us[] = {
    {u'´', ALTGR | KC_QUOT}, {u'¨', ALTGR | SHIFT | KC_QUOT},
};

/** What only Linux adds to US International. */
static const host_entry_t linux_us[] = {
    {u'œ', ALTGR | KC_K}, {u'Œ', ALTGR | SHIFT | KC_K}, {u'ë', ALTGR | KC_F}, {u'Ë', ALTGR | SHIFT | KC_F},
    {u'ï', ALTGR | KC_J}, {u'Ï', ALTGR | SHIFT | KC_J}, {u'“', ALTGR | SHIFT | KC_LBRC},
    {u'”', ALTGR | SHIFT | KC_RBRC}, {u'™', ALTGR | SHIFT | KC_R}, {u'£', ALTGR | SHIFT | KC_4},
    {u'¢', ALTGR | SHIFT | KC_C}, {u'¥', ALTGR | KC_MINS}, {u'·', ALTGR | KC_X}, {u'±', ALTGR | SHIFT | KC_M},
    {u'¹', ALTGR | SHIFT | KC_1}, {u'²', ALTGR | KC_2}, {u'³', ALTGR | KC_3}, {DEAD_CEDILLA, ALTGR | SHIFT | KC_5},
    {DEAD_RING, ALTGR | SHIFT | KC_0}, {DEAD_CARON, ALTGR | SHIFT | KC_DOT}, {DEAD_STROKE, ALTGR | SHIFT | KC_X},
    {DEAD_MACRON, ALTGR | SHIFT | KC_3}, {DEAD_BREVE, ALTGR | SHIFT | KC_9}, {DEAD_OGONEK, ALTGR | SHIFT | KC_8},
    {DEAD_DOT_ABOVE, ALTGR | KC_DOT}, {DEAD_DOUBLE_ACUTE, ALTGR | SHIFT | KC_2},
    {DEAD_DOT_BELOW, ALTGR | SHIFT | KC_MINS}, {DEAD_HORN, ALTGR | SHIFT | KC_7}, {DEAD_HOOK, ALTGR | SHIFT | KC_SLSH},
};

/** Option on a Mac set to ABC, Apple's usual US layout. */
static const host_entry_t macos_us[] = {
    {u'œ', ALTGR | KC_Q}, {u'Œ', ALTGR | SHIFT | KC_Q}, {u'å', ALTGR | KC_A}, {u'Å', ALTGR | SHIFT | KC_A},
    {u'æ', ALTGR | KC_QUOT}, {u'Æ', ALTGR | SHIFT | KC_QUOT}, {u'ç', ALTGR | KC_C}, {u'Ç', ALTGR | SHIFT | KC_C},
    {u'ø', ALTGR | KC_O}, {u'Ø', ALTGR | SHIFT | KC_O}, {u'ß', ALTGR | KC_S}, {u'“', ALTGR | KC_LBRC},
    {u'”', ALTGR | SHIFT | KC_LBRC}, {u'‘', ALTGR | KC_RBRC}, {u'’', ALTGR | SHIFT | KC_RBRC}, {u'«', ALTGR | KC_BSLS},
    {u'»', ALTGR | SHIFT | KC_BSLS}, {u'…', ALTGR | KC_SCLN}, {u'–', ALTGR | KC_MINS}, {u'—', ALTGR | SHIFT | KC_MINS},
    {u'€', ALTGR | SHIFT | KC_2}, {u'£', ALTGR | KC_3}, {u'¢', ALTGR | KC_4}, {u'¥', ALTGR | KC_Y},
    {u'™', ALTGR | KC_2}, {u'®', ALTGR | KC_R}, {u'©', ALTGR | KC_G}, {u'§', ALTGR | KC_6}, {u'¶', ALTGR | KC_7},
    {u'•', ALTGR | KC_8}, {u'ª', ALTGR | KC_9}, {u'º', ALTGR | KC_0}, {u'¡', ALTGR | KC_1},
    {u'¿', ALTGR | SHIFT | KC_SLSH}, {u'°', ALTGR | SHIFT | KC_8}, {u'·', ALTGR | SHIFT | KC_9},
    {u'‚', ALTGR | SHIFT | KC_0}, {u'„', ALTGR | SHIFT | KC_W}, {u'‹', ALTGR | SHIFT | KC_3},
    {u'›', ALTGR | SHIFT | KC_4}, {u'†', ALTGR | KC_T}, {u'‡', ALTGR | SHIFT | KC_7}, {u'‰', ALTGR | SHIFT | KC_R},
    {u'ƒ', ALTGR | KC_F}, {u'µ', ALTGR | KC_M}, {u'¬', ALTGR | KC_L}, {u'÷', ALTGR | KC_SLSH},
    {u'±', ALTGR | SHIFT | KC_EQL}, {u'≠', ALTGR | KC_EQL}, {u'≤', ALTGR | KC_COMM}, {u'≥', ALTGR | KC_DOT},
    {NO_BREAK_SPACE, ALTGR | KC_SPC}, {u'´', DEAD | ALTGR | KC_E}, {u'¨', DEAD | ALTGR | KC_U},
    {u'ˆ', DEAD | ALTGR | KC_I}, {u'˜', DEAD | ALTGR | KC_N}, {DEAD_ACUTE, ALTGR | KC_E},
    {DEAD_DIAERESIS, ALTGR | KC_U}, {DEAD_CIRCUMFLEX, ALTGR | KC_I}, {DEAD_TILDE, ALTGR | KC_N},
    {DEAD_GRAVE, ALTGR | KC_GRV},
    {u'¸', ALTGR | SHIFT | KC_Z}, {u'˚', ALTGR | KC_K}, {u'ˇ', ALTGR | SHIFT | KC_T}, {u'˘', ALTGR | SHIFT | KC_DOT}, {u'˛', ALTGR | SHIFT | KC_X},
    {u'¯', ALTGR | SHIFT | KC_COMM}, {u'˙', ALTGR | KC_H}, {u'˝', ALTGR | SHIFT | KC_G}, {u'ı', ALTGR | SHIFT | KC_B}, {u'π', ALTGR | KC_P}, {u'Ω', ALTGR | KC_Z},
};

/** AZERTY keys that are the same everywhere. */
static const host_entry_t azerty[] = {
    {u'1', SHIFT | KC_1}, {u'2', SHIFT | KC_2}, {u'3', SHIFT | KC_3}, {u'4', SHIFT | KC_4}, {u'5', SHIFT | KC_5},
    {u'6', SHIFT | KC_6}, {u'7', SHIFT | KC_7}, {u'8', SHIFT | KC_8}, {u'9', SHIFT | KC_9}, {u'0', SHIFT | KC_0},
    {u'&', KC_1}, {u'é', KC_2}, {u'"', KC_3}, {u'\'', KC_4}, {u'(', KC_5}, {u'è', KC_7}, {u'ç', KC_9}, {u'à', KC_0},
    {u')', KC_MINS}, {u'°', SHIFT | KC_MINS}, {u'$', KC_RBRC}, {u'ù', KC_QUOT}, {u'%', SHIFT | KC_QUOT}, {u',', KC_M},
    {u'?', SHIFT | KC_M}, {u';', KC_COMM}, {u'.', SHIFT | KC_COMM}, {u':', KC_DOT}, {u'/', SHIFT | KC_DOT},
    {u'^', DEAD | KC_LBRC}, {DEAD_CIRCUMFLEX, KC_LBRC}, {DEAD_DIAERESIS, SHIFT | KC_LBRC}, {u' ', KC_SPC},
};

/** AZERTY signs that Windows and Linux put at the same place. */
static const host_entry_t pc_azerty[] = {
    {u'-', KC_6}, {u'_', KC_8}, {u'=', KC_EQL}, {u'+', SHIFT | KC_EQL}, {u'*', KC_NUHS}, {u'µ', SHIFT | KC_NUHS},
    {u'<', KC_NUBS}, {u'>', SHIFT | KC_NUBS}, {u'!', KC_SLSH}, {u'§', SHIFT | KC_SLSH}, {u'#', ALTGR | KC_3},
    {u'{', ALTGR | KC_4}, {u'[', ALTGR | KC_5}, {u'|', ALTGR | KC_6}, {u'\\', ALTGR | KC_8}, {u'@', ALTGR | KC_0},
    {u']', ALTGR | KC_MINS}, {u'}', ALTGR | KC_EQL}, {u'€', ALTGR | KC_E},
};

/** What only Windows has in AZERTY. */
static const host_entry_t windows_azerty[] = {
    {u'~', DEAD | ALTGR | KC_2}, {u'`', DEAD | ALTGR | KC_7}, {u'¨', DEAD | SHIFT | KC_LBRC}, {u'¤', ALTGR | KC_RBRC},
    {DEAD_TILDE, ALTGR | KC_2}, {DEAD_GRAVE, ALTGR | KC_7},
};

/** What Linux adds in its layout "French (alt.)". */
static const host_entry_t linux_azerty[] = {
    {u'~', ALTGR | KC_2}, {u'`', ALTGR | KC_7}, {u'É', ALTGR | SHIFT | KC_2}, {u'È', ALTGR | SHIFT | KC_7},
    {u'Ç', ALTGR | SHIFT | KC_9}, {u'À', ALTGR | SHIFT | KC_0}, {u'Ù', ALTGR | SHIFT | KC_QUOT}, {u'æ', ALTGR | KC_Q},
    {u'Æ', ALTGR | SHIFT | KC_Q}, {u'œ', ALTGR | KC_O}, {u'Œ', ALTGR | SHIFT | KC_O}, {u'ø', ALTGR | KC_RBRC},
    {u'Ø', ALTGR | SHIFT | KC_RBRC}, {u'þ', ALTGR | KC_T}, {u'Þ', ALTGR | SHIFT | KC_T}, {u'ð', ALTGR | KC_H},
    {u'Ð', ALTGR | SHIFT | KC_H}, {u'ß', ALTGR | KC_S}, {u'«', ALTGR | KC_Z}, {u'»', ALTGR | KC_X},
    {u'“', ALTGR | SHIFT | KC_Z}, {u'”', ALTGR | SHIFT | KC_X}, {u'‘', ALTGR | KC_F}, {u'’', ALTGR | KC_G},
    {u'‚', ALTGR | SHIFT | KC_F}, {u'„', ALTGR | SHIFT | KC_S}, {u'–', ALTGR | SHIFT | KC_5},
    {u'—', ALTGR | SHIFT | KC_4}, {u'…', ALTGR | SHIFT | KC_M}, {NO_BREAK_HYPHEN, ALTGR | SHIFT | KC_6},
    {NO_BREAK_SPACE, ALTGR | SHIFT | KC_SPC}, {NARROW_NO_BREAK_SPACE, ALTGR | KC_V}, {u'™', ALTGR | SHIFT | KC_8},
    {u'©', ALTGR | KC_C}, {u'®', ALTGR | SHIFT | KC_C}, {u'£', SHIFT | KC_RBRC}, {u'¢', ALTGR | SHIFT | KC_E},
    {u'¥', ALTGR | SHIFT | KC_G}, {u'²', KC_GRV}, {u'³', SHIFT | KC_GRV}, {u'¹', ALTGR | KC_GRV},
    {u'≠', ALTGR | SHIFT | KC_MINS}, {u'±', ALTGR | SHIFT | KC_EQL}, {u'≤', ALTGR | KC_NUBS},
    {u'≥', ALTGR | SHIFT | KC_NUBS}, {u'×', ALTGR | KC_COMM}, {u'÷', ALTGR | KC_DOT}, {u'−', ALTGR | SHIFT | KC_SLSH},
    {u'¬', ALTGR | KC_N}, {u'¡', ALTGR | KC_SLSH}, {u'¿', ALTGR | KC_M}, {DEAD_ACUTE, ALTGR | KC_QUOT},
    {DEAD_GRAVE, ALTGR | KC_NUHS}, {DEAD_TILDE, ALTGR | KC_LBRC}, {DEAD_RING, ALTGR | SHIFT | KC_LBRC},
    {DEAD_MACRON, ALTGR | SHIFT | KC_NUHS}, {DEAD_CEDILLA, ALTGR | SHIFT | KC_GRV}, {DEAD_CARON, ALTGR | KC_1},
    {DEAD_OGONEK, ALTGR | SHIFT | KC_1}, {DEAD_BREVE, ALTGR | SHIFT | KC_3},
    {u'ŀ', ALTGR | KC_L}, {u'Ŀ', ALTGR | SHIFT | KC_L},
};

/** The French standard AZERTY of 2019, on Windows and Linux. */
static const host_entry_t standard_azerty[] = {
    {u'1', SHIFT | KC_1}, {u'2', SHIFT | KC_2}, {u'3', SHIFT | KC_3}, {u'4', SHIFT | KC_4}, {u'5', SHIFT | KC_5},
    {u'6', SHIFT | KC_6}, {u'7', SHIFT | KC_7}, {u'8', SHIFT | KC_8}, {u'9', SHIFT | KC_9}, {u'0', SHIFT | KC_0},
    {u'à', KC_1}, {u'é', KC_2}, {u'è', KC_3}, {u'ê', KC_4}, {u'(', KC_5}, {u')', KC_6}, {u'‘', KC_7}, {u'’', KC_8},
    {u'«', KC_9}, {u'»', KC_0}, {u'À', ALTGR | SHIFT | KC_1}, {u'É', ALTGR | SHIFT | KC_2},
    {u'È', ALTGR | SHIFT | KC_3}, {u'Ê', ALTGR | SHIFT | KC_4}, {u'@', KC_GRV}, {u'#', SHIFT | KC_GRV},
    {u'\'', KC_MINS}, {u'"', SHIFT | KC_MINS}, {u'°', ALTGR | KC_MINS}, {u'§', ALTGR | KC_1}, {u'&', ALTGR | KC_4},
    {u'[', ALTGR | KC_5}, {u']', ALTGR | KC_6}, {u'_', ALTGR | KC_8}, {u'—', ALTGR | SHIFT | KC_8},
    {u'“', ALTGR | KC_9}, {u'‹', ALTGR | SHIFT | KC_9}, {u'”', ALTGR | KC_0}, {u'›', ALTGR | SHIFT | KC_0},
    {u'-', KC_LBRC}, {u'–', SHIFT | KC_LBRC}, {u'−', ALTGR | KC_LBRC}, {NO_BREAK_HYPHEN, ALTGR | SHIFT | KC_LBRC},
    {u'+', KC_RBRC}, {u'±', SHIFT | KC_RBRC}, {u'†', ALTGR | KC_RBRC}, {u'‡', ALTGR | SHIFT | KC_RBRC}, {u'/', KC_QUOT},
    {u'\\', SHIFT | KC_QUOT}, {u'÷', ALTGR | KC_QUOT}, {u'*', KC_NUHS}, {u'½', SHIFT | KC_NUHS},
    {u'×', ALTGR | KC_NUHS}, {u'¼', ALTGR | SHIFT | KC_NUHS}, {u'<', KC_NUBS}, {u'>', SHIFT | KC_NUBS}, {u'.', KC_M},
    {u'?', SHIFT | KC_M}, {u'¿', ALTGR | KC_M}, {u',', KC_COMM}, {u'!', SHIFT | KC_COMM}, {u'¡', ALTGR | KC_COMM},
    {u':', KC_DOT}, {u'…', SHIFT | KC_DOT}, {u'·', ALTGR | KC_DOT}, {u';', KC_SLSH}, {u'=', SHIFT | KC_SLSH},
    {u'≠', ALTGR | SHIFT | KC_SLSH}, {u'æ', ALTGR | KC_Q}, {u'Æ', ALTGR | SHIFT | KC_Q}, {u'ù', ALTGR | KC_U},
    {u'Ù', ALTGR | SHIFT | KC_U}, {u'œ', ALTGR | KC_O}, {u'Œ', ALTGR | SHIFT | KC_O}, {u'ç', ALTGR | KC_C},
    {u'Ç', ALTGR | SHIFT | KC_C}, {u'£', ALTGR | KC_W}, {u'€', ALTGR | KC_E}, {u'®', ALTGR | KC_R},
    {u'{', ALTGR | KC_T}, {u'™', ALTGR | SHIFT | KC_T}, {u'}', ALTGR | KC_Y}, {u'%', ALTGR | KC_P},
    {u'‰', ALTGR | SHIFT | KC_P}, {u'ß', ALTGR | KC_S}, {u'ẞ', ALTGR | SHIFT | KC_S}, {u'$', ALTGR | KC_D},
    {u'|', ALTGR | KC_L}, {u'©', ALTGR | KC_X}, {NO_BREAK_SPACE, ALTGR | KC_SPC},
    {NARROW_NO_BREAK_SPACE, ALTGR | SHIFT | KC_SPC}, {u'^', DEAD | KC_EQL}, {u'~', DEAD | ALTGR | KC_N},
    {u'`', DEAD | ALTGR | KC_3}, {DEAD_CIRCUMFLEX, KC_EQL}, {DEAD_DIAERESIS, SHIFT | KC_EQL},
    {DEAD_CARON, ALTGR | KC_EQL}, {DEAD_ACUTE, ALTGR | KC_2}, {DEAD_GRAVE, ALTGR | KC_3}, {DEAD_MACRON, ALTGR | KC_7},
    {DEAD_DOUBLE_ACUTE, ALTGR | SHIFT | KC_5}, {DEAD_RING, ALTGR | SHIFT | KC_MINS}, {DEAD_BREVE, ALTGR | KC_GRV},
    {DEAD_CURRENCY, ALTGR | KC_F}, {DEAD_GREEK, ALTGR | KC_G}, {DEAD_STROKE, ALTGR | KC_K},
    {DEAD_DOT_ABOVE, ALTGR | KC_I}, {DEAD_DOT_BELOW, ALTGR | SHIFT | KC_I}, {DEAD_CEDILLA, ALTGR | KC_V},
    {DEAD_OGONEK, ALTGR | SHIFT | KC_V}, {DEAD_TILDE, ALTGR | KC_N}, {DEAD_COMMA_BELOW, ALTGR | SHIFT | KC_COMM},
    {u' ', KC_SPC},
};

/** What only Linux has in the standard AZERTY. */
static const host_entry_t linux_standard_azerty[] = {
    {u'≤', ALTGR | KC_NUBS}, {u'≥', ALTGR | SHIFT | KC_NUBS},
};

/** What the two simplest AZERTYs of Linux share. They have no key for these capitals. */
static const host_entry_t linux_simple_azerty[] = {
    {u'¦', ALTGR | SHIFT | KC_NUBS},
    {u'É', CAPS | KC_2}, {u'È', CAPS | KC_7}, {u'Ç', CAPS | KC_9}, {u'À', CAPS | KC_0}, {u'Ù', CAPS | KC_QUOT},
};

/** What Linux adds in its layout "French". */
static const host_entry_t linux_basic_azerty[] = {
    {u'ł', ALTGR | KC_L}, {u'Ł', ALTGR | SHIFT | KC_L}, {u'ħ', ALTGR | KC_H}, {u'Ħ', ALTGR | SHIFT | KC_H}, {u'ŧ', ALTGR | KC_T},
    {u'Ŧ', ALTGR | SHIFT | KC_T}, {u'đ', ALTGR | KC_F}, {u'¥', ALTGR | SHIFT | KC_Y}, {u'Ω', ALTGR | SHIFT | KC_A},
    {u'~', ALTGR | KC_2}, {u'`', ALTGR | KC_7}, {u'^', ALTGR | KC_9}, {u'£', SHIFT | KC_RBRC}, {u'¤', ALTGR | KC_RBRC},
    {u'²', KC_GRV}, {u'æ', ALTGR | KC_Q}, {u'Æ', ALTGR | SHIFT | KC_Q}, {u'ø', ALTGR | KC_O},
    {u'Ø', ALTGR | SHIFT | KC_O}, {u'þ', ALTGR | KC_P}, {u'Þ', ALTGR | SHIFT | KC_P}, {u'ð', ALTGR | KC_D},
    {u'Ð', ALTGR | SHIFT | KC_D}, {u'«', ALTGR | KC_W}, {u'»', ALTGR | KC_X}, {u'“', ALTGR | KC_B},
    {u'”', ALTGR | KC_N}, {u'‘', ALTGR | SHIFT | KC_B}, {u'’', ALTGR | SHIFT | KC_N}, {u'„', ALTGR | KC_V},
    {u'‚', ALTGR | SHIFT | KC_V}, {u'ß', ALTGR | KC_S}, {u'ẞ', ALTGR | SHIFT | KC_S}, {u'©', ALTGR | SHIFT | KC_C},
    {u'¢', ALTGR | KC_C}, {u'®', ALTGR | SHIFT | KC_R}, {u'¶', ALTGR | KC_R}, {u'™', ALTGR | SHIFT | KC_8},
    {u'¹', ALTGR | KC_1}, {u'¡', ALTGR | SHIFT | KC_1}, {u'¿', ALTGR | SHIFT | KC_MINS}, {u'¬', ALTGR | KC_GRV},
    {u'±', ALTGR | SHIFT | KC_9}, {u'×', ALTGR | SHIFT | KC_COMM}, {u'÷', ALTGR | SHIFT | KC_DOT},
    {u'·', ALTGR | KC_DOT}, {u'•', ALTGR | KC_COMM}, {u'ª', ALTGR | SHIFT | KC_F}, {u'º', ALTGR | SHIFT | KC_SCLN},
    {DEAD_ACUTE, ALTGR | KC_M}, {DEAD_GRAVE, ALTGR | KC_NUHS}, {DEAD_RING, ALTGR | SHIFT | KC_LBRC},
    {DEAD_MACRON, ALTGR | SHIFT | KC_RBRC}, {DEAD_CARON, ALTGR | SHIFT | KC_QUOT},
    {DEAD_BREVE, ALTGR | SHIFT | KC_NUHS}, {DEAD_DOUBLE_ACUTE, ALTGR | SHIFT | KC_M},
    {DEAD_OGONEK, ALTGR | SHIFT | KC_EQL}, {DEAD_DOT_BELOW, ALTGR | KC_SLSH}, {DEAD_DOT_ABOVE, ALTGR | SHIFT | KC_SLSH},
    {DEAD_HOOK, ALTGR | KC_J}, {DEAD_HORN, ALTGR | SHIFT | KC_J},
};

/** What Linux adds in its layout "French (AZERTY)". */
static const host_entry_t linux_plain_azerty[] = {
    {u'~', ALTGR | KC_2}, {u'`', ALTGR | KC_7}, {u'^', ALTGR | KC_9}, {u'£', SHIFT | KC_RBRC}, {u'¤', ALTGR | KC_RBRC},
    {u'²', KC_GRV},
};

/** Apple's own AZERTY, where many signs moved. */
static const host_entry_t macos_azerty[] = {
    {u'-', KC_EQL}, {u'_', SHIFT | KC_EQL}, {u'=', KC_SLSH}, {u'+', SHIFT | KC_SLSH}, {u'*', SHIFT | KC_RBRC},
    {u'!', KC_8}, {u'§', KC_6}, {u'<', KC_GRV}, {u'>', SHIFT | KC_GRV}, {u'@', ALTGR | KC_NUHS},
    {u'#', ALTGR | SHIFT | KC_NUHS}, {u'`', DEAD | KC_NUHS}, {u'~', DEAD | ALTGR | KC_N}, {u'{', ALTGR | KC_5},
    {u'[', ALTGR | SHIFT | KC_5}, {u'}', ALTGR | KC_MINS}, {u']', ALTGR | SHIFT | KC_MINS},
    {u'\\', ALTGR | SHIFT | KC_DOT}, {u'|', ALTGR | SHIFT | KC_L}, {u'€', ALTGR | KC_RBRC}, {u'£', SHIFT | KC_NUHS},
    {u'¥', ALTGR | SHIFT | KC_RBRC}, {u'¢', ALTGR | SHIFT | KC_C}, {u'Ç', ALTGR | KC_9}, {u'æ', ALTGR | KC_Q},
    {u'Æ', ALTGR | SHIFT | KC_Q}, {u'œ', ALTGR | KC_O}, {u'Œ', ALTGR | SHIFT | KC_O}, {u'ø', ALTGR | KC_0},
    {u'Ø', ALTGR | SHIFT | KC_0}, {u'å', ALTGR | SHIFT | KC_6}, {u'Å', ALTGR | SHIFT | KC_W}, {u'ß', ALTGR | KC_B},
    {u'«', ALTGR | KC_7}, {u'»', ALTGR | SHIFT | KC_7}, {u'“', ALTGR | KC_3}, {u'”', ALTGR | SHIFT | KC_3},
    {u'‘', ALTGR | KC_4}, {u'’', ALTGR | SHIFT | KC_4}, {u'‚', ALTGR | SHIFT | KC_R}, {u'„', ALTGR | SHIFT | KC_2},
    {u'‹', ALTGR | KC_Z}, {u'›', ALTGR | SHIFT | KC_Z}, {u'–', ALTGR | SHIFT | KC_EQL}, {u'—', ALTGR | KC_EQL},
    {u'…', ALTGR | KC_COMM}, {u'•', ALTGR | SHIFT | KC_COMM}, {u'·', ALTGR | SHIFT | KC_F},
    {NO_BREAK_SPACE, ALTGR | KC_SPC}, {u'™', ALTGR | SHIFT | KC_T}, {u'©', ALTGR | KC_C}, {u'®', ALTGR | KC_R},
    {u'ª', ALTGR | SHIFT | KC_U}, {u'º', ALTGR | KC_U}, {u'¶', ALTGR | KC_6}, {u'†', ALTGR | KC_T},
    {u'‡', ALTGR | KC_A}, {u'‰', ALTGR | SHIFT | KC_QUOT}, {u'ƒ', ALTGR | KC_F}, {u'µ', ALTGR | KC_SCLN},
    {u'¬', ALTGR | KC_L}, {u'÷', ALTGR | KC_DOT}, {u'±', ALTGR | SHIFT | KC_SLSH}, {u'≠', ALTGR | KC_SLSH},
    {u'≤', ALTGR | KC_GRV}, {u'≥', ALTGR | SHIFT | KC_GRV}, {u'¡', ALTGR | KC_8}, {u'¿', ALTGR | SHIFT | KC_M},
    {u'´', DEAD | ALTGR | SHIFT | KC_1}, {u'¨', DEAD | SHIFT | KC_LBRC}, {DEAD_ACUTE, ALTGR | SHIFT | KC_1},
    {DEAD_GRAVE, KC_NUHS}, {DEAD_TILDE, ALTGR | KC_N},
    {u'ı', ALTGR | SHIFT | KC_N}, {u'π', ALTGR | KC_P}, {u'Ω', ALTGR | SHIFT | KC_A},
};

/** Accented letters that Windows and macOS make of a dead key and a letter, in lower case. */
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

/** A table above, with its length. */
typedef struct {
    const host_entry_t *entries;
    uint8_t             length;
} host_table_t;

#define TABLES_PER_HOST 4
#define TABLE(entries) \
    { entries, ARRAY_SIZE(entries) }

/** The tables of each computer. The first ones hide what differs in the next ones. bépo and Ergo-L are in layouts.c. */
static const host_table_t host_tables[SYSTEM_COUNT][HOST_LAYOUT_COUNT][TABLES_PER_HOST] = {
    [SYSTEM_WINDOWS] =
        {
            [HOST_US]              = {TABLE(windows_us), TABLE(us_dead_keys), TABLE(us_altgr), TABLE(us_ascii)},
            [HOST_AZERTY]          = {TABLE(windows_azerty), TABLE(pc_azerty), TABLE(azerty)},
            [HOST_AZERTY_STANDARD] = {TABLE(standard_azerty)},
        },
    [SYSTEM_LINUX] =
        {
            [HOST_US]              = {TABLE(linux_us), TABLE(us_dead_keys), TABLE(us_altgr), TABLE(us_ascii)},
            [HOST_AZERTY]          = {TABLE(linux_azerty), TABLE(pc_azerty), TABLE(azerty)},
            [HOST_AZERTY_STANDARD] = {TABLE(linux_standard_azerty), TABLE(standard_azerty)},
            [HOST_AZERTY_BASIC]    = {TABLE(linux_basic_azerty), TABLE(linux_simple_azerty), TABLE(pc_azerty), TABLE(azerty)},
            [HOST_AZERTY_PLAIN]    = {TABLE(linux_plain_azerty), TABLE(linux_simple_azerty), TABLE(pc_azerty), TABLE(azerty)},
        },
    [SYSTEM_MACOS] =
        {
            [HOST_US]     = {TABLE(macos_us), TABLE(us_ascii)},
            [HOST_AZERTY] = {TABLE(macos_azerty), TABLE(azerty)},
        },
};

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

bool host_layout_is_azerty(host_layout_t layout) {
    return layout == HOST_AZERTY || layout >= HOST_AZERTY_STANDARD;
}

bool host_exists(host_t host) {
    switch (host.layout) {
        case HOST_AZERTY_STANDARD: return host.system != SYSTEM_MACOS;
        case HOST_AZERTY_BASIC:
        case HOST_AZERTY_PLAIN: return host.system == SYSTEM_LINUX;
        default: return host.layout < HOST_LAYOUT_COUNT;
    }
}

host_layout_t host_next_azerty(host_t host) {
    if (!host_layout_is_azerty(host.layout) || host.layout == HOST_LAYOUT_COUNT - 1) return HOST_AZERTY;
    const host_t next = {host.system, host.layout == HOST_AZERTY ? HOST_AZERTY_STANDARD : host.layout + 1};
    return host_exists(next) ? next.layout : HOST_AZERTY;
}

/** Finds an unaccented letter, or returns NO_HOST_KEY when the character is not one. */
static host_key_t find_letter(host_layout_t layout, character_t c) {
    const bool lower = c >= u'a' && c <= u'z';
    const bool upper = c >= u'A' && c <= u'Z';
    if (!lower && !upper) return NO_HOST_KEY;

    const char    letter  = lower ? c : c - u'A' + u'a';
    const uint8_t keycode = host_layout_is_azerty(layout) ? azerty_letter_key(letter) : KC_A + letter - 'a';
    return keycode | (upper ? SHIFT : 0);
}

/** Finds a character in the tables of a computer, the most specific table first. */
static host_key_t find_in_tables(host_t host, character_t c) {
    const host_table_t *tables = host_tables[host.system][host.layout];
    for (uint8_t rank = 0; rank < TABLES_PER_HOST; rank++) {
        for (uint8_t i = 0; i < tables[rank].length; i++) {
            if (tables[rank].entries[i].character == c) return tables[rank].entries[i].key;
        }
    }
    return NO_HOST_KEY;
}

/** Tells whether a computer has bépo or Ergo-L installed, instead of a layout of the tables above. */
static bool has_installed_layout(host_t host) {
    return host.layout == HOST_BEPO || host.layout == HOST_ERGOL;
}

/** Finds a character on a computer that has bépo or Ergo-L. */
static host_key_t find_on_installed_layout(host_t host, character_t c) {
    const installed_layout_t bepo_version = host.system == SYSTEM_LINUX ? INSTALLED_BEPO_1_0 : INSTALLED_BEPO_1_1;
    const installed_layout_t layout       = host.layout == HOST_ERGOL ? INSTALLED_ERGOL : bepo_version;
    uint8_t                  keycode, level;
    if (!installed_layout_find(layout, c, &keycode, &level)) return NO_HOST_KEY;

    switch (level) {
        case LEVEL_STAR: return keycode | HOST_KEY_AFTER_STAR;
        case LEVEL_STAR_SHIFT: return keycode | HOST_KEY_AFTER_STAR | SHIFT;
        default: return keycode | (level & LEVEL_SHIFT ? SHIFT : 0) | (level & LEVEL_ALTGR ? ALTGR : 0);
    }
}

host_key_t host_find_key(host_t host, character_t c) {
    if (has_installed_layout(host)) return find_on_installed_layout(host, c);
    const host_key_t letter = find_letter(host.layout, c);
    return letter ? letter : find_in_tables(host, c);
}

/** Stores the two key presses of an accented letter. Returns false when the computer lacks one of them. */
static bool make_sequence(host_t host, character_t dead_key, character_t letter, host_sequence_t *sequence) {
    sequence->dead_key    = host_find_key(host, dead_key);
    sequence->letter      = host_find_key(host, letter);
    const bool opens_star = sequence->letter & HOST_KEY_AFTER_STAR; // ★ would cancel the accent that waits
    return sequence->dead_key && sequence->letter && !opens_star;
}

/** Returns what to type after a dead key to get its sign, for instance ´. */
static character_t key_for_sign(host_t host, character_t dead_key) {
    const bool is_ring = dead_key == DEAD_RING;
    if (host.system == SYSTEM_LINUX) return is_ring ? NO_CHARACTER : dead_key; // the ring gives ° there, not ˚
    return u' ';
}

/** Returns the sign that a dead key of a computer gives. */
static character_t host_sign(host_t host, character_t dead_key) {
    if (host.system != SYSTEM_LINUX && host.layout == HOST_ERGOL) return dead_key_followed_by_space(dead_key);
    return dead_key == DEAD_MACRON ? u'¯' : dead_key_sign(dead_key);
}

/** Returns what to type after a dead key to get a character, or NO_CHARACTER. */
static character_t second_key(host_t host, character_t dead_key, character_t c) {
    if (c == host_sign(host, dead_key)) return key_for_sign(host, dead_key);
    if (host.system == SYSTEM_LINUX && dead_key == DEAD_CIRCUMFLEX && c == u'·') return u'.';
    return dead_key_base_letter(dead_key, c);
}

/** Tries all the dead keys of a computer that combines every accent with every letter. */
static bool find_any_accent(host_t host, character_t c, host_sequence_t *sequence) {
    for (character_t dead_key = DEAD_CIRCUMFLEX; dead_key < DEAD_KEY_END; dead_key++) {
        const character_t second = second_key(host, dead_key, c);
        if (second && make_sequence(host, dead_key, second, sequence)) return true;
    }
    return false;
}

/** Tries the few accented letters of the layouts that come with Windows and macOS. */
static bool find_usual_accent(host_t host, character_t c, host_sequence_t *sequence) {
    if (host.system == SYSTEM_MACOS && (c == u'ý' || c == u'Ý')) return false; // the only one a Mac does not make
    for (uint8_t i = 0; i < ARRAY_SIZE(host_accents); i++) {
        const host_accent_t *accent   = &host_accents[i];
        const bool           is_upper = c == to_upper_case(accent->result);
        if (c != accent->result && !is_upper) continue;

        const character_t letter = is_upper ? to_upper_case(accent->letter) : accent->letter;
        if (make_sequence(host, accent->dead_key, letter, sequence)) return true;
    }
    return false;
}

bool host_find_accent_sequence(host_t host, character_t c, host_sequence_t *sequence) {
    if (host.system == SYSTEM_LINUX) return find_any_accent(host, c, sequence);
    const bool combines_every_accent = has_installed_layout(host) || host.layout == HOST_AZERTY_STANDARD;
    if (!combines_every_accent) return find_usual_accent(host, c, sequence);

    // The Alt codes of Windows are certain, unlike the rarest combinations of a driver.
    if (host.system == SYSTEM_WINDOWS && windows_1252_code(c)) return find_usual_accent(host, c, sequence);
    return find_any_accent(host, c, sequence);
}

uint8_t windows_1252_code(character_t c) {
    if (c >= 0xA0 && c <= 0xFF) return c; // same codes as Unicode in this range
    for (uint8_t i = 0; i < ARRAY_SIZE(windows_1252_specials); i++) {
        if (windows_1252_specials[i] == c) return 0x80 + i;
    }
    return 0;
}
