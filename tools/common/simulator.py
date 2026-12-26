# SPDX-License-Identifier: GPL-2.0-or-later
"""Runs the compiled firmware. The commands are described at the top of tests/simulator/*.c."""

import os
import subprocess
from dataclasses import dataclass

from .paths import SIMULATORS

KEYBOARD = "keyboard_simulator"
KEYBOARD_WITH_HOME_ROW_MODS = "keyboard_simulator_home_row"
DISPLAY = "display_simulator"

LONG_PRESS = 250  # ms: more than TAPPING_TERM


def run(program, script, **environment):
    """Runs a simulator on a script, and returns the lines it prints. A crash is an error."""
    result = subprocess.run(
        [SIMULATORS / program],
        input=script,
        capture_output=True,
        text=True,
        env={**os.environ, **{name: str(value) for name, value in environment.items()}},
    )
    if result.returncode:
        raise RuntimeError(f"{program} crashed:\n{result.stderr[-2000:]}")
    return result.stdout.splitlines()


def wait(milliseconds):
    """Script: lets time go by."""
    return f"T {milliseconds}\n"


def press(key):
    """Script: presses a physical key."""
    return f"K {key.row} {key.column} 1\n"


def release(key):
    """Script: releases a physical key."""
    return f"K {key.row} {key.column} 0\n"


def tap(key):
    """Script: presses and releases a physical key."""
    return press(key) + release(key)


def reports(lines):
    """Converts the lines of the keyboard simulator to [(modifiers, keys)]."""
    numbers = [[int(field) for field in line.split()[1:]] for line in lines if line.startswith("R")]
    return [(modifiers, keys) for modifiers, *keys in numbers]


@dataclass(frozen=True)
class Snapshot:
    """What one half shows at a given moment."""

    leds: tuple  # 70 colors (red, green, blue), left half first
    screen: tuple  # 512 bytes, see `picture_t` in canvas.h. All 0 when it is off


def snapshots(script, **environment):
    """Runs a script on the display simulator, and returns its snapshots (command S) in order."""
    lines = run(DISPLAY, script, **environment)
    leds = [tuple(tuple(map(int, color.split(","))) for color in line.split()[2:]) for line in lines if line[0] == "S"]
    screens = [tuple(map(int, line.split()[1:])) for line in lines if line[0] == "O"]
    return [Snapshot(*pair) for pair in zip(leds, screens, strict=True)]
