# SPDX-License-Identifier: GPL-2.0-or-later
"""Assertions shared by the typing tests."""

import unittest

from tools.common.simulator import KEYBOARD

from .computer import Host, UnicodeInput, host_layout, is_windows_1252
from .session import play

# Computers that need a translation, whatever the user types in.
FOREIGN_HOSTS = (Host.US_INTERNATIONAL, Host.AZERTY)

# Sent instead of a character that only Unicode input can type.
REPLACEMENTS = {
    **{"\u202f": "\u00a0", "\u2011": "-"},  # narrow no-break space, no-break hyphen
    **{"≤": "<=", "≥": ">=", "≠": "!=", "−": "-", "′": "'", "″": '"'},
    **{"ĳ": "ij", "Ĳ": "IJ", "ẞ": "SS"},
    **dict(zip("₀₁₂₃₄₅₆₇₈₉", "0123456789", strict=True)),
    **{small: f"^{plain}" for small, plain in zip("⁰⁴⁵⁶⁷⁸⁹⁺⁻⁼⁽⁾", "0456789+-=()", strict=True)},
}


def expected_text(character, host, unicode_input):
    """Returns what the computer should receive for a character of the user's layout."""
    is_on_a_key = any(key.character == character and not key.is_dead for key in host_layout(host).values())
    if unicode_input != UnicodeInput.OFF or is_windows_1252(character) or is_on_a_key:
        return character
    return REPLACEMENTS.get(character, "")


class TypingTestCase(unittest.TestCase):
    """Test case that compares what was typed with what should have been."""

    maxDiff = None

    def assert_typed(self, host, layout, cases, *, program=KEYBOARD, unicode_input=UnicodeInput.OFF, num_lock=True):
        """Plays {name: (script, expected)}, where `expected` is a text or a list of shortcuts.

        A shortcut is (modifiers, character). After each case, nothing may stay pressed and no
        accent may be pending on the computer.
        """
        scripts = {name: script for name, (script, _) in cases.items()}
        results = play(host, layout, scripts, program=program, unicode_input=unicode_input, num_lock=num_lock)
        for name, (_, expected) in cases.items():
            computer = results[name]
            with self.subTest(case=name, host=host.name, layout=layout.name, unicode_input=unicode_input.name):
                wants_text = isinstance(expected, str)
                self.assertEqual(computer.text, expected if wants_text else "")
                self.assertEqual(computer.shortcuts, [] if wants_text else expected)
                self.assertEqual((computer.modifiers, computer.keys), (0, frozenset()), "something stays pressed")
                self.assertIsNone(computer.pending_accent)
