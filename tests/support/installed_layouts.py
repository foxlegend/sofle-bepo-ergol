# SPDX-License-Identifier: GPL-2.0-or-later
"""Bépo and Ergo-L as people install them on Windows and macOS, from the drivers themselves.

Linux needs none of this: libxkbcommon reads its own.
"""

import re
import sys
from functools import cache
from pathlib import Path
from typing import NamedTuple

from tools.common.keymap_file import keycode_values
from tools.common.paths import ERGOL, KALAMINE, X11_COMPOSE

from .computer import HostCharacter
from .reference_layouts import characters_by_keysym, standard_bepo, standard_bepo_1_1

# X11 names of the dead keys of bépo, by their sign. The others have no equivalent.
_X11_NAMES = {
    **{"´": "acute", "`": "grave", "^": "circumflex", "¨": "diaeresis", "~": "tilde", "¸": "cedilla"},
    **{"˚": "abovering", "ˇ": "caron", "˘": "breve", "¯": "macron", "˛": "ogonek", "˙": "abovedot"},
    **{".": "belowdot", ",": "belowcomma", "/": "stroke", "µ": "greek", "¤": "currency", "˝": "doubleacute"},
}
_SPECIAL_NAMES = {"SPACE": " ", "NBSP": "\u00a0", "NNBSP": "\u202f", "NBH": "\u2011"}

# Scan codes of a KLC file, and the QMK keycodes at the same places.
_SCAN_CODE_ROWS = {
    0x02: "1 2 3 4 5 6 7 8 9 0 MINS EQL",
    0x10: "Q W E R T Y U I O P LBRC RBRC",
    0x1E: "A S D F G H J K L SCLN QUOT GRV",
    0x2B: "BSLS Z X C V B N M COMM DOT SLSH",
}
_LONE_SCAN_CODES = {0x39: "SPC", 0x56: "NUBS"}


class InstalledLayout(NamedTuple):
    """What a driver does."""

    keys: dict  # {(keycode, shift, altgr): HostCharacter}
    accents: dict  # {sign of the dead key + character: result}
    chains: dict  # {sign + sign of another dead key: sign of the one that replaces both}, such as ★ ★ = ¨

    def characters(self):
        """Lists what the layout can type, alone or with one dead key."""
        direct = {key.character for key in self.keys.values() if not key.is_dead}
        dead_signs = {key.character for key in self.keys.values() if key.is_dead} | set(self.chains.values())
        combined = {
            result for (sign, letter), result in self.accents.items() if sign in dead_signs and letter in direct
        }
        return direct | combined


def _with_iso_name(keys):
    """The key right of the letters has two names in QMK: adds the second one."""
    backslash, iso_name = keycode_values()["KC_BSLS"], keycode_values()["KC_NUHS"]
    return keys | {(iso_name, *place): key for (code, *place), key in keys.items() if code == backslash}


@cache
def _compose_rules():
    """Reads what each dead key gives in X.Org: {sign + character: result}."""
    signs = {name: sign for sign, name in _X11_NAMES.items()}
    rules = {}
    pattern = r'^<dead_(\w+)>\s+<(\w+)>\s*:\s*"(.)"'
    for name, symbol, result in re.findall(pattern, X11_COMPOSE.read_text(errors="ignore"), re.M):
        character = symbol if len(symbol) == 1 else characters_by_keysym().get(symbol)
        if name in signs and character:
            rules[signs[name] + character] = result
    return rules | {f"{sign} ": sign for sign in _X11_NAMES}


def _read_levels(keycode, names):
    """Converts the four signs of a key, as written in the text files, to {place: HostCharacter}."""
    return {
        (keycode, bool(level & 1), bool(level & 2)): HostCharacter(_SPECIAL_NAMES.get(name, name[0]), len(name) == 2)
        for level, name in enumerate(names)
        if name != "none"
    }


