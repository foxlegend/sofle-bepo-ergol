# SPDX-License-Identifier: GPL-2.0-or-later
"""Checks that KNOWN_GAPS.md tells the truth about the signs that do not come out.

To write the table again after a change: python3 -m tests.test_known_gaps
"""

import re
import unittest

from tools.common.paths import ROOT

from .support.computer import Host, HostLayout, System
from .support.reference_layouts import STAR
from .support.session import play
from .support.typist import Layout, Typist

DOCUMENT = ROOT / "KNOWN_GAPS.md"
TABLE = re.compile(r"(<!-- measured -->\n(?:\|[^\n]*\n){2})(.*?)(<!-- /measured -->)", re.S)

SYSTEM_NAMES = {System.WINDOWS: "Windows", System.LINUX: "Linux", System.MACOS: "macOS"}
LAYOUT_NAMES = {
    HostLayout.US: "US",
    HostLayout.AZERTY: "AZERTY",
    HostLayout.BEPO: "bépo",
    HostLayout.ERGOL: "Ergo-L",
    HostLayout.AZERTY_STANDARD: "standard AZERTY",
    HostLayout.AZERTY_BASIC: "“French”",
    HostLayout.AZERTY_PLAIN: "“French (AZERTY)”",
}
INVISIBLE = {"\u00a0": "no-break space", "\u202f": "narrow no-break space", "\u2011": "no-break hyphen"}


def scripts_of(user):
    """Returns two {character: script}: what the keys of a layout bear, and what its accents add."""
    on_keys = {
        character: user.type_place(keycode, level)
        for keycode, levels in user.levels.items()
        for level, character in enumerate(levels)
        if keycode in user.keys and character and len(character) == 1 and character != STAR
    }
    accented = {
        result: user.type(name) + user.type(letter)
        for name, dead_key in user.accents()
        for letter, result in dead_key.pairs
        if letter in user.places and result not in on_keys
    }
    return on_keys, accented


def list_signs(characters):
    """Writes a list of signs in a fixed order, naming the invisible ones."""
    visible = [character for character in sorted(characters) if character not in INVISIBLE]
    named = [INVISIBLE[character] for character in sorted(characters) if character in INVISIBLE]
    return ", ".join([" ".join(visible), *named] if visible else named) or "–"


def measure(host):
    """Types everything on a computer, and returns its row of the table."""
    replaced, lost, lost_accents = set(), set(), []
    for layout in Layout:
        on_keys, accented = scripts_of(Typist(layout))
        results = play(host, layout, on_keys | accented)
        replaced |= {character for character in on_keys if results[character].text not in ("", character)}
        lost |= {character for character in on_keys if not results[character].text}
        lost_accents.append(str(sum(not results[character].text for character in accented)))
    name = f"{SYSTEM_NAMES[host.system]}, {LAYOUT_NAMES[host.layout]}"
    return f"| {name} | {list_signs(replaced)} | {list_signs(lost)} | {', '.join(lost_accents)} |\n"


class KnownGapsTest(unittest.TestCase):
    """The document and the firmware must agree."""

    def test_table(self):
        """Every row is what the simulated computers receive."""
        rows = TABLE.search(DOCUMENT.read_text())[2].splitlines(keepends=True)
        self.assertEqual(rows, [measure(host) for host in Host])

    def test_number_of_accents(self):
        """The totals given in the text are right."""
        for layout in Layout:
            _, accented = scripts_of(Typist(layout))
            self.assertRegex(DOCUMENT.read_text(), rf"the {len(accented)}\b")


if __name__ == "__main__":
    measured = "".join(measure(host) for host in Host)
    DOCUMENT.write_text(TABLE.sub(lambda match: match[1] + measured + match[3], DOCUMENT.read_text()))
