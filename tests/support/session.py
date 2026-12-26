# SPDX-License-Identifier: GPL-2.0-or-later
"""Connects the simulated keyboard to the simulated computer."""

from dataclasses import replace

from tools.common.simulator import KEYBOARD, reports, run

from .computer import Computer, UnicodeInput


def play(host, layout, cases, *, program=KEYBOARD, unicode_input=UnicodeInput.OFF, num_lock=True):
    """Types several scripts on a simulated computer.

    `cases` is {name: script}. Returns {name: Computer as it was at the end of the case}. The
    computer keeps its state from one case to the next, like a real one.
    """
    names = list(cases)
    setup = f"H {host:d}\nD {layout:d}\nW {unicode_input:d}\nN {num_lock:d}\n"
    lines = run(program, setup + "".join(f"#{rank}\n{cases[name]}" for rank, name in enumerate(names)))

    computer = Computer(host, unicode_input, num_lock)
    results, current = {}, None
    for line in lines:
        if line.startswith("#"):
            if current is not None:
                results[current] = replace(computer)
            current = names[int(line[1:])]
            computer.start_case()
        elif current is not None:
            for modifiers, keys in reports([line]):
                computer.read_report(modifiers, keys)
    results[current] = replace(computer)
    return results
