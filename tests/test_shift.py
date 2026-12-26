# SPDX-License-Identifier: GPL-2.0-or-later
"""The Shift key under the left thumb: tapped, cancelled, held, and with the space bar."""

import itertools
import unittest
from itertools import pairwise

from tools.common.simulator import KEYBOARD, KEYBOARD_WITH_HOME_ROW_MODS, LONG_PRESS, reports, run, wait

from .support.computer import SHIFT as SHIFT_BITS
from .support.computer import Host
from .support.session import settings_script
from .support.typist import SHIFT, SPACE, THUMB_SHIFT, Layout, Typist, keycode

WITHOUT_NO_BREAK_SPACE = (Host.LINUX_US, Host.LINUX_AZERTY_BASIC, Host.LINUX_AZERTY_PLAIN)
FORGOTTEN = 2200  # ms: more than ONESHOT_TIMEOUT


def shift_of_each_key(sent):
    """Returns, for each key that went down, whether Shift was held."""
    return [
        bool(mods & SHIFT_BITS) for (_, before), (mods, keys) in pairwise([(0, []), *sent]) if len(keys) > len(before)
    ]


class ThumbShiftTest(unittest.TestCase):
    """The rules added by thumb_shift.c, whatever the computer, the layout and the options."""

    def for_each_setup(self, hosts=Host):
        """Yields (typist, function that runs a script and returns its reports)."""
        for program, host, layout in itertools.product((KEYBOARD, KEYBOARD_WITH_HOME_ROW_MODS), hosts, Layout):
            with self.subTest(program=program, host=host.name, layout=layout.name):
                setup = settings_script(host, layout) + "N 1\n#start\n"

                def play(script, program=program, setup=setup):
                    lines = run(program, setup + script)
                    return reports(lines[lines.index("#start") :])

                yield Typist(layout), play

    def test_which_letters_are_capitals(self):
        """Lists what the user does, and which of the letters typed come out as capitals."""
        for typist, play in self.for_each_setup():
            shift, a, b = typist.tap(THUMB_SHIFT), typist.tap("a"), typist.tap("b")
            shift_down, shift_up = typist.press(THUMB_SHIFT), typist.release(THUMB_SHIFT)
            pause, long_press = wait(400), wait(LONG_PRESS)
            cases = {
                "tapped": (shift + a + b, [True, False]),
                "tapped twice, fast": (shift * 2 + a, [False]),
                "tapped twice, slowly": (shift + wait(600) + shift + a, [False]),
                "tapped three times": (shift * 3 + a + b, [True, False]),
                "tapped four times": (shift * 4 + a, [False]),
                "held": (shift_down + long_press + a + b + shift_up + a, [True, True, False]),
                "held, letter at once": (shift_down + a + shift_up + b, [True, False]),
                "cancelled, then tapped": (shift * 2 + pause + shift + a, [True]),
                "cancelled, then held": (
                    shift * 2 + pause + shift_down + long_press + a + shift_up + b,
                    [True, False],
                ),
                "forgotten": (shift + wait(FORGOTTEN) + a, [False]),
                "tapped, space, letter": (shift + typist.tap(SPACE) + a, [False, False]),
                "little finger": (typist.press(SHIFT) + a + typist.release(SHIFT) + b, [True, False]),
            }
            for name, (script, expected) in cases.items():
                with self.subTest(case=name):
                    sent = play(script)
                    self.assertEqual(shift_of_each_key(sent), expected)
                    self.assertEqual(sent[-1], (0, []), "something stays pressed")

    def test_tapped_shift_gives_a_normal_space(self):
        """A no-break space typed by accident would be invisible, and break source code."""
        for typist, play in self.for_each_setup():
            sent = play(typist.tap(THUMB_SHIFT) + typist.tap(SPACE))
            self.assertEqual([report for report in sent if report[1]], [(0, [keycode("KC_SPACE")])])

    def test_held_shift_gives_a_no_break_space(self):
        """Holding Shift is deliberate. Three layouts of Linux lack this space."""
        for typist, play in self.for_each_setup([host for host in Host if host not in WITHOUT_NO_BREAK_SPACE]):
            sent = play(typist.hold(THUMB_SHIFT, typist.tap(SPACE)))
            self.assertNotIn((0, [keycode("KC_SPACE")]), sent)
            self.assertEqual(sent[-1], (0, []), "something stays pressed")
