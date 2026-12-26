# SPDX-License-Identifier: GPL-2.0-or-later
"""Shortcuts: Ctrl, Alt and GUI go with the letter the user reads, not with its QWERTY place."""

import itertools

from tools.common.keymap_file import find_key
from tools.common.simulator import KEYBOARD, reports, run, tap

from .support.computer import Host, HostLayout, System
from .support.typing_test_case import TypingTestCase
from .support.typist import (
    ALT,
    CTRL,
    GUI,
    NAVIGATION,
    RIGHT_CTRL,
    SHIFT,
    THUMB_SHIFT,
    Layout,
    Typist,
    keycode,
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
        for host in Host:
            self.assert_typed(host, Layout.BEPO, {"Ctrl+É": (self.shortcut(user, [CTRL], "é"), [])})

    def test_top_row(self):
        """The number row means digits, except for the signs that have shortcuts: zoom, comment."""
        bepo, ergol = Typist(Layout.BEPO), Typist(Layout.ERGOL)
        digit_1 = dict(zip(HostLayout, '1&"1à&&', strict=True))  # what the key bears on the computer
        digit_2 = dict(zip(HostLayout, "2é«2ééé", strict=True))
        for host in Host:
            needs_shift = host.layout.is_azerty and host.layout != HostLayout.AZERTY_STANDARD
            slash = (CTRL_BIT | SHIFT_BIT if needs_shift else CTRL_BIT, "/")
            equals = (CTRL_BIT | SHIFT_BIT if host.layout == HostLayout.AZERTY_STANDARD else CTRL_BIT, "=")
            in_bepo = {
                'Ctrl+"': (self.shortcut(bepo, [CTRL], '"'), [(CTRL_BIT, digit_1[host.layout])]),
                'Ctrl+Shift+"': (self.shortcut(bepo, [CTRL, SHIFT], '"'), [(CTRL_BIT, digit_1[host.layout])]),
                "GUI+«": (self.shortcut(bepo, [GUI], "«"), [(GUI_BIT, digit_2[host.layout])]),
                "Ctrl+-": (self.shortcut(bepo, [CTRL], "-"), [(CTRL_BIT, "-")]),
                "Ctrl+/": (self.shortcut(bepo, [CTRL], "/"), [slash]),
            }
            in_ergol = {
                "Ctrl+1": (self.shortcut(ergol, [CTRL], "1"), [(CTRL_BIT, digit_1[host.layout])]),
                "GUI+2": (self.shortcut(ergol, [GUI], "2"), [(GUI_BIT, digit_2[host.layout])]),
                "Ctrl+-": (self.shortcut(ergol, [CTRL], "-"), [(CTRL_BIT, "-")]),
                "Ctrl+=": (self.shortcut(ergol, [CTRL], "="), [equals]),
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

    def test_editing_keys(self):
        """The Navigation layer sends the shortcuts of each system."""
        user = Typist(Layout.BEPO)
        on_pc = {
            "WORD_LEFT": (CTRL_BIT, "KC_LEFT"),
            "WORD_RIGHT": (CTRL_BIT, "KC_RIGHT"),
            "ERASE_WORD": (CTRL_BIT, "KC_BSPC"),
            "LINE_START": (0, "KC_HOME"),
            "LINE_END": (0, "KC_END"),
            "SCREENSHOT": (0, "KC_PSCR"),
        }
        on_mac = {
            "WORD_LEFT": (ALT_BIT, "KC_LEFT"),
            "WORD_RIGHT": (ALT_BIT, "KC_RIGHT"),
            "ERASE_WORD": (ALT_BIT, "KC_BSPC"),
            "LINE_START": (GUI_BIT, "KC_LEFT"),
            "LINE_END": (GUI_BIT, "KC_RIGHT"),
            "SCREENSHOT": (GUI_BIT | SHIFT_BIT, "KC_5"),
        }
        for system in System:
            for name, (modifiers, key) in (on_mac if system == System.MACOS else on_pc).items():
                script = f"S {system:d}\n" + user.hold(NAVIGATION, tap(find_key("NAVIGATION", name)))
                with self.subTest(system=system.name, key=name):
                    sent = reports(run(KEYBOARD, script))
                    self.assertIn((modifiers, [keycode(key)]), sent)
                    self.assertEqual(sent[-1], (0, []))

    def test_selecting_by_words(self):
        """Shift goes with the editing keys, held or tapped just before."""
        user = Typist(Layout.BEPO)
        word_left = user.hold(NAVIGATION, tap(find_key("NAVIGATION", "WORD_LEFT")))
        for script in (user.press(SHIFT) + word_left + user.release(SHIFT), user.tap(THUMB_SHIFT) + word_left):
            sent = reports(run(KEYBOARD, script))
            self.assertIn((CTRL_BIT | SHIFT_BIT, [keycode("KC_LEFT")]), sent)

    def test_ctrl_and_command_on_a_mac(self):
        """The Ctrl key gives Command, and the other way round. It stays so until the system changes."""
        user = Typist(Layout.BEPO)
        for system, first, second in ((System.MACOS, GUI_BIT, CTRL_BIT), (System.LINUX, CTRL_BIT, GUI_BIT)):
            script = f"S {System.MACOS:d}\nS {system:d}\n" + user.hold(CTRL, "") + user.hold(GUI, "")
            self.assertEqual(reports(run(KEYBOARD, script)), [(first, []), (0, []), (second, []), (0, [])])

    def test_fast_shortcut(self):
        """Ctrl released before the letter, or on the same hand: still a shortcut."""
        user = Typist(Layout.BEPO)
        rolled = user.press(CTRL) + user.press("c") + user.release(CTRL) + user.release("c")
        for host in Host:
            self.assert_typed(host, Layout.BEPO, {"rolled Ctrl+C": (rolled, [(CTRL_BIT, "c")])})
