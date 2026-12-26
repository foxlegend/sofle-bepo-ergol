# SPDX-License-Identifier: GPL-2.0-or-later
"""Random typing on every key: no crash, no memory error, and nothing stays pressed."""

import itertools
import random
import unittest

from tools.common.keymap_file import find_key, layers, physical_keys
from tools.common.simulator import DISPLAY, KEYBOARD, press, release, reports, run, tap, wait

from .support.typist import ALTGR, NAVIGATION, Layout, Typist

KEY_EVENTS = 250
MOST_KEYS_HELD = 5
SCENE_COUNT = 4
SYSTEM_SETTINGS = ("SET_SYSTEM_WINDOWS", "SET_SYSTEM_LINUX", "SET_SYSTEM_MACOS")
HOST_SETTINGS = ("SET_HOST_US", "SET_HOST_FR", "SET_HOST_BEPO", "SET_HOST_ERGOL")
LAYOUT_SETTINGS = ("SET_LAYOUT_BEPO", "SET_LAYOUT_ERGOL")


def setting(name):
    """Script: taps a key of the Settings layer, slowly enough to be certain."""
    user = Typist(Layout.BEPO)
    inner = user.press(ALTGR) + wait(60) + tap(find_key("SETTINGS", name)) + user.release(ALTGR)
    return user.hold(NAVIGATION, inner) + wait(300)


def random_typing(generator):
    """Script: hits keys at random, short, long and overlapping, then releases everything."""
    flash_key = physical_keys()[layers()["SETTINGS"].index("QK_BOOT")]
    candidates = [key for key in physical_keys() if key != flash_key]
    script, held = "", []
    for _ in range(KEY_EVENTS):
        key = generator.choice(candidates)
        if key in held:
            held.remove(key)
            script += release(key)
        else:
            held.append(key)
            script += press(key)
        if len(held) > MOST_KEYS_HELD:
            script += release(held.pop(generator.randrange(len(held))))
        if generator.random() < 0.15:
            script += wait(generator.choice((60, 250, 900)))
    return script + "".join(map(release, held)) + wait(2500)


class EnduranceTest(unittest.TestCase):
    """The simulators are compiled with sanitizers: any illegal memory access stops them."""

    def test_random_typing(self):
        """Every computer, every layout, every scene, both halves."""
        generator = random.Random(4)
        computers = itertools.cycle(itertools.product(SYSTEM_SETTINGS, HOST_SETTINGS))
        for layout, _ in itertools.product(LAYOUT_SETTINGS, range(12)):
            system, host = next(computers)
            with self.subTest(layout=layout, system=system, host=host):
                script = setting(layout) + setting(system) + setting(host)
                script += "".join(random_typing(generator) + setting("SET_SCENE") for _ in range(SCENE_COUNT))
                run(DISPLAY, script + "S end\n")
                run(DISPLAY, script + "S end\n", RIGHT_HALF=1)
                self.assertEqual(reports(run(KEYBOARD, script))[-1], (0, []), "something stays pressed")
