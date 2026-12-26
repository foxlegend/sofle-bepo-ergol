# SPDX-License-Identifier: GPL-2.0-or-later
"""Holding a key repeats its character, even when the computer cannot do it by itself."""

from tools.common.simulator import press, release, wait

from .support.computer import Host
from .support.session import play
from .support.typing_test_case import TypingTestCase, expected_text
from .support.typist import ALTGR, SHIFT, Layout, Typist

SHORT, LONG = 300, 1500  # ms


class AutoRepeatTest(TypingTestCase):
    """A character is repeated by the computer (its key stays down) or by the keyboard."""

    def hold_character(self, user, character, duration):
        """Script: holds the key of a character."""
        keycode, level = user.places[character]
        key = user.keys[keycode]
        modifier = {0: None, 1: SHIFT, 2: ALTGR}[level]
        down, up = (user.press(modifier), user.release(modifier)) if modifier else ("", "")
        return down + press(key) + wait(duration) + release(key) + up + wait(900)

    def test_held_character(self):
        """One character for a short press. For a long one, repetition by one side only."""
        user = Typist(Layout.ERGOL)
        for host in Host:
            for character in "=-#a5":
                with self.subTest(host=host.name, character=character):
                    scripts = {
                        "short": self.hold_character(user, character, SHORT),
                        "long": self.hold_character(user, character, LONG),
                    }
                    results = play(host, Layout.ERGOL, scripts)
                    self.assertEqual(results["short"].text, character)
                    self.assertEqual(set(results["long"].text), {character})
                    self.assertFalse(results["long"].keys)

    def test_replacement_repeats_as_a_whole(self):
        """Holding ≤ gives <=<=<=, not <=====."""
        user = Typist(Layout.ERGOL)
        for host in (Host.WINDOWS_US, Host.WINDOWS_AZERTY, Host.LINUX_US):
            keycode, _ = user.places["≤"]
            key = user.keys[keycode]
            held = press(user.key(ALTGR)) + press(user.key(SHIFT)) + press(key) + wait(LONG)
            released = release(key) + release(user.key(SHIFT)) + release(user.key(ALTGR)) + wait(900)
            result = play(host, Layout.ERGOL, {"≤": held + released})["≤"]
            self.assertRegex(result.text, "^(<=){3,}$")
            self.assertEqual((result.modifiers, result.keys), (0, frozenset()))

    def test_key_stays_down_when_the_computer_can_repeat(self):
        """A plain letter is left to the computer, which knows the user's favorite speed."""
        user = Typist(Layout.BEPO)
        for host in Host:
            held = play(host, Layout.BEPO, {"e": user.press("e") + wait(LONG)})["e"]
            self.assertEqual((held.text, len(held.keys)), ("e", 1))

    def test_another_key_interrupts(self):
        """The repetition stops as soon as another key goes down."""
        user = Typist(Layout.BEPO)
        script = user.press(ALTGR) + user.press("o") + wait(700) + user.release(ALTGR)
        script += user.press("e") + wait(LONG) + user.release("e") + user.release("o") + wait(900)
        for host in Host:
            text = play(host, Layout.BEPO, {"œ then e": script})["œ then e"].text
            self.assertRegex(text, f"^({expected_text('œ', host)}){{2,8}}e$")
