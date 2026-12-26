// SPDX-License-Identifier: GPL-2.0-or-later
#include "dead_keys.h"

#include "dead_key_tables.h"

/** Rank of a dead key in the generated tables. */
static uint8_t dead_key_rank(character_t dead_key) {
    return dead_key - DEAD_CIRCUMFLEX;
}

character_t dead_key_combine(character_t dead_key, character_t letter) {
    const uint8_t  rank = dead_key_rank(dead_key);
    const uint16_t end  = dead_key_section_starts[rank + 1];
    for (uint16_t i = dead_key_section_starts[rank]; i < end; i++) {
        if (dead_key_pairs[i].letter == letter) return dead_key_pairs[i].result;
    }
    return NO_CHARACTER;
}

character_t dead_key_base_letter(character_t dead_key, character_t combined) {
    const uint8_t  rank = dead_key_rank(dead_key);
    const uint16_t end  = dead_key_section_starts[rank + 1];
    for (uint16_t i = dead_key_section_starts[rank]; i < end; i++) {
        if (dead_key_pairs[i].result == combined) return dead_key_pairs[i].letter;
    }
    return NO_CHARACTER;
}

character_t dead_key_sign(character_t dead_key) {
    return dead_key_signs[dead_key_rank(dead_key)];
}

character_t dead_key_followed_by_space(character_t dead_key) {
    return dead_key_then_space[dead_key_rank(dead_key)];
}
