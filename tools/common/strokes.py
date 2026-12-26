# SPDX-License-Identifier: GPL-2.0-or-later
"""How to type each character: which keys, in which order, with which fingers.

Fingers are numbered from the little finger (0) to the index (3) and the thumb (4). A stroke is
(rank of the key in LAYOUT order, level); a character takes one or more strokes.
"""

import math
import unicodedata
from dataclasses import dataclass
from functools import cache

from .firmware_layouts import ALTGR, ALTGR_SHIFTED, BEPO, PLAIN, SHIFTED, STAR, STAR_SHIFTED, firmware_layout
from .keymap_file import keycode_of, layers, physical_keys

THUMB = 4
HOME_ROW, THUMB_ROW = 2, 4
CENTER_COLUMN, EDGE_COLUMN = 0, 5
_FINGER_OF_COLUMN = {5: 0, 4: 0, 3: 1, 2: 2, 1: 3, 0: 3}

# Effort of a character, to choose between two ways of typing it.
_STROKE_EFFORT, _MODIFIER_EFFORT, _DISTANCE_EFFORT = 1, 0.6, 0.35

# Combining characters of the accents worth an effort estimate, with the letters they go on.
_ACCENTS = {
    "circumflex": ("\u0302", "aeiouAEIOU"),
    "diaeresis": ("\u0308", "aeiouyAEIOU"),
    "acute": ("\u0301", "aeiouAEIOU"),
    "grave": ("\u0300", "ioIO"),
    "tilde": ("\u0303", "aoAO"),
}


@dataclass(frozen=True)
class KeyPlace:
    """Where a key is, and which finger presses it."""

    hand: int  # 0 left, 1 right
    finger: int
    row: int  # 0 is the top row, 4 the thumbs
    column: int  # 0 is next to the middle of the keyboard
    x: float
    y: float

    @property
    def is_home(self):
        """Tells whether a finger rests on this key."""
        return self.row == HOME_ROW and self.column not in (CENTER_COLUMN, EDGE_COLUMN)

    def distance_to_home(self):
        """Returns how far the finger travels, in key widths. Thumbs count for nothing."""
        if self.finger == THUMB:
            return 0
        home = next(p for p in key_places() if p.is_home and (p.hand, p.finger) == (self.hand, self.finger))
        return math.dist((self.x, self.y), (home.x, home.y))


@cache
def key_places():
    """Returns the place of every key, in LAYOUT order."""
    places = []
    for key in physical_keys():
        row = key.row % 5
        finger = THUMB if row == THUMB_ROW else _FINGER_OF_COLUMN[key.column]
        places.append(KeyPlace(0 if key.is_left else 1, finger, row, key.column, key.x, key.y))
    return places


def key_symbols(layout):
    """Returns what each of the 60 keys bears in a layout: 6 levels, or None."""
    names = layers()["BEPO" if layout == BEPO else "ERGOL"]
    return [firmware_layout(layout).get(keycode_of(name)) if keycode_of(name) else None for name in names]


def _effort(strokes):
    """Estimates how hard a sequence is."""
    return sum(
        _STROKE_EFFORT + _MODIFIER_EFFORT * (level > 0) + _DISTANCE_EFFORT * key_places()[key].distance_to_home()
        for key, level in strokes
    )


class _StrokeTable:
    """Collects ways to type characters, and keeps the easiest."""

    def __init__(self):
        self.strokes = {}

    def add(self, character, strokes):
        """Adds a way to type a character."""
        if character not in self.strokes or _effort(strokes) < _effort(self.strokes[character]):
            self.strokes[character] = strokes


def _collect_direct(table, symbols):
    """Adds the characters that one key gives. Returns the strokes of the dead keys."""
    dead_keys = {}
    for key, levels in enumerate(symbols):
        for level in (PLAIN, SHIFTED, ALTGR, ALTGR_SHIFTED) if levels else ():
            symbol = levels[level]
            if symbol and symbol.dead_key:
                dead_keys.setdefault(symbol.dead_key, [(key, level)])
            elif symbol:
                table.add(symbol.text, [(key, level)])
    return dead_keys


def _collect_after_star(table, symbols, dead_keys):
    """Adds the characters that ★ gives, and its dead keys."""
    star = dead_keys["star"][0]
    for key, levels in enumerate(symbols):
        for level in (STAR, STAR_SHIFTED) if levels else ():
            symbol, strokes = levels[level], [star, (key, level - STAR)]
            if symbol and symbol.dead_key:
                dead_keys.setdefault(symbol.dead_key, strokes)
            elif symbol:
                table.add(symbol.text, strokes)


@cache
def character_strokes(layout):
    """Returns {character: strokes} for a layout, accented letters included."""
    table, symbols = _StrokeTable(), key_symbols(layout)
    dead_keys = _collect_direct(table, symbols)
    if "star" in dead_keys:
        _collect_after_star(table, symbols, dead_keys)
    for name, (combining, letters) in _ACCENTS.items():
        for letter in letters if name in dead_keys else "":
            accented = unicodedata.normalize("NFC", letter + combining)
            table.add(accented, dead_keys[name] + table.strokes[letter])
    return table.strokes
