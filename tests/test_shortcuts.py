# SPDX-License-Identifier: GPL-2.0-or-later
"""Shortcuts: Ctrl, Alt and GUI go with the letter the user reads, not with its QWERTY place."""

import itertools

from tools.common.keymap_file import find_key
from tools.common.simulator import tap

from .support.computer import Host
from .support.typing_test_case import FOREIGN_HOSTS, TypingTestCase
from .support.typist import (
    ALT,
    CTRL,
    GUI,
    NAVIGATION,
    RIGHT_CTRL,
    SHIFT,
    Layout,
    Typist,
)

# Modifiers in a USB report.
CTRL_BIT, SHIFT_BIT, ALT_BIT, GUI_BIT, RIGHT_CTRL_BIT = 1, 2, 4, 8, 16


class ShortcutsTest(TypingTestCase):
    """What programs receive."""

    def shortcut(self, user, modifiers, character):
        """Script: presses modifiers, then the key that bears a character."""
        down = "".join(user.press(name) for name in modifiers)
        return down + user.tap(character) + "".join(user.release(name) for name in reversed(modifiers))

    def test_letters(self):
        """Ctrl+C is on the C of the layout, in both layouts."""
        for host, layout in itertools.product(Host, Layout):
            user = Typist(layout)
            cases = {
                "Ctrl+C": (self.shortcut(user, [CTRL], "c"), [(CTRL_BIT, "c")]),
                "Ctrl+A": (self.shortcut(user, [CTRL], "a"), [(CTRL_BIT, "a")]),
                "Ctrl+Z": (self.shortcut(user, [CTRL], "z"), [(CTRL_BIT, "z")]),
                "Ctrl+W": (self.shortcut(user, [CTRL], "w"), [(CTRL_BIT, "w")]),
                "Ctrl+M": (self.shortcut(user, [CTRL], "m"), [(CTRL_BIT, "m")]),
                "Ctrl+Shift+T": (self.shortcut(user, [CTRL, SHIFT], "t"), [(CTRL_BIT | SHIFT_BIT, "T")]),
                "right Ctrl+A": (self.shortcut(user, [RIGHT_CTRL], "a"), [(RIGHT_CTRL_BIT, "a")]),
                "Alt+F": (self.shortcut(user, [ALT], "f"), [(ALT_BIT, "f")]),
                "GUI+Shift+S": (self.shortcut(user, [GUI, SHIFT], "s"), [(GUI_BIT | SHIFT_BIT, "S")]),
            }
            self.assert_typed(host, layout, cases)

    def test_accented_letters_have_no_shortcut(self):
        """Ctrl+É would trigger something at random: nothing is sent."""
        user = Typist(Layout.BEPO)
        for host in FOREIGN_HOSTS:
            self.assert_typed(host, Layout.BEPO, {"Ctrl+É": (self.shortcut(user, [CTRL], "é"), [])})

    def test_top_row(self):
        """The number row means digits, except for the signs that have shortcuts: zoom, comment."""
        bepo, ergol = Typist(Layout.BEPO), Typist(Layout.ERGOL)
        digit_1 = {Host.US_INTERNATIONAL: "1", Host.AZERTY: "&"}  # what the key bears on the computer
        digit_2 = {Host.US_INTERNATIONAL: "2", Host.AZERTY: "é"}
        for host in FOREIGN_HOSTS:
            slash = (CTRL_BIT, "/") if host == Host.US_INTERNATIONAL else (CTRL_BIT | SHIFT_BIT, "/")
            in_bepo = {
                'Ctrl+"': (self.shortcut(bepo, [CTRL], '"'), [(CTRL_BIT, digit_1[host])]),
                'Ctrl+Shift+"': (self.shortcut(bepo, [CTRL, SHIFT], '"'), [(CTRL_BIT, digit_1[host])]),
                "GUI+«": (self.shortcut(bepo, [GUI], "«"), [(GUI_BIT, digit_2[host])]),
                "Ctrl+-": (self.shortcut(bepo, [CTRL], "-"), [(CTRL_BIT, "-")]),
                "Ctrl+/": (self.shortcut(bepo, [CTRL], "/"), [slash]),
            }
            in_ergol = {
                "Ctrl+1": (self.shortcut(ergol, [CTRL], "1"), [(CTRL_BIT, digit_1[host])]),
                "GUI+2": (self.shortcut(ergol, [GUI], "2"), [(GUI_BIT, digit_2[host])]),
                "Ctrl+-": (self.shortcut(ergol, [CTRL], "-"), [(CTRL_BIT, "-")]),
                "Ctrl+=": (self.shortcut(ergol, [CTRL], "="), [(CTRL_BIT, "=")]),
                "Ctrl+/": (self.shortcut(ergol, [CTRL], "/"), [slash]),
            }
            self.assert_typed(host, Layout.BEPO, in_bepo)
            self.assert_typed(host, Layout.ERGOL, in_ergol)

    def test_clipboard_keys_of_the_navigation_layer(self):
        """They stay at the same place in both layouts."""
        for host, layout in itertools.product(Host, Layout):
            user = Typist(layout)
            cases = {
                name: (user.hold(NAVIGATION, tap(find_key("NAVIGATION", name))), [(CTRL_BIT, letter)])
                for name, letter in {"UNDO": "z", "CUT": "x", "COPY": "c", "PASTE": "v"}.items()
            }
            self.assert_typed(host, layout, cases)

    def test_fast_shortcut(self):
        """Ctrl released before the letter, or on the same hand: still a shortcut."""
        user = Typist(Layout.BEPO)
        rolled = user.press(CTRL) + user.press("c") + user.release(CTRL) + user.release("c")
        for host in FOREIGN_HOSTS:
            self.assert_typed(host, Layout.BEPO, {"rolled Ctrl+C": (rolled, [(CTRL_BIT, "c")])})
