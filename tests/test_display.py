# SPDX-License-Identifier: GPL-2.0-or-later
"""The lights and the screens."""

import subprocess
import unittest

from tools.common.keymap_file import find_key
from tools.common.paths import SIMULATORS
from tools.common.simulator import DISPLAY, snapshots, tap, wait

from .support.typist import ALTGR, NAVIGATION, THUMB_SHIFT, Layout, Typist

FRAME = 40  # ms
SHOOT = "S x\n"
FILM = (wait(FRAME) + SHOOT) * 60
USER = Typist(Layout.BEPO)


def setting(name):
    """Script: taps a key of the Settings layer."""
    return USER.hold(NAVIGATION, USER.press(ALTGR) + tap(find_key("SETTINGS", name)) + USER.release(ALTGR))


def colors(images):
    """Returns the LEDs of each snapshot."""
    return [image.leds for image in images]


class LayoutWaveTest(unittest.TestCase):
    """The animation played when the layout changes."""

    def test_no_wave_at_start_up(self):
        """Plugging the keyboard in is not a change of layout, on either half."""
        self.assertEqual(len(set(colors(snapshots(FILM)))), 1)
        first_status_received = colors(snapshots(SHOOT + "R 1\n" + FILM, NO_USB=1))[2:]
        self.assertEqual(len(set(first_status_received)), 1)

    def test_wave_on_the_other_half(self):
        """The half without the cable plays it too, then comes to rest."""
        film = colors(snapshots("R 0\n" + wait(200) + "R 1\n" + FILM, NO_USB=1))
        self.assertGreater(len(set(film)), 10)
        self.assertEqual(len(set(film[-25:])), 1)

    def test_wave_without_help_colors(self):
        """The wave shows even when the usual RGB effects are on."""
        script = wait(200) + setting("SET_HELP_COLORS") + setting("SET_LAYOUT_ERGOL") + FILM
        film = colors(snapshots(script))
        self.assertTrue(any(image != film[-1] for image in film))

    def test_same_layout_chosen_again(self):
        """Nothing changed: no wave."""
        self.assertEqual(len(set(colors(snapshots(wait(200) + setting("SET_LAYOUT_BEPO") + FILM)))), 1)

    def test_many_changes_in_a_row(self):
        """The keyboard comes to rest after a flurry of changes."""
        flurry = (setting("SET_LAYOUT_ERGOL") + setting("SET_LAYOUT_BEPO")) * 30
        self.assertEqual(len(set(colors(snapshots(wait(200) + flurry + FILM))[-20:])), 1)

    def test_wave_never_comes_back(self):
        """A minute later, the lights are still."""
        script = wait(400) + setting("SET_LAYOUT_ERGOL") + wait(60000) + FILM
        self.assertEqual(len(set(colors(snapshots(script)))), 1)

    def test_help_comes_first(self):
        """Asking for a cheat sheet during the wave shows it."""
        change = wait(400) + setting("SET_LAYOUT_ERGOL")
        banner = snapshots(change + wait(500) + SHOOT)[0].screen
        sheet = snapshots(change + USER.press(NAVIGATION) + wait(500) + SHOOT)[0].screen
        self.assertNotEqual(banner, sheet)


class SavedEffectTest(unittest.TestCase):
    """The memory of the keyboard may come from another firmware, with other RGB effects."""

    def test_unknown_effect(self):
        """Every LED lights up all the same, not only the first batch."""
        self.assertEqual(colors(snapshots(SHOOT, SAVED_EFFECT=40)), colors(snapshots(SHOOT)))


class CheatSheetTest(unittest.TestCase):
    """The sheet only comes when it helps."""

    def sheet_is_open(self, script):
        """Tells whether the sheet's upper rule, which no scene draws, is on the screen."""
        rule_y = 19
        screen = snapshots(wait(3000) + script + SHOOT)[0].screen
        return all(screen[x + rule_y // 8 * 32] >> rule_y % 8 & 1 for x in range(32))

    def test_layers_open_at_once(self):
        """Holding a layer key is a request for help."""
        self.assertTrue(self.sheet_is_open(USER.press(NAVIGATION) + wait(600)))

    def test_shift_waits_for_a_hesitation(self):
        """In normal typing, Shift is brief and the scene stays."""
        self.assertFalse(self.sheet_is_open(USER.tap(THUMB_SHIFT) + wait(200)))
        self.assertTrue(self.sheet_is_open(USER.tap(THUMB_SHIFT) + wait(1000)))

    def test_capitals_light_up(self):
        """The lights tell that Shift is waiting for a letter."""
        before, after = snapshots(wait(3000) + SHOOT + USER.tap(THUMB_SHIFT) + wait(200) + SHOOT)
        self.assertNotEqual(before.leds, after.leds)

    def test_tapped_altgr_lights_up(self):
        """The lights tell that AltGr is waiting for a character, then that it is over."""
        script = wait(3000) + SHOOT + USER.tap(ALTGR) + wait(200) + SHOOT + wait(5000) + SHOOT
        before, waiting, after = snapshots(script)
        self.assertNotEqual(before.leds, waiting.leds)
        self.assertEqual(before.leds, after.leds)


class RestTest(unittest.TestCase):
    """The screens go off when nobody uses the keyboard: a picture that stays on all day marks them."""

    IDLE = wait(5 * 60 * 1000 + FRAME)
    HALVES = ({}, {"NO_USB": 1, "RIGHT_HALF": 1})

    def screens_are_on(self, script):
        """Tells for each snapshot whether the screen shows something, the same way on both halves."""
        results = [[any(image.screen) for image in snapshots(script, **half)] for half in self.HALVES]
        self.assertEqual(*results)
        return results[0]

    def test_five_minutes_without_a_key(self):
        """Any key brings the picture back, whatever the scene."""
        script = "".join(
            setting("SET_SCENE") + wait(4 * 60 * 1000) + SHOOT + self.IDLE + SHOOT + USER.tap("a") + SHOOT
            for _ in range(4)
        )
        self.assertEqual(self.screens_are_on(script), [True, False, True] * 4)

    def test_pinned_sheet_rests_too(self):
        """Even a sheet that the user wants at all times."""
        self.assertEqual(self.screens_are_on(setting("SET_PINNED_SHEET") + SHOOT + self.IDLE + SHOOT), [True, False])

    def test_computer_asleep(self):
        """Both halves follow the computer at once."""
        script = USER.tap("a") + SHOOT + "Z 1\n" + wait(FRAME) + SHOOT + "Z 0\n" + wait(FRAME) + SHOOT
        self.assertEqual(self.screens_are_on(script), [True, False, True])


class LinkTest(unittest.TestCase):
    """The exchange between the halves."""

    def count_exchanges(self, **environment):
        """Types for ten seconds, and returns the number of exchanges tried."""
        script = (USER.tap(THUMB_SHIFT) + USER.tap("a") + wait(80)) * 40
        result = subprocess.run(
            [SIMULATORS / DISPLAY], input=script, capture_output=True, text=True, env=environment, check=True
        )
        return int(result.stderr.split()[-1])

    def test_missing_half_does_not_slow_typing(self):
        """Each failed exchange blocks the keyboard: they must stay rare when a half is unplugged."""
        self.assertGreater(self.count_exchanges(), 40)
        typing_time = 40 * 5 * FRAME + 40 * 80  # ms
        self.assertLessEqual(self.count_exchanges(UNPLUGGED="1"), typing_time / 100)
