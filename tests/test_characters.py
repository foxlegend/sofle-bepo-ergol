# SPDX-License-Identifier: GPL-2.0-or-later
"""Every character and every accent of both layouts, on every computer."""

import itertools

from tools.common.keymap_file import find_key
from tools.common.paths import ERGOL
from tools.common.simulator import tap

from .support.computer import FOREIGN_HOSTS, Host, HostLayout
from .support.reference_layouts import STAR, standard_bepo
from .support.typing_test_case import EVERY_SETTING, FOREIGN_SETTINGS, TypingTestCase, expected_text
from .support.typist import NAVIGATION, NUMBERS, SHIFT, Layout, Typist

# Characters of standard bépo that this keyboard has on another layer: {character: (layer key, layer, keycode)}.
BEPO_CHARACTERS_ON_LAYERS = {
    "ê": (NAVIGATION, "NAVIGATION", "FIX_E_CIRCUMFLEX"),
    "‰": (NUMBERS, "NUMBERS", "FIX_PER_MILLE"),
    "′": (NUMBERS, "NUMBERS", "FIX_PRIME"),
    "″": (NUMBERS, "NUMBERS", "FIX_DOUBLE_PRIME"),
}

# What French has beyond ASCII.
FRENCH = "éèêëàâçîïôùûüœæÉÈÊÀÇŒ«»’€"

PANGRAM = (
    "Dès Noël, où un zéphyr haï me vêt de glaçons würmiens, je dîne d’exquis rôtis de bœuf au kir, à l’aÿ d’âge "
    "mûr, & cætera ! ÀÉÈÇ « 12 345,67 € » [a] {b} if (x != y && z >= 0) { s = \"C:\\tmp\" + 'q'; } "
    "~/.bashrc | grep -v '#' > out_2 ; a@b.fr 100 % … — `ls` $HOME * ^ ? éé ''"
)


def is_character(symbol):
    """Tells characters from dead keys, ★ and empty places."""
    return symbol is not None and len(symbol) == 1 and symbol != STAR


class CharactersTest(TypingTestCase):
    """What each key types."""

    def test_every_place_of_both_layouts(self):
        """Each key gives the character of the official layout, at every level."""
        for layout, (host, unicode_input) in itertools.product(Layout, EVERY_SETTING):
            typist = Typist(layout)
            cases = {
                f"key {keycode} level {level}": (
                    typist.type_place(keycode, level),
                    expected_text(character, host, unicode_input),
                )
                for keycode, levels in typist.levels.items()
                for level, character in enumerate(levels)
                if keycode in typist.keys and is_character(character)
            }
            self.assertGreater(len(cases), 150)
            self.assert_typed(host, layout, cases, unicode_input=unicode_input)

    def test_nothing_of_the_layouts_is_lost(self):
        """Every character and dead key of the official layouts has a place on this keyboard."""
        standard = {symbol for levels in standard_bepo().values() for symbol in levels if symbol}
        reachable = set(Typist(Layout.BEPO).places) | set(BEPO_CHARACTERS_ON_LAYERS) | {"Ê"}
        self.assertEqual(standard - reachable, set())
        self.assertEqual(Typist(Layout.ERGOL).missing(), set())

    def test_bepo_characters_on_layers(self):
        """The characters that had no room on the base layer are on the layers."""
        typist = Typist(Layout.BEPO)
        for host, unicode_input in FOREIGN_SETTINGS:
            cases = {
                character: (
                    typist.hold(layer_key, tap(find_key(layer, name))),
                    expected_text(character, host, unicode_input),
                )
                for character, (layer_key, layer, name) in BEPO_CHARACTERS_ON_LAYERS.items()
            }
            e_circumflex = tap(find_key("NAVIGATION", "FIX_E_CIRCUMFLEX"))
            shifted = typist.press(SHIFT) + e_circumflex + typist.release(SHIFT)
            cases["Ê"] = typist.hold(NAVIGATION, shifted), "Ê"
            self.assert_typed(host, Layout.BEPO, cases, unicode_input=unicode_input)

    def test_replacements(self):
        """On Windows, a rare sign is written with plain ones. An accented letter never loses its accent."""
        for host in (Host.WINDOWS_US, Host.WINDOWS_AZERTY):
            bepo, ergol = Typist(Layout.BEPO), Typist(Layout.ERGOL)
            in_bepo = {
                c: (bepo.type("x") + bepo.type(c) + bepo.type("0"), f"x{t}0") for c, t in (("≤", "<="), ("≠", "!="))
            }
            in_ergol = {c: (ergol.type(c), t) for c, t in (("₂", "2"), ("⁴", "^4"), ("≥", ">="))}
            in_ergol["¯ then a"] = ergol.type("dead_macron") + ergol.type("a"), ""
            self.assert_typed(host, Layout.BEPO, in_bepo)
            self.assert_typed(host, Layout.ERGOL, in_ergol)

    def test_what_french_needs(self):
        """French needs no replacement and no Unicode input, except … – — on a Linux set to US International."""
        for host in FOREIGN_HOSTS:
            for layout in Layout:
                user = Typist(layout)
                cases = {
                    c: ("".join(user.type_place(*place) for place in user.spell(c)), c)
                    for c in "éèêëàâçîïôùûüœæÉÈÊÀÇŒ«»’€"
                }
                if host != Host.LINUX_US:
                    cases |= {c: (user.type(c), c) for c in "…–—"}
                self.assert_typed(host, layout, cases)

    def test_num_lock_does_not_matter(self):
        """Alt codes need Num Lock: the keyboard turns it on when it is off, then off again."""
        typist = Typist(Layout.BEPO)
        for host in (Host.WINDOWS_US, Host.WINDOWS_AZERTY):
            cases = {c: (typist.type(c), c) for c in "œ…–—“”Éç"}
            self.assert_typed(host, Layout.BEPO, cases, num_lock=False)


