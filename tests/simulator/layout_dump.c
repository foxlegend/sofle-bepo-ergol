// SPDX-License-Identifier: GPL-2.0-or-later
// Prints the layout tables of the firmware, for the tools that draw or analyze them.
//
// Output, one line per key: layout keycode code_point... with one code point per level. Zero
// means nothing; the private values are those of `enum dead_key`.
#include <stdio.h>

#include "layouts.h"
#include "quantum.h"

/** Prints one key of one layout. */
static void print_key(typing_layout_t layout, uint8_t keycode) {
    printf("%d %d", layout, keycode);
    for (uint8_t level = 0; level < LEVEL_COUNT; level++) printf(" %d", layout_character(layout, key_index(keycode), level));
    printf("\n");
}

int main(void) {
    for (uint8_t keycode = KC_A; keycode <= KC_NUBS; keycode++) {
        if (key_index(keycode) == NOT_A_CHARACTER_KEY || keycode == KC_NUHS) continue;
        print_key(LAYOUT_BEPO, keycode);
        print_key(LAYOUT_ERGOL, keycode);
    }
    return 0;
}
