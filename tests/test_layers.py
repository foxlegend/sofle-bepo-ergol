# SPDX-License-Identifier: GPL-2.0-or-later
"""The thumb keys and the layers they open."""

import itertools

from tools.common.keymap_file import find_key
from tools.common.simulator import reports, run, tap, wait

from .support.computer import Host
from .support.typing_test_case import TypingTestCase, expected_text
from .support.typist import (
    ALT,
    ALTGR,
    ESCAPE,
    NAVIGATION,
    NUMBERS,
    SPACE,
    THUMB_SHIFT,
    Layout,
    Typist,
    keycode,
)

# Keycodes of the number pad, and what they type.
NUMBER_PAD = {f"FIXED('{character}')": character for character in "7894561230+-*/,.=%"} | {"FIX_EURO": "€"}

PAUSE = wait(300)
FORGOTTEN = wait(2400)


class ThumbKeysTest(TypingTestCase):
    """Keys that do one thing when tapped and another when held."""

    def test_bepo(self):
        """Real sequences, with fast and overlapping presses."""
        user = Typist(Layout.BEPO)
        shift = user.tap(THUMB_SHIFT)
        seven, four = (tap(find_key("NUMBERS", f"FIXED('{digit}')")) for digit in "74")
        altgr = user.tap(ALTGR)
        rolled_altgr = user.press(ALTGR) + user.press(SPACE) + user.release(ALTGR) + user.release(SPACE)
        rolled_shift = user.press(THUMB_SHIFT) + user.press("e") + user.release(THUMB_SHIFT) + user.release("e")
        cases = {
            "Shift, a, a": (shift + user.tap("a") * 2, "Aa"),
            "Shift, é, é": (shift + user.tap("é") * 2, "Éé"),
            "Shift rolled into e": (rolled_shift + user.tap("e"), "Ee"),
            "^, Shift, e, e": (user.tap("dead_circumflex") + shift + user.tap("e") * 2, "Êe"),
            "Shift, digit": (shift + user.tap('"'), "1"),
            "Shift, w": (user.tap("w") + shift + user.tap("w"), "wW"),
            "Shift forgotten": (shift + FORGOTTEN + user.tap("e"), "e"),
            "Enter tapped": (user.tap("a") + user.tap(NUMBERS) + user.tap("b"), "a\nb"),
            "digits, at once": (user.press(NUMBERS) + seven + four + user.release(NUMBERS) + user.tap("e"), "74e"),
            "Enter, then digits": (user.tap(NUMBERS) + user.hold(NUMBERS, seven), "\n7"),
            "AltGr = and =": (user.press(ALTGR) + user.tap("=") + user.release(ALTGR) + user.tap("="), "%="),
            "AltGr tapped, Space, Space": (altgr + user.tap(SPACE) * 2, "_ "),
            "AltGr tapped, b, b": (altgr + user.tap("b") * 2, "|b"),
            "AltGr tapped twice": (altgr * 2 + user.tap("b"), "b"),
            "AltGr tapped three times": (altgr * 3 + user.tap("b"), "|"),
            "AltGr rolled into Space": (rolled_altgr + user.tap(SPACE), "_ "),
            "AltGr forgotten": (altgr + FORGOTTEN + user.tap("b"), "b"),
            "AltGr held for nothing": (user.hold(ALTGR, "") + user.tap("b"), "b"),
            "AltGr, then Enter": (altgr + user.tap(NUMBERS) + user.tap("b"), "\nb"),
            "AltGr, then a digit": (altgr + user.hold(NUMBERS, seven) + user.tap("b"), "7b"),
            "Shift, AltGr, è, è": (shift + altgr + user.tap("è") * 2, "`è"),
            "AltGr, Shift, è, è": (altgr + shift + user.tap("è") * 2, "`è"),
            "AltGr tapped for an accent": (altgr + user.tap("i") + user.tap("e"), "ë"),
        }
        for host in Host:
            self.assert_typed(host, Layout.BEPO, {name: (s + PAUSE, text) for name, (s, text) in cases.items()})

    def test_ergol(self):
        """The ★ key, and Caps Lock."""
        user = Typist(Layout.ERGOL)
        star, shift = user.tap("★"), user.tap(THUMB_SHIFT)
        caps_lock = user.hold(NAVIGATION, tap(find_key("NAVIGATION", "KC_CAPS")))
        cases = {
            "★ then a letter without accent": (star + user.tap("w") * 2, "ww"),
            "★ then Escape": (star + user.tap(ESCAPE) + PAUSE + user.tap("e"), "e"),
            "★ then space": (star + user.tap(" "), "’"),
            "★, Shift, e, e": (star + shift + user.tap("e") * 2, "Èe"),
            "¯ then ★ z": (user.type("dead_macron") + star + user.tap("z"), "ǣ"),
            "Caps Lock": (caps_lock + user.tap("a") + star + user.tap("s") + user.tap("1") + caps_lock, "AÉ1"),
        }
        for host in Host:
            expected = {name: (script, expected_text(text, host)) for name, (script, text) in cases.items()}
            self.assert_typed(host, Layout.ERGOL, expected)

    def test_caps_lock_in_bepo(self):
        """Caps Lock gives capitals, digits on the top row, and leaves the signs alone."""
        user = Typist(Layout.BEPO)
        caps_lock = user.hold(NAVIGATION, tap(find_key("NAVIGATION", "KC_CAPS")))
        typed = "".join(user.type(character) for character in 'aéœ"A,')
        for host in Host:
            self.assert_typed(
                host, Layout.BEPO, {"Caps Lock": (caps_lock + typed + caps_lock, expected_text("AÉŒ1a,", host))}
            )

    def test_backspace_repeats_after_a_tap(self):
        """Tap then hold at once repeats Backspace; after a pause, holding opens the layer again."""
        user = Typist(Layout.BEPO)
        held_at_once = user.tap(NAVIGATION) + user.press(NAVIGATION) + PAUSE
        sent = reports(run("keyboard_simulator", held_at_once))
        self.assertEqual(sent[-1], (0, [keycode("KC_BSPC")]))

        left_arrow = tap(find_key("NAVIGATION", "KC_LEFT"))
        after_a_pause = user.tap(NAVIGATION) + wait(150) + user.hold(NAVIGATION, left_arrow)
        self.assertIn((0, [keycode("KC_LEFT")]), reports(run("keyboard_simulator", after_a_pause)))

    def test_escape_and_alt_tab(self):
        """Ctrl tapped alone is Escape; Alt under the right thumb goes with Tab under the left one."""
        user = Typist(Layout.BEPO)
        sent = reports(run("keyboard_simulator", user.tap(ESCAPE) + PAUSE))
        self.assertEqual(sent, [(0, [keycode("KC_ESCAPE")]), (0, [])])

        alt_tab = user.press(ALT) + user.tap("KC_TAB") + user.release(ALT)
        self.assertIn((4, [keycode("KC_TAB")]), reports(run("keyboard_simulator", alt_tab)))


class NumberPadTest(TypingTestCase):
    """The Numbers layer types the same thing whatever the layout."""

    def test_number_pad(self):
        """Every key of the pad, on every computer."""
        for host, layout in itertools.product(Host, Layout):
            user = Typist(layout)
            pad = "".join(tap(find_key("NUMBERS", name)) for name in NUMBER_PAD)
            self.assert_typed(host, layout, {"number pad": (user.hold(NUMBERS, pad), "".join(NUMBER_PAD.values()))})

    def test_accent_then_digit(self):
        """A pending accent also applies to the characters of the layer."""
        user = Typist(Layout.BEPO)
        two = find_key("NUMBERS", "FIXED('2')")
        script = user.type("dead_circumflex") + user.press(NUMBERS) + wait(250) + tap(two) + user.release(NUMBERS)
        for host in Host:
            self.assert_typed(host, Layout.BEPO, {"^ then 2": (script, expected_text("²", host))})
