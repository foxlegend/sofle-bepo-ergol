# SPDX-License-Identifier: GPL-2.0-or-later
"""The HOME_ROW_MODS option: letters stay letters while typing, and become modifiers when held."""

from itertools import pairwise

from tools.common.simulator import KEYBOARD_WITH_HOME_ROW_MODS, wait

from .support.computer import FOREIGN_HOSTS
from .support.typing_test_case import TypingTestCase
from .support.typist import CTRL, THUMB_SHIFT, Layout, Typist


class HomeRowModsTest(TypingTestCase):
    """In bépo: A U I E are GUI, Alt, Ctrl, Shift, and N R S T the mirror image."""

    def roll(self, user, word):
        """Script: types a word, each key going down before the previous one is up."""
        script = user.press(word[0])
        for current, following in pairwise(word):
            script += user.press(following) + user.release(current)
        return script + user.release(word[-1])

    def test_typing(self):
        """Fast typing never triggers a modifier."""
        user = Typist(Layout.BEPO)
        same_hand = user.press("e") + user.press("a") + user.release("a") + user.release("e")
        cases = {word: (self.roll(user, word), word) for word in ("est", "aurait", "une")}
        cases |= {
            "separate taps": ("".join(user.tap(letter) for letter in "aujourd"), "aujourd"),
            "overlap on one hand": (same_hand, "ea"),
            "thumb Shift": (user.tap(THUMB_SHIFT) + user.tap("e") * 2, "Ee"),
        }
        self.check(cases)

    def test_holding(self):
        """A held letter is a modifier for the other hand."""
        user = Typist(Layout.BEPO)
        cases = {
            "T held + e": (user.hold("t", user.tap("e")), "E"),
            "E held + n": (user.hold("e", user.tap("n")), "N"),
            "I held + c": (user.hold("i", user.tap("c")), [(1, "c")]),
            "S held + a": (user.hold("s", user.tap("a")), [(16, "a")]),
            "I held + v, fast": (user.press("i") + user.tap("v") + user.release("i"), [(1, "v")]),
            "Ctrl + a, same hand": (user.press(CTRL) + user.tap("a") + user.release(CTRL), [(1, "a")]),
        }
        self.check(cases)

    def check(self, cases):
        """Plays the cases, with a pause after each so that they do not influence one another."""
        spaced = {name: (script + wait(2700), expected) for name, (script, expected) in cases.items()}
        for host in FOREIGN_HOSTS:
            self.assert_typed(host, Layout.BEPO, spaced, program=KEYBOARD_WITH_HOME_ROW_MODS)
