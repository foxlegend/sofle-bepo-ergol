# SPDX-License-Identifier: GPL-2.0-or-later
"""Connects the simulated keyboard to the simulated computer."""

from copy import copy

from tools.common.simulator import KEYBOARD, reports, run

from .computer import System, UnicodeInput
from .linux_computer import LinuxComputer
from .mac_computer import MacComputer
from .windows_computer import WindowsComputer


def _make_computer(host, unicode_input, num_lock, caps_lock):
    """Starts a computer of the right kind."""
    if host.system == System.LINUX:
        return LinuxComputer(host, unicode_input, caps_lock=caps_lock)
    if host.system == System.MACOS:
        return MacComputer(host, unicode_input, caps_lock=caps_lock)
    return WindowsComputer(host, unicode_input, num_lock=num_lock, caps_lock=caps_lock)


def settings_script(host, layout, unicode_input=UnicodeInput.OFF):
    """Script: sets the keyboard for a computer and a layout, without using its keys."""
    return f"S {host.system:d}\nH {host.layout:d}\nD {layout:d}\nW {unicode_input:d}\n"


def play(
    host, layout, cases, *, program=KEYBOARD, unicode_input=UnicodeInput.OFF, num_lock=True, caps_lock=False, setup=None
):
    """Types several scripts on a simulated computer.

    The keyboard is set for this computer first, unless `setup` is a script that does it. `cases` is
    {name: script}. Returns {name: Computer as it was at the end of the case}. The computer keeps its
    state from one case to the next, like a real one.
    """
    names = list(cases)
    setup = setup or settings_script(host, layout, unicode_input)
    scripts = "".join(f"#{rank}\n{cases[name]}" for rank, name in enumerate(names))
    lines = run(program, f"{setup}N {num_lock:d}\nC {caps_lock:d}\n{scripts}")

    computer = _make_computer(host, unicode_input, num_lock, caps_lock)
    results, current = {}, None
    for line in lines:
        if line.startswith("#"):
            if current is not None:
                results[current] = copy(computer)
            current = names[int(line[1:])]
            computer.start_case()
        elif current is not None:
            for modifiers, keys in reports([line]):
                computer.read_report(modifiers, keys)
    results[current] = copy(computer)
    return results
