# SPDX-License-Identifier: GPL-2.0-or-later
"""A simulated Mac. Its layouts come from CLDR, where Unicode published those of macOS."""

import re
from dataclasses import dataclass
from functools import cache
from html import unescape

from tools.common.keymap_file import keycode_values
from tools.common.paths import CLDR_MAC_LAYOUTS

from .computer import ALT, CTRL, GUI, RIGHT_ALT, SHIFT, Computer, HostCharacter, HostLayout, UnicodeInput
from .installed_layouts import InstalledLayout, bepo_1_1, ergol_driver
from .reference_layouts import KEY_ROWS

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
    """Returns a layout of a Mac, as an `InstalledLayout`."""
    if layout == HostLayout.BEPO:
        return bepo_1_1()
    if layout == HostLayout.ERGOL:
        return ergol_driver()
    return InstalledLayout(*_read_file(_FILES[layout]), {})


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
        layout = mac_layout(self.host.layout).keys
        if modifiers & (CTRL | GUI):
            self.shortcuts.append((modifiers, layout[keycode, shift, option].character))
        elif keycode == keycode_values()["KC_CAPS"]:
            self.caps_lock = not self.caps_lock
        elif option and self.unicode_input == UnicodeInput.HEX:
            self._add_digit(layout[keycode, False, False].character)
        elif modifiers & ALT:  # left Option, as in Option + F: our keyboard uses the right one for signs
            self.shortcuts.append((modifiers, layout[keycode, shift, False].character))
        elif keycode == keycode_values()["KC_ENTER"]:
            self.text += "\n"
        else:
            typed = layout.get((keycode, shift, option), HostCharacter(f"<{keycode}>"))
            self._type(self.apply_caps_lock(typed))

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
        pair, layout = (accent or "") + typed.character, mac_layout(self.host.layout)
        if accent and pair in layout.chains:
            self.pending_accent = layout.chains[pair]
        elif accent:
            self.text += layout.accents.get(pair, pair)
        elif typed.is_dead:
            self.pending_accent = typed.character
        else:
            self.text += typed.character
