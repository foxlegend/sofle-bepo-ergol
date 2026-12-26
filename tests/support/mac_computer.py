# SPDX-License-Identifier: GPL-2.0-or-later
"""A simulated Mac. Its layouts come from CLDR, where Unicode published those of macOS."""

import re
from dataclasses import dataclass
from functools import cache
from html import unescape

from tools.common.keymap_file import keycode_values
from tools.common.paths import CLDR_MAC_LAYOUTS

from .computer import ALT, CTRL, GUI, RIGHT_ALT, SHIFT, Computer, HostCharacter, HostLayout, UnicodeInput
from .reference_layouts import KEY_ROWS
from .windows_computer import read_bepo

_FILES = {HostLayout.US: "en-t-k0-osx.xml", HostLayout.AZERTY: "fr-t-k0-osx.xml"}

# CLDR names of the keys that are not in a row. E00 is the key above Tab when macOS believes that the
# keyboard is an ANSI one, which it has to be told, see the README of the keymap.
_LONE_KEYS = {"E00": ("GRV",), "B00": ("NUBS",), "D13": ("BSLS", "NUHS"), "A03": ("SPC",)}

# Each line: Shift, Option, and how CLDR names that combination.
_LEVELS = ((False, False, ""), (True, False, "shift+caps?"), (False, True, "opt"), (True, True, "opt+shift+"))


@cache
def _keycodes_by_cldr_name():
    """Returns {"D01": (number of KC_Q,)...}."""
    names = dict(_LONE_KEYS)
    for row, keys in zip("EDCB", KEY_ROWS.values(), strict=True):
        names |= {f"{row}{rank:02}": (key,) for rank, key in enumerate(keys.split(), 1)}
    return {name: tuple(keycode_values()[f"KC_{key}"] for key in keys) for name, keys in names.items()}


def _decode(text):
    """Reads a character of CLDR, where some are written \\u{22}."""
    return re.sub(r"\\u\{(\w+)\}", lambda match: chr(int(match[1], 16)), unescape(text))


@cache
def _read_file(name):
    """Returns the map of the keys, and {accent + letter: result}."""
    text = (CLDR_MAC_LAYOUTS / name).read_text()
    accents = {_decode(source): _decode(result) for source, result in re.findall(r'from="([^"]+)" to="([^"]+)"', text)}
    dead_signs = {source[0] for source in accents}
    maps = re.findall(r'<keyMap(?: modifiers="([^"]*)")?>(.*?)</keyMap>', text, re.S)
    layout = {}
    for shift, option, start in _LEVELS:
        body = next(body for names, body in maps if (names.startswith(start) if start else not names))
        for key, character, option_text in re.findall(r'iso="(\w+)" to="([^"]*)"([^>]*)/>', body):
            character = _decode(character)
            is_dead = character in dead_signs and 'transform="no"' not in option_text
            for keycode in _keycodes_by_cldr_name()[key]:
                layout[keycode, shift, option] = HostCharacter(character, is_dead)
    return layout, accents


@cache
def mac_layout(layout):
    """Returns {(keycode, shift, option): HostCharacter} and the rules of the accents."""
    if layout == HostLayout.BEPO:  # to be installed on a Mac: only the plain keys are simulated
        _, accents = _read_file(_FILES[HostLayout.AZERTY])
        straight = {source.replace("´", "'"): result for source, result in accents.items()}
        return read_bepo(), {source: result for source, result in straight.items() if not source.endswith(" ")}
    return _read_file(_FILES[layout])


def mac_characters(layout):
    """Lists the characters that a layout can type, alone or with one dead key."""
    keys, accents = mac_layout(layout)
    dead_signs = {key.character for key in keys.values() if key.is_dead}
    combined = {result for source, result in accents.items() if source[0] in dead_signs}
    return {key.character for key in keys.values() if not key.is_dead} | combined


@dataclass
class MacComputer(Computer):
    """macOS. With the hexadecimal input, the layout is "Unicode Hex Input": US, with codes on Option."""

    _code: str = ""  # digits typed while Option is held

    def _change_modifiers(self, modifiers):
        """A code must be complete when Option goes up."""
        if not modifiers & (ALT | RIGHT_ALT):
            assert not self._code, f"incomplete code {self._code}"

    def _press(self, keycode, modifiers):
        """A key went down."""
        shift, option = bool(modifiers & SHIFT), bool(modifiers & (ALT | RIGHT_ALT))
        layout, _ = mac_layout(self.host.layout)
        if modifiers & (CTRL | GUI):
            self.shortcuts.append((modifiers, layout[keycode, shift, option].character))
        elif option and self.unicode_input == UnicodeInput.HEX:
            self._add_digit(layout[keycode, False, False].character)
        elif modifiers & ALT:  # left Option, as in Option + F: our keyboard uses the right one for signs
            self.shortcuts.append((modifiers, layout[keycode, shift, False].character))
        elif keycode == keycode_values()["KC_ENTER"]:
            self.text += "\n"
        else:
            self._type(layout.get((keycode, shift, option), HostCharacter(f"<{keycode}>")))

    def _add_digit(self, digit):
        """Adds a digit to a code. The fourth one writes the character."""
        assert digit in "0123456789abcdef", f"{digit} in a code"
        self._code += digit
        if len(self._code) == 4:
            self.text += chr(int(self._code, 16))
            self._code = ""

    def _type(self, typed):
        """Writes a character, after combining it with a pending accent."""
        accent, self.pending_accent = self.pending_accent, None
        if accent:
            _, accents = mac_layout(self.host.layout)
            self.text += accents.get(accent + typed.character, accent + typed.character)
        elif typed.is_dead:
            self.pending_accent = typed.character
        else:
            self.text += typed.character
