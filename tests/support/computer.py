# SPDX-License-Identifier: GPL-2.0-or-later
"""A simulated computer: reads the reports of the keyboard and writes the text they produce."""

import re
import unicodedata
from dataclasses import dataclass, field
from enum import IntEnum
from functools import cache

from tools.common.keymap_file import keycode_values
from tools.common.paths import QMK

from .reference_layouts import standard_bepo

# Bits of the modifiers in a USB report.
CTRL, ALT, RIGHT_ALT = 0x11, 0x04, 0x40
SHIFT, GUI = 0x22, 0x88


class Host(IntEnum):
    """Layouts of the computer. Same values as `host_layout_t`."""

    US_INTERNATIONAL = 0
    AZERTY = 1
    BEPO = 2


class UnicodeInput(IntEnum):
    """Ways to type any character. Same values as `unicode_input_t`."""

    OFF = 0
    WINCOMPOSE = 1
    WINDOWS = 2


@dataclass(frozen=True)
class HostCharacter:
    """What a key of the computer's layout gives."""

    character: str
    is_dead: bool = False


# Combining characters of the computer's dead keys. US International uses ' and " as accents.
_COMBINING = {"^": "\u0302", "'": "\u0301", "`": "\u0300", '"': "\u0308", "¨": "\u0308", "~": "\u0303"}

# Dead keys of standard bépo that Windows also has.
_BEPO_DEAD_KEYS = {
    "dead_circumflex": "^",
    "dead_acute": "'",
    "dead_grave": "`",
    "dead_diaeresis": "¨",
    "dead_tilde": "~",
}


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


def _read_bepo():
    """Rebuilds bépo as a layout of the computer."""
    layout = {}
    for keycode, levels in standard_bepo().items():
        for level, character in enumerate(levels):
            place = keycode, bool(level & 1), bool(level & 2)
            if character in _BEPO_DEAD_KEYS:
                layout[place] = HostCharacter(_BEPO_DEAD_KEYS[character], is_dead=True)
            elif character and len(character) == 1:
                layout[place] = HostCharacter(character)
    return layout


@cache
def host_layout(host):
    """Returns {(keycode, shift, altgr): HostCharacter} for a computer."""
    if host == Host.US_INTERNATIONAL:
        return _read_qmk_header("keymap_us_international.h")
    if host == Host.AZERTY:
        return _read_qmk_header("keymap_french.h")
    return _read_bepo()


def is_windows_1252(character):
    """Tells whether Alt+0nnn can type a character."""
    try:
        character.encode("cp1252")
        return True
    except UnicodeEncodeError:
        return False


@dataclass
class Computer:
    """Follows the reports of the keyboard, as Windows would."""

    host: Host
    unicode_input: UnicodeInput = UnicodeInput.OFF
    num_lock: bool = True

    text: str = ""
    shortcuts: list = field(default_factory=list)  # of (modifiers, character)
    modifiers: int = 0  # held at the moment
    keys: frozenset = frozenset()  # held at the moment
    pending_accent: str | None = None

    _alt_code: str | None = None  # digits typed while Alt is held
    _compose: str | None = None  # characters typed since WinCompose's key

    def read_report(self, modifiers, keys):
        """Takes a USB report into account."""
        if self.modifiers & ALT and not modifiers & ALT:
            self._finish_alt_code()
        if modifiers & ALT and not self.modifiers & ALT:
            self._alt_code = ""
        for keycode in keys:
            if keycode not in self.keys:
                self._press(keycode, modifiers)
        self.modifiers, self.keys = modifiers, frozenset(keys)

    def _finish_alt_code(self):
        """Alt was released: types the character whose code was typed meanwhile."""
        code, self._alt_code = self._alt_code, None
        if not code:
            return
        if code[0] == "+":
            assert self.unicode_input == UnicodeInput.WINDOWS and len(code) == 5, code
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
            self._alt_code += host_layout(self.host)[keycode, False, False].character
        elif keycode == names["KC_NUM_LOCK"]:
            self.num_lock = not self.num_lock
        elif keycode == names["KC_SCROLL_LOCK"] and self.unicode_input == UnicodeInput.WINCOMPOSE:
            self._compose = ""
        elif keycode == names["KC_ENTER"]:
            self._press_enter()
        elif modifiers & (CTRL | ALT | GUI):
            found = host_layout(self.host).get((keycode, shift, altgr), HostCharacter("?"))
            self.shortcuts.append((modifiers, found.character))
        else:
            # A key without a character shows as <number>, so that the test fails with a clue.
            self._type(host_layout(self.host).get((keycode, shift, altgr), HostCharacter(f"<{keycode}>")))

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
        if accent:
            self._write(self._combine(accent, typed))
        elif typed.is_dead:
            self.pending_accent = typed.character
        else:
            self._write(typed.character)

    @staticmethod
    def _combine(accent, typed):
        """Applies an accent of the computer's layout, as Windows does."""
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

    def start_case(self):
        """Forgets the text and shortcuts, not what is held."""
        self.text, self.shortcuts = "", []
