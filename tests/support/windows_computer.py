# SPDX-License-Identifier: GPL-2.0-or-later
"""A simulated Windows PC. The usual layouts come from QMK's lists of their characters."""

import re
import unicodedata
from dataclasses import dataclass
from functools import cache

from tools.common.keymap_file import keycode_values
from tools.common.paths import QMK

from .computer import ALT, CTRL, GUI, RIGHT_ALT, SHIFT, Computer, HostCharacter, HostLayout, UnicodeInput
from .installed_layouts import ergol_driver, windows_11_azerty, windows_11_bepo

# Combining characters of the computer's dead keys. US International uses ' and " as accents.
_COMBINING = {"^": "\u0302", "'": "\u0301", "`": "\u0300", '"': "\u0308", "¨": "\u0308", "~": "\u0303"}


def _parse_header_line(line, places):
    """Reads a line such as `#define FR_TILD ALGR(FR_EACU) // ~ (dead)`.

    `places` maps the names met so far to (keycode, shift, altgr), and receives the new one.
    Returns (place, character, is_dead), or None for the other lines.
    """
    match = re.match(r"#define (\w+)\s+(\S+)\s*// (.*)$", line)
    if not match:
        return None
    name, expression, comment = match.groups()
    base = re.sub(r"S\(|ALGR\(|\)", "", expression)
    keycode, shift, altgr = places.get(base) or (keycode_values()[base], False, False)
    place = keycode, shift or "S(" in expression, altgr or "ALGR(" in expression
    places[name] = place
    character = comment.replace("(dead)", "").replace("(backslash)", "\\").strip()
    return place, character, "(dead)" in comment


def _read_qmk_header(file_name):
    """Rebuilds a layout of Windows from QMK's list of its characters."""
    is_us = "us_international" in file_name
    places, layout = {}, {}
    for line in (QMK / "quantum/keymap_extras" / file_name).read_text().splitlines():
        parsed = _parse_header_line(line, places)
        if not parsed:
            continue
        place, character, is_dead = parsed
        keycode, shift, altgr = place
        if is_us and is_dead:  # the header names the accent, the key bears the straight sign
            character = {"´": "'", "¨": '"'}.get(character, character)
        # The header gives capitals only, for keys where Shift does the rest.
        is_letter_pair = character.isupper() and not shift and (is_us or character.isascii())
        if is_letter_pair:
            layout[place] = HostCharacter(character.lower())
            layout.setdefault((keycode, True, altgr), HostCharacter(character))
        elif not (character.isupper() and place in layout):
            layout[place] = HostCharacter(character, is_dead)
    space = keycode_values()["KC_SPACE"]
    layout[space, False, False] = layout[space, True, False] = HostCharacter(" ")
    return layout


# The layouts described by their own driver.
_INSTALLED = {
    HostLayout.BEPO: windows_11_bepo,
    HostLayout.ERGOL: ergol_driver,
    HostLayout.AZERTY_STANDARD: windows_11_azerty,
}


@cache
def _usual_layout(layout):
    """Returns the layout of a Windows PC as it is sold."""
    return _read_qmk_header({HostLayout.US: "keymap_us_international.h", HostLayout.AZERTY: "keymap_french.h"}[layout])


def windows_layout(layout):
    """Returns {(keycode, shift, altgr): HostCharacter} for a layout of Windows."""
    return _INSTALLED[layout]().keys if layout in _INSTALLED else _usual_layout(layout)


def windows_characters(layout):
    """Lists what a layout can type. Alt codes come in addition, and do for the usual accents."""
    if layout in _INSTALLED:
        return _INSTALLED[layout]().characters()
    return {key.character for key in _usual_layout(layout).values() if not key.is_dead}


def is_windows_1252(character):
    """Tells whether Alt+0nnn can type a character."""
    try:
        character.encode("cp1252")
        return True
    except UnicodeEncodeError:
        return False


