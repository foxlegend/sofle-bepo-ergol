// SPDX-License-Identifier: GPL-2.0-or-later
// Accents: what a dead key and a letter give together.
#pragma once

#include "characters.h"

/** Combines a dead key with a letter. Returns NO_CHARACTER when they do not go together. */
character_t dead_key_combine(character_t dead_key, character_t letter);

/** Returns the letter that gives a character with a dead key, or NO_CHARACTER. */
character_t dead_key_base_letter(character_t dead_key, character_t combined);

/** Returns the visible sign of a dead key, for instance ´ for the acute accent. */
character_t dead_key_sign(character_t dead_key);

/** Returns what Ergo-L types for a dead key followed by a space. */
character_t dead_key_followed_by_space(character_t dead_key);
