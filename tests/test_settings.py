# SPDX-License-Identifier: GPL-2.0-or-later
"""The Settings layer: choosing the computer with the keys, and finding the choice again later."""

import itertools

from tools.common.keymap_file import find_key
from tools.common.simulator import KEYBOARD, run, tap, wait

from .support.computer import Host, System, UnicodeInput
from .support.session import play
from .support.typing_test_case import EVERY_SETTING, TypingTestCase, expected_text
from .support.typist import ALTGR, CTRL, NAVIGATION, Layout, Typist

SYSTEM_KEYS = ("SET_SYSTEM_WINDOWS", "SET_SYSTEM_LINUX", "SET_SYSTEM_MACOS")
HOST_KEYS = ("SET_HOST_US", "SET_HOST_FR", "SET_HOST_BEPO", "SET_HOST_ERGOL")
LAYOUT_KEYS = ("SET_LAYOUT_BEPO", "SET_LAYOUT_ERGOL")

SAMPLE = "Où ça ? « Œuvre » : [x] {y} @ # € ≤ ₂"


def choose(*names):
    """Script: opens the Settings layer and taps some of its keys."""
    user = Typist(Layout.BEPO)
    taps = "".join(tap(find_key("SETTINGS", name)) for name in names)
    return user.hold(NAVIGATION, user.press(ALTGR) + wait(60) + taps + user.release(ALTGR)) + wait(300)


def host_taps(host):
    """Lists the keys to tap for the layout of a computer. The AZERTY key goes through those of the system."""
    if not host.layout.is_azerty:
        return [HOST_KEYS[host.layout]]
    azertys = [other.layout for other in Host if other.system == host.system and other.layout.is_azerty]
    return ["SET_HOST_FR"] * (1 + azertys.index(host.layout))


def choose_computer(host, unicode_input, layout):
    """Script: sets the keyboard for a computer, with its keys only."""
    taps_on_unicode = host.unicode_inputs().index(unicode_input)
    names = [SYSTEM_KEYS[host.system], *host_taps(host), *["SET_UNICODE"] * taps_on_unicode, LAYOUT_KEYS[layout]]
    return choose(*names)


class SettingsTest(TypingTestCase):
    """What a user does with the keys, and what the keyboard remembers."""

    def test_choosing_the_computer(self):
        """Each computer can be chosen with the keys, and receives the right text."""
        user = Typist(Layout.ERGOL)
        sample = "".join(user.type_place(*place) for character in SAMPLE for place in user.spell(character))
        for host, unicode_input in EVERY_SETTING:
            setup = choose_computer(host, unicode_input, Layout.ERGOL)
            result = play(host, Layout.ERGOL, {"sample": sample}, unicode_input=unicode_input, setup=setup)
            with self.subTest(host=host.name, unicode_input=unicode_input.name):
                self.assertEqual(result["sample"].text, expected_text(SAMPLE, host, unicode_input))

    def test_settings_survive_a_power_cycle(self):
        """After a restart, the keyboard types as before, and Ctrl is still Command on a Mac."""
        for layout, (host, unicode_input) in itertools.product(Layout, EVERY_SETTING):
            user = Typist(layout)
            saved = run(KEYBOARD, choose_computer(host, unicode_input, layout) + "P\n")[-1].split()[1]
            cases = {"≤": user.type("≤"), "Ctrl+C": user.press(CTRL) + user.tap("c") + user.release(CTRL)}
            results = play(host, layout, cases, unicode_input=unicode_input, setup=f"B {saved}\n")
            with self.subTest(host=host.name, layout=layout.name, unicode_input=unicode_input.name):
                self.assertEqual(results["≤"].text, expected_text("≤", host, unicode_input))
                self.assertEqual(results["Ctrl+C"].shortcuts, [host.shortcut(1, "c")])

    def test_settings_of_an_older_version(self):
        """Settings saved before the choice of a system existed mean Windows."""
        us_in_ergol = 0xBE900000 | 1 << 7
        lines = run(KEYBOARD, f"B {us_in_ergol}\nP\n" + choose("SET_SCENE") + "P\n")
        before, after = (int(line.split()[1]) for line in lines if line.startswith("P"))
        self.assertEqual(before, us_in_ergol)
        self.assertEqual(after, us_in_ergol | 1 << 5, "only the scene should have changed")

    def test_azerty_goes_away_with_its_system(self):
        """A Mac has a single AZERTY: another one chosen before gives way to it."""
        user = Typist(Layout.BEPO)
        setup = choose("SET_SYSTEM_LINUX", *["SET_HOST_FR"] * 3, "SET_SYSTEM_MACOS")
        result = play(Host.MACOS_AZERTY, Layout.BEPO, {"@": user.type("@")}, setup=setup)
        self.assertEqual(result["@"].text, "@")

    def test_unicode_input_goes_away_with_its_system(self):
        """WinCompose only exists on Windows: a Mac must not receive its sequences."""
        user = Typist(Layout.BEPO)
        for host, unicode_input in EVERY_SETTING:
            if host.system == System.WINDOWS or unicode_input != UnicodeInput.OFF:
                continue
            setup = choose("SET_SYSTEM_WINDOWS", "SET_UNICODE", SYSTEM_KEYS[host.system], *host_taps(host))
            result = play(host, Layout.BEPO, {"≤": user.type("≤")}, setup=setup)
            with self.subTest(host=host.name):
                self.assertEqual(result["≤"].text, expected_text("≤", host))