@dataclass
class WindowsComputer(Computer):
    """Windows, with its Alt codes and, if chosen, WinCompose or the hexadecimal input."""

    num_lock: bool = True

    _alt_code: str | None = None  # digits typed while Alt is held
    _compose: str | None = None  # characters typed since WinCompose's key

    @property
    def layout(self):
        """What each key gives."""
        return windows_layout(self.host.layout)

    def _change_modifiers(self, modifiers):
        """Alt codes start when Alt goes down, and end when it goes up."""
        if self.modifiers & ALT and not modifiers & ALT:
            self._finish_alt_code()
        if modifiers & ALT and not self.modifiers & ALT:
            self._alt_code = ""

    def _finish_alt_code(self):
        """Alt was released: types the character whose code was typed meanwhile."""
        code, self._alt_code = self._alt_code, None
        if not code:
            return
        if code[0] == "+":
            assert self.unicode_input == UnicodeInput.HEX and len(code) == 5, code
            self._write(chr(int(code[1:], 16)))
        else:
            assert code[0] == "0", f"Alt+{code} would use another code page"
            self._write(bytes([int(code)]).decode("cp1252"))

    def _press(self, keycode, modifiers):
        """A key went down."""
        names = keycode_values()
        shift, altgr = bool(modifiers & SHIFT), bool(modifiers & RIGHT_ALT)
        keypad_digit = keycode - names["KC_KP_1"] + 1 if names["KC_KP_1"] <= keycode <= names["KC_KP_9"] else 0

        if modifiers & ALT and self.num_lock and (keypad_digit or keycode == names["KC_KP_0"]):
            self._alt_code += str(keypad_digit)
        elif modifiers & ALT and keycode == names["KC_KP_PLUS"]:
            self._alt_code = "+"
        elif modifiers & ALT and self._alt_code.startswith("+"):
            self._alt_code += self.layout[keycode, False, False].character
        elif keycode == names["KC_CAPS"]:
            self.caps_lock = not self.caps_lock
        elif keycode == names["KC_NUM_LOCK"]:
            self.num_lock = not self.num_lock
        elif keycode == names["KC_SCROLL_LOCK"] and self.unicode_input == UnicodeInput.WINCOMPOSE:
            self._compose = ""
        elif keycode == names["KC_ENTER"]:
            self._press_enter()
        elif modifiers & (CTRL | ALT | GUI):
            found = self.layout.get((keycode, shift, altgr), HostCharacter("?"))
            self.shortcuts.append((modifiers, found.character))
        else:
            # A key without a character shows as <number>, so that the test fails with a clue.
            typed = self.layout.get((keycode, shift, altgr), HostCharacter(f"<{keycode}>"))
            self._type(self.apply_caps_lock(typed))

    def _press_enter(self):
        """Ends a WinCompose sequence, or a line."""
        if self._compose is None:
            self.text += "\n"
            return
        code, self._compose = self._compose, None
        assert code[0] == "u", code
        self.text += chr(int(code[1:], 16))

    def _type(self, typed):
        """Writes a character, after combining it with a pending accent."""
        accent, self.pending_accent = self.pending_accent, None
        if accent and self.host.layout in _INSTALLED:
            self._apply_driver(accent + typed.character)
        elif accent:
            self._write(self._combine(accent, typed))
        elif typed.is_dead:
            self.pending_accent = typed.character
        else:
            self._write(typed.character)

    def _apply_driver(self, pair):
        """Applies an accent of bépo or Ergo-L."""
        driver = _INSTALLED[self.host.layout]()
        if pair in driver.chains:
            self.pending_accent = driver.chains[pair]
        else:
            self._write(driver.accents.get(pair, pair))

    @staticmethod
    def _combine(accent, typed):
        """Applies an accent of the usual layouts."""
        if typed.character == " ":
            return accent
        if accent == "'" and typed.character in "cC":
            return "ç" if typed.character == "c" else "Ç"
        combined = unicodedata.normalize("NFC", typed.character + _COMBINING[accent])
        return combined if len(combined) == 1 and not typed.is_dead else accent + typed.character

    def _write(self, text):
        """Adds text to the document, or to the WinCompose sequence."""
        if self._compose is None:
            self.text += text
        else:
            self._compose += text
