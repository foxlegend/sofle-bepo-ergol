// SPDX-License-Identifier: GPL-2.0-or-later
#include "characters.h"

bool is_lower_case(character_t c) {
    const bool ascii   = c >= u'a' && c <= u'z';
    const bool latin_1 = c >= u'à' && c <= u'þ' && c != u'÷';
    return ascii || latin_1 || c == u'œ';
}

character_t to_upper_case(character_t c) {
    switch (c) {
        case u'ÿ':
            return u'Ÿ';
        case u'š':
        case u'ž':
        case u'œ':
            return c - 1; // in this Unicode block, the capital comes just before the letter
        default:
            return is_lower_case(c) ? c - (u'a' - u'A') : c;
    }
}

character_t plain_equivalent(character_t c) {
    if (c == NARROW_NO_BREAK_SPACE) return NO_BREAK_SPACE;
    if (c == NO_BREAK_HYPHEN) return u'-';
    return c;
}
