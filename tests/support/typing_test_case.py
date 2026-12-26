# SPDX-License-Identifier: GPL-2.0-or-later
"""Assertions shared by the typing tests."""

import unittest
from functools import cache

from tools.common.simulator import KEYBOARD

from .computer import Host, System, UnicodeInput
from .linux_computer import linux_characters
from .mac_computer import mac_layout
from .session import play
from .windows_computer import is_windows_1252, windows_characters

# Every useful pair (computer, way of typing rare characters).
EVERY_SETTING = [(host, unicode_input) for host in Host for unicode_input in host.unicode_inputs()]

# Sent instead of a character that the computer can't receive.
REPLACEMENTS = {
    **{"\u202f": "\u00a0", "\u00a0": " ", "\u2011": "-"},  # no-break spaces and hyphen
    **{"≤": "<=", "≥": ">=", "≠": "!=", "¬": "!", "±": "+/-", "−": "-", "×": "x", "÷": "/", "‰": "0/00"},
    **{"–": "-", "—": "--", "…": "...", "•": "*", "·": ".", "¦": "|", "©": "(c)", "®": "(r)", "™": "(tm)"},
    **{"′": "'", "″": '"', "´": "'", "¨": '"', "‚": ",", "„": '"', "‘": "'", "’": "'", "“": '"', "”": '"'},
    **{"«": "<<", "»": ">>", "‹": "<", "›": ">", "¼": "1/4", "½": "1/2", "¾": "3/4"},
    **{"œ": "oe", "Œ": "OE", "æ": "ae", "Æ": "AE", "ß": "ss", "ẞ": "SS", "ĳ": "ij", "Ĳ": "IJ"},
    **{"ſ": "s", "ª": "a", "º": "o"},
    **dict(zip("₀₁₂₃₄₅₆₇₈₉", "0123456789", strict=True)),
    **{small: f"^{plain}" for small, plain in zip("⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻⁼⁽⁾", "0123456789+-=()", strict=True)},
}


@cache
def _characters_of(host):
    """Lists what a computer can receive without Unicode input."""
    if host.system == System.LINUX:
        return linux_characters(host.layout)
    if host == Host.MACOS_BEPO:  # the keyboard only relies on what the two versions of bépo 1.1 have in common
        return mac_layout(host.layout).characters() & windows_characters(host.layout)
    if host.system == System.MACOS:
        return mac_layout(host.layout).characters()
    return windows_characters(host.layout)


def expected_text(text, host, unicode_input=UnicodeInput.OFF):
    """Returns what the computer should receive when the user types a text."""

    def expected_character(character):
        """Same thing for one character."""
        has_alt_code = host.system == System.WINDOWS and is_windows_1252(character)
        if unicode_input != UnicodeInput.OFF or has_alt_code or character in _characters_of(host):
            return character
        replacement = REPLACEMENTS.get(character, "")
        return expected_text(replacement, host, unicode_input)

    return "".join(map(expected_character, text))


class TypingTestCase(unittest.TestCase):
    """Test case that compares what was typed with what should have been."""

    maxDiff = None

    def assert_typed(self, host, layout, cases, *, program=KEYBOARD, unicode_input=UnicodeInput.OFF, **locks):
        """Plays {name: (script, expected)}, where `expected` is a text or a list of shortcuts.

        A shortcut is (modifiers, character) as on a PC: on a Mac, Ctrl and Command trade places. After
        each case, nothing may stay pressed and no accent may be pending on the computer.
        """
        scripts = {name: script for name, (script, _) in cases.items()}
        results = play(host, layout, scripts, program=program, unicode_input=unicode_input, **locks)
        for name, (_, expected) in cases.items():
            computer = results[name]
            with self.subTest(case=name, host=host.name, layout=layout.name, unicode_input=unicode_input.name):
                wants_text = isinstance(expected, str)
                self.assertEqual(computer.text, expected if wants_text else "")
                self.assertEqual(computer.shortcuts, [] if wants_text else [host.shortcut(*pair) for pair in expected])
                self.assertEqual((computer.modifiers, computer.keys), (0, frozenset()), "something stays pressed")
                self.assertIsNone(computer.pending_accent)
