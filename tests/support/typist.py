# SPDX-License-Identifier: GPL-2.0-or-later
"""A simulated user: knows where each character is, and writes the scripts that type it."""

import unicodedata
from enum import IntEnum

from tools.common.dead_key_data import dead_keys
from tools.common.keymap_file import character_keys, find_key, keycode_values
from tools.common.simulator import LONG_PRESS, press, release, tap, wait

from .reference_layouts import STAR, ergol, our_bepo


class Layout(IntEnum):
    """Layouts of the user. Same values as `typing_layout_t`."""

    BEPO = 0
    ERGOL = 1


# Names of the special keys in keymap.c. They are at the same place in both layouts.
SHIFT, THUMB_SHIFT, ALTGR = "KC_LSFT", "THUMB_SHIFT", "KC_RALT"
CTRL, RIGHT_CTRL, ALT, GUI = "CTRL_ESCAPE", "KC_RCTL", "KC_LALT", "KC_LGUI"
ESCAPE, SPACE = "CTRL_ESCAPE", "KC_SPC"
NAVIGATION, NUMBERS = "THUMB_BACKSPACE", "THUMB_ENTER"

# Unicode combining characters of the dead keys that are used to spell a text.
_COMBINING = {
    "dead_circumflex": "\u0302",
    "dead_acute": "\u0301",
    "dead_grave": "\u0300",
    "dead_diaeresis": "\u0308",
    "dead_tilde": "\u0303",
    "dead_cedilla": "\u0327",
}


class Typist:
    """Types in one layout, with Shift under the left little finger."""

    def __init__(self, layout):
        self.layout = layout
        self.levels = our_bepo() if layout == Layout.BEPO else ergol()
        self.keys = character_keys(layout.name)
        self.star = next((code for code, levels in self.levels.items() if levels[0] == STAR), None)
        self.places = self._find_places()

    def _find_places(self):
        """Returns {character or dead key: (keycode, level)}, the easiest level first."""
        places = {}
        for level in range(6):
            for keycode, levels in self.levels.items():
                found = levels[level] if level < len(levels) else None
                if found and keycode in self.keys:
                    places.setdefault(found, (keycode, level))
        return places

    def key(self, name):
        """Returns the physical key that bears a character, or a special key by its name."""
        if name in self.places:
            return self.keys[self.places[name][0]]
        return find_key(self.layout.name, name)

    def press(self, name):
        """Script: presses a key, without any modifier."""
        return press(self.key(name))

    def release(self, name):
        """Script: releases a key."""
        return release(self.key(name))

    def tap(self, name):
        """Script: presses and releases a key, without any modifier."""
        return tap(self.key(name))

    def hold(self, name, script):
        """Script: does something while a key is held for long."""
        return self.press(name) + wait(LONG_PRESS) + script + self.release(name)

    def type_place(self, keycode, level, held=()):
        """Script: types what a key bears at a level, with the modifiers it takes."""
        modifiers = [*held, *([SHIFT] if level % 2 else []), *([ALTGR] if level in (2, 3) else [])]
        star = tap(self.keys[self.star]) if level >= 4 else ""
        pressed = "".join(self.press(name) for name in modifiers)
        released = "".join(self.release(name) for name in reversed(modifiers))
        return star + pressed + tap(self.keys[keycode]) + released

    def type(self, character, held=()):
        """Script: types a character or a dead key that has a place of its own."""
        return self.type_place(*self.places[character], held)

    def spell(self, character):
        """Returns the places that type a character, through a dead key if needed, or None."""
        if character in self.places:
            return [self.places[character]]
        letter, *accents = unicodedata.normalize("NFD", character)
        dead_key = next((name for name, sign in _COMBINING.items() if [sign] == accents), None)
        if dead_key not in self.places or letter not in self.places:
            return None
        return [self.places[dead_key], self.places[letter]]

    def type_fast(self, text):
        """Script: types a text the way fast typists do, each key going down before the last one is up."""
        script, pending = "", ""  # `pending` releases the previous key
        for keycode, level in (place for character in text for place in self.spell(character)):
            key = self.keys[keycode]
            if level:
                script, pending = script + pending + self.type_place(keycode, level), ""
            elif pending == release(key):  # the same key twice: it must go up first
                script += pending + press(key)
            else:
                script, pending = script + press(key) + pending, release(key)
        return script + pending

    def accents(self):
        """Lists every dead key this layout can reach, as (name, DeadKey)."""
        named = ((f"dead_{dead_key.name}", dead_key) for dead_key in dead_keys())
        return [(name, dead_key) for name, dead_key in named if name in self.places]

    def missing(self):
        """Returns the characters of the layout that no key of this keyboard carries."""
        carried = {keycode for keycode in self.levels if keycode in self.keys}
        on_missing_keys = {c for code in self.levels.keys() - carried for c in self.levels[code] if c}
        return on_missing_keys - set(self.places)


def keycode(name):
    """Returns the number of a QMK keycode, as it appears in the USB reports."""
    return keycode_values()[name]