def _read_rows(file_name):
    """Yields the rows of a text file that describes a layout of Windows 11."""
    for line in (Path(__file__).parent / file_name).read_text().splitlines():
        if not line.startswith(";"):
            yield line.split(" ")


@cache
def windows_11_bepo():
    """The bépo that comes with Windows 11, as its file defines it."""
    # The rows do not name the keys: standard bépo tells where each letter is.
    keycodes = {levels[0]: keycode for keycode, levels in standard_bepo().items()}
    keycodes |= {"’": keycodes["'"], "^@": keycodes["dead_circumflex"], "SPACE": keycodes[" "]}
    keys = {}
    for names in _read_rows("windows_11_bepo.txt"):
        keys |= _read_levels(keycodes[names[0]], names)
    return InstalledLayout(_with_iso_name(keys), _compose_rules(), {})


@cache
def windows_11_azerty():
    """The new AZERTY that comes with Windows 11, as its file defines it."""
    keys = {}
    for key, *names in _read_rows("windows_11_azerty.txt"):
        keys |= _read_levels(keycode_values()[f"KC_{key}"], names)
    return InstalledLayout(_with_iso_name(keys), _compose_rules(), {})


@cache
def bepo_1_1():
    """Bépo 1.1 as X.Org publishes it, for the driver of bepo.fr on a Mac."""
    signs = {f"dead_{name}": sign for sign, name in _X11_NAMES.items()}
    keys = {}
    for keycode, levels in standard_bepo_1_1().items():
        for level, name in enumerate(levels):
            place = keycode, bool(level & 1), bool(level & 2)
            if name in signs:
                keys[place] = HostCharacter(signs[name], is_dead=True)
            elif name and len(name) == 1:
                keys[place] = HostCharacter(name)
    return InstalledLayout(_with_iso_name(keys), _compose_rules(), {})


def _ergol_driver_source():
    """Generates the source of the Windows driver of Ergo-L, with the tool its authors use."""
    if str(KALAMINE) not in sys.path:
        sys.path.append(str(KALAMINE))
    from kalamine.generators.klc import klc
    from kalamine.layout import KeyboardLayout, load_layout

    return klc(KeyboardLayout(load_layout(ERGOL / "keymaps/fr/ergol.toml")))


def _decode(code):
    """Reads a character of a KLC file: itself, or its hexadecimal code."""
    return code if len(code) == 1 else chr(int(code, 16))


@cache
def ergol_driver():
    """Ergo-L as its driver for Windows defines it. The one for macOS comes from the same source."""
    keycodes = {code: keycode_values()[f"KC_{name}"] for code, name in _LONE_SCAN_CODES.items()}
    for first, names in _SCAN_CODE_ROWS.items():
        keycodes |= {first + rank: keycode_values()[f"KC_{name}"] for rank, name in enumerate(names.split())}

    source = _ergol_driver_source()
    keys = {}
    for scan_code, columns in re.findall(r"^([0-9a-f]{2})\t\w+\t\d\t(.+?)\t//", source, re.M):
        if int(scan_code, 16) not in keycodes:
            continue
        plain, shifted, _, _, altgr, altgr_shifted = columns.split("\t")
        for level, code in enumerate((plain, shifted, altgr, altgr_shifted)):
            if code != "-1":
                place = keycodes[int(scan_code, 16)], bool(level & 1), bool(level & 2)
                keys[place] = HostCharacter(_decode(code.rstrip("@")), code.endswith("@"))

    accents, chains = {}, {}
    for section in source.split("\nDEADKEY\t")[1:]:
        sign, *rules = section.split("//}}}")[0].splitlines()
        for rule in rules:
            letter, result = rule.split("\t")[:2]
            pair = _decode(sign) + _decode(letter)
            if result.endswith("@"):
                chains[pair] = _decode(result.rstrip("@"))
            elif letter != sign:  # an accent typed twice gives its sign: the keyboard finds easier ways
                accents[pair] = _decode(result)
    return InstalledLayout(_with_iso_name(keys), accents, chains)
