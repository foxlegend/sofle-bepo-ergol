# SPDX-License-Identifier: GPL-2.0-or-later
"""Reads keymap.c: which keycode sits on which physical key of each layer."""

import json
import re
from dataclasses import dataclass
from functools import cache

from .paths import KEYMAP, QMK

KEY_COUNT = 60

# "Same as the base layer" and "nothing" in a keymap.
TRANSPARENT = "_______"
DISABLED = "XXXXXXX"


@dataclass(frozen=True)
class PhysicalKey:
    """A key of the Aurora Sofle v2. `x` and `y` are in key widths, from the top left corner."""

    row: int  # wiring: 0 to 4 on the left half, 5 to 9 on the right one
    column: int  # wiring: 0 next to the middle of the keyboard, 5 at the edge
    x: float
    y: float
    height: float

    @property
    def is_left(self):
        """Tells which half the key is on."""
        return self.row < 5


@cache
def physical_keys():
    """Returns the keys in the order of QMK's LAYOUT macro."""
    description = json.loads((QMK / "keyboards/splitkb/aurora/sofle_v2/rev1/keyboard.json").read_text())
    layout = description["layouts"]["LAYOUT"]["layout"]
    return [PhysicalKey(*key["matrix"], key["x"], key["y"], key.get("h", 1)) for key in layout]


@cache
def keycode_values():
    """Returns the number of every basic QMK keycode, long and short names alike."""
    values = {}
    text = (QMK / "quantum/keycodes.h").read_text()
    for name, value in re.findall(r"^\s+(KC_\w+)\s*=\s*(0x[0-9A-F]+|KC_\w+)", text, re.M):
        values[name] = int(value, 16) if value.startswith("0x") else values[value]
    return values


@cache
def _place_aliases():
    """Returns the names that stand for a plain keycode: bépo names, and fingers of the home row."""
    definition = r"^#\s*define (\w+)\s+(KC_\w+)\s*(?://.*)?$"
    bepo_names = re.findall(definition, (QMK / "quantum/keymap_extras/keymap_bepo.h").read_text(), re.M)
    finger_names = re.findall(definition, (KEYMAP / "keymap.c").read_text(), re.M)
    return dict(bepo_names + finger_names)


def keycode_of(name):
    """Returns the number of a plain keycode, or None for layer keys and the like."""
    return keycode_values().get(_place_aliases().get(name, name))


def _split_arguments(text):
    """Splits "A, B(C, D), E" at its outer commas."""
    arguments, depth, current = [], 0, ""
    for character in text:
        depth += (character == "(") - (character == ")")
        if character == "," and depth == 0:
            arguments.append(current.strip())
            current = ""
        else:
            current += character
    return [*arguments, current.strip()]


@cache
def layers():
    """Returns {layer name: names of its 60 keycodes}, for instance layers()["BEPO"]."""
    text = (KEYMAP / "keymap.c").read_text()
    # Quotes protect commas and parentheses that are characters: FIXED(',').
    text = text.replace("FIXED(',')", "FIXED(comma)")
    found = {
        name: [key.replace("comma", "','") for key in _split_arguments(body)]
        for name, body in re.findall(r"\[LAYER_(\w+)\] = LAYOUT\((.*?)\n    \),", text, re.S)
    }
    assert found and all(len(keys) == KEY_COUNT for keys in found.values()), "keymap.c changed shape"
    return found


def find_key(layer, name):
    """Returns the physical key that carries a keycode, given by its name in keymap.c."""
    return physical_keys()[layers()[layer].index(name)]


def character_keys(layer):
    """Returns {keycode number: physical key} for the plain keycodes of a layer."""
    keys = {}
    for key, name in zip(physical_keys(), layers()[layer], strict=True):
        if keycode_of(name):
            keys.setdefault(keycode_of(name), key)
    return keys