class AccentsTest(TypingTestCase):
    """What each dead key gives with each letter."""

    def cases(self, typist, host, unicode_input):
        """Builds every combination the layout can type."""
        cases = {}
        for name, dead_key in typist.accents():
            accent = typist.type(name)
            followed_by_space = dead_key.sign if typist.layout == Layout.BEPO else dead_key.then_space
            combinations = [
                (f"{name} + {letter}", accent + typist.type(letter), result)
                for letter, result in dead_key.pairs
                if letter in typist.places
            ]
            combinations.append((f"{name} + space", accent + typist.type(" "), followed_by_space))
            combinations.append((f"{name} twice", accent * 2, dead_key.sign))
            for case, script, result in combinations:
                cases[case] = script, expected_text(result, host, unicode_input)
        return cases

    def test_every_accent(self):
        """Each dead key combines with each letter, stands alone before a space, and doubles."""
        for layout, (host, unicode_input) in itertools.product(Layout, EVERY_SETTING):
            if (layout, host.layout) == (Layout.BEPO, HostLayout.BEPO):
                continue  # the computer handles its own dead keys
            typist = Typist(layout)
            cases = self.cases(typist, host, unicode_input)
            self.assertGreater(len(cases), 250)
            self.assert_typed(host, layout, cases, unicode_input=unicode_input)

    def test_accent_that_does_not_combine(self):
        """The sign comes first, then the letter: nothing disappears."""
        for layout, host in itertools.product(Layout, FOREIGN_HOSTS):
            typist = Typist(layout)
            script = typist.type("dead_circumflex") + typist.type("b")
            self.assert_typed(host, layout, {"^ then b": (script, "^b")})


class TextTest(TypingTestCase):
    """Whole texts, typed fast."""

    def test_overlapping_keys(self):
        """A key may go down before the previous one is up: no character is lost or swapped."""
        corpus = "".join((ERGOL / f"corpus/{language}.txt").read_text()[:4000] for language in ("en", "fr"))
        for layout in Layout:
            typist = Typist(layout)
            text = "".join(c for c in corpus + PANGRAM if typist.spell(c))
            self.assertGreater(len(text), 7000)
            hosts = Host if layout == Layout.ERGOL else FOREIGN_HOSTS
            for host in hosts:
                self.assert_typed(host, layout, {"text": (typist.type_fast(text), expected_text(text, host))})
