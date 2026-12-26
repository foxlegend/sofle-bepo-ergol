// SPDX-License-Identifier: GPL-2.0-or-later
#include "replacements.h"

#include QMK_KEYBOARD_H

#define LONGEST_REPLACEMENT 4 // characters

/** A character, and how to write it with plain ones. */
typedef struct {
    character_t character;
    character_t text[LONGEST_REPLACEMENT + 1]; // ends with NO_CHARACTER
} replacement_t;

/**
 * Accented letters have no replacement: losing an accent can change a word, and nobody would
 * notice. Comparisons are written as in code, and superscripts as powers.
 */
static const replacement_t replacements[] = {
    {NARROW_NO_BREAK_SPACE, {NO_BREAK_SPACE}},
    {NO_BREAK_SPACE, {u' '}},
    {NO_BREAK_HYPHEN, {u'-'}},

    // Signs
    {u'≤', {u'<', u'='}},
    {u'≥', {u'>', u'='}},
    {u'≠', {u'!', u'='}},
    {u'−', {u'-'}},
    {u'′', {u'\''}},
    {u'″', {u'"'}},

    {u'–', {u'-'}},
    {u'—', {u'-', u'-'}},
    {u'…', {u'.', u'.', u'.'}},
    {u'•', {u'*'}},
    {u'×', {u'x'}},
    {u'‚', {u','}},
    {u'„', {u'"'}},
    {u'‹', {u'<'}},
    {u'›', {u'>'}},
    {u'´', {u'\''}},
    {u'¨', {u'"'}},
    {u'¼', {u'1', u'/', u'4'}},
    {u'½', {u'1', u'/', u'2'}},
    {u'¾', {u'3', u'/', u'4'}},

    {u'«', {u'<', u'<'}},
    {u'»', {u'>', u'>'}},
    {u'“', {u'"'}},
    {u'”', {u'"'}},
    {u'‘', {u'\''}},
    {u'’', {u'\''}},
    {u'©', {u'(', u'c', u')'}},
    {u'®', {u'(', u'r', u')'}},
    {u'™', {u'(', u't', u'm', u')'}},
    {u'‰', {u'0', u'/', u'0', u'0'}},
    {u'±', {u'+', u'/', u'-'}},
    {u'÷', {u'/'}},
    {u'·', {u'.'}},
    {u'¦', {u'|'}},
    {u'¬', {u'!'}},
    {u'ª', {u'a'}},
    {u'º', {u'o'}},

    // Letters made of two others
    {u'œ', {u'o', u'e'}},
    {u'Œ', {u'O', u'E'}},
    {u'æ', {u'a', u'e'}},
    {u'Æ', {u'A', u'E'}},
    {u'ß', {u's', u's'}},
    {u'ĳ', {u'i', u'j'}},
    {u'Ĳ', {u'I', u'J'}},
    {u'ẞ', {u'S', u'S'}},
    {u'ſ', {u's'}}, // the old shape of s

    // Subscripts
    {u'₀', {u'0'}},
    {u'₁', {u'1'}},
    {u'₂', {u'2'}},
    {u'₃', {u'3'}},
    {u'₄', {u'4'}},
    {u'₅', {u'5'}},
    {u'₆', {u'6'}},
    {u'₇', {u'7'}},
    {u'₈', {u'8'}},
    {u'₉', {u'9'}},

    // Superscripts
    {u'⁰', {u'^', u'0'}},
    {u'¹', {u'^', u'1'}},
    {u'²', {u'^', u'2'}},
    {u'³', {u'^', u'3'}},
    {u'⁴', {u'^', u'4'}},
    {u'⁵', {u'^', u'5'}},
    {u'⁶', {u'^', u'6'}},
    {u'⁷', {u'^', u'7'}},
    {u'⁸', {u'^', u'8'}},
    {u'⁹', {u'^', u'9'}},
    {u'⁺', {u'^', u'+'}},
    {u'⁻', {u'^', u'-'}},
    {u'⁼', {u'^', u'='}},
    {u'⁽', {u'^', u'('}},
    {u'⁾', {u'^', u')'}},
};

const character_t *replacement_for(character_t c) {
    for (uint8_t i = 0; i < ARRAY_SIZE(replacements); i++) {
        if (replacements[i].character == c) return replacements[i].text;
    }
    return NULL;
}
