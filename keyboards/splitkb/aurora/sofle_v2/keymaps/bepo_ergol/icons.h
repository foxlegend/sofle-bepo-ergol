// SPDX-License-Identifier: GPL-2.0-or-later
// Pictograms of the screen font, in Unicode's private use area.
#pragma once

#include "characters.h"

/** Pictograms drawn on the screens. The values match tools/generate_font.py. */
enum icon {
    ICON_UP = 0xE100,
    ICON_DOWN,
    ICON_LEFT,
    ICON_RIGHT,
    ICON_PAGE_UP,
    ICON_PAGE_DOWN,
    ICON_HOME,
    ICON_END,
    ICON_BACKSPACE,
    ICON_DELETE,
    ICON_ENTER,
    ICON_TAB,
    ICON_SHIFT,
    ICON_SPACE,
    ICON_CTRL,
    ICON_ALT,
    ICON_GUI,
    ICON_ESCAPE,
    ICON_CAPS_LOCK,
    ICON_WORD_LEFT,
    ICON_WORD_RIGHT,
    ICON_MUTE,
    ICON_SETTINGS,
    ICON_FLASH,
    ICON_COMMAND,     // ⌘, on a Mac
    ICON_EDGE_COLUMN, // marks the outer column on the cheat sheet
};
