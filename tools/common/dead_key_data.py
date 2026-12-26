# SPDX-License-Identifier: GPL-2.0-or-later
"""What each dead key gives with each letter, from kalamine and X.Org."""

import re
import unicodedata
from dataclasses import dataclass
from functools import cache

import yaml

from .paths import KALAMINE, X11_COMPOSE

# Same order as `enum dead_key` in characters.h. The names are those of X11.
KALAMINE_NAMES = [
    *("circumflex", "acute", "grave", "diaeresis", "tilde", "cedilla", "abovering", "caron", "stroke", "macron"),
    *("breve", "ogonek", "abovedot", "doubleacute", "belowcomma", "belowdot", "greek", "currency"),
]

# Dead keys of bépo that kalamine does not have, with the combining character that shows them.
X11_ONLY = {"horn": "\u031b", "hook": "\u0309"}


@dataclass(frozen=True)
class DeadKey:
    """A dead key and everything it can do."""

    name: str
    pairs: tuple  # of (letter, result)
    then_space: str  # typed when a space follows, in Ergo-L
    sign: str  # typed when the dead key is pressed twice


def _from_kalamine(entry):
    """Converts an entry of kalamine's dead_keys.yaml."""
    letters, results = str(entry["base"]), str(entry["alt"])
    if len(letters) != len(results):  # some letters are written as two combined characters
        letters, results = (unicodedata.normalize("NFC", text) for text in (letters, results))
    pairs = tuple(zip(letters, results, strict=True))
    assert all(ord(character) < 0x10000 for pair in pairs for character in pair), "character_t is 16 bits wide"
    return DeadKey(entry["name"], pairs, str(entry["alt_space"]), str(entry["alt_self"]))


def _from_x11(name, combining_character):
    """Reads a dead key in X.Org's Compose table."""
    compose = X11_COMPOSE.read_text(errors="ignore")
    pairs = re.findall(rf'^<dead_{name}> +<([A-Za-z])>\s*:\s*"(.)"', compose, re.M)
    return DeadKey(name, tuple(sorted(pairs)), combining_character, combining_character)


@cache
def dead_keys():
    """Returns every dead key, in the order of `enum dead_key`."""
    entries = {
        entry["name"]: entry for entry in yaml.safe_load((KALAMINE / "kalamine/data/dead_keys.yaml").read_text())
    }
    return [_from_kalamine(entries[name]) for name in KALAMINE_NAMES] + [_from_x11(*item) for item in X11_ONLY.items()]
