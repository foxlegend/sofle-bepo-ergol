// SPDX-License-Identifier: GPL-2.0-or-later
// What to type instead of the characters that the computer can't receive.
#pragma once

#include "characters.h"

/**
 * Returns a plain way to write a character: "<=" for ≤, "2" for ₂. It is used when the character
 * could only be sent through Unicode input, and that is turned off.
 *
 * @return characters that end with NO_CHARACTER, or NULL when nothing comes close enough
 */
const character_t *replacement_for(character_t c);
