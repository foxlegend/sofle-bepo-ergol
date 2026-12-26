# SPDX-License-Identifier: GPL-2.0-or-later
"""The layout tables of the firmware, as the compiled code gives them."""

from dataclasses import dataclass
from functools import cache

from .dead_key_data import dead_keys
from .simulator import run

BEPO, ERGOL = 0, 1  # same values as `typing_layout_t`

PLAIN, SHIFTED, ALTGR, ALTGR_SHIFTED, STAR, STAR_SHIFTED = range(6)  # same values as `enum key_level`

_FIRST_DEAD_KEY = 0xE000
_STAR_CODE = 0xE0FF

# How dead keys appear on the images, when the font has no good drawing of their sign.
_SIGNS = {"greek": "α", "belowcomma": ",", "doubleacute": "˝"}


@dataclass(frozen=True)
class Symbol:
    """What a key bears at a level: a character, or the sign of a dead key."""

    text: str
    dead_key: str | None = None  # name of the dead key, "star" for ★


def _decode(code):
    """Converts a value of `character_t`. Returns None for an empty place."""
    if code == 0:
        return None
    if code == _STAR_CODE:
        return Symbol("★", "star")
    rank = code - _FIRST_DEAD_KEY
    if 0 <= rank < len(dead_keys()):
        dead_key = dead_keys()[rank]
        return Symbol(_SIGNS.get(dead_key.name, dead_key.sign), dead_key.name)
    return Symbol(chr(code))


@cache
def firmware_layout(layout):
    """Returns {keycode number: list of 6 levels}. A level is a Symbol or None."""
    levels = {}
    for line in run("layout_dump", ""):
        number, keycode, *codes = map(int, line.split())
        if number == layout:
            levels[keycode] = [_decode(code) for code in codes]
    return levels
