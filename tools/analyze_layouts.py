# SPDX-License-Identifier: GPL-2.0-or-later
"""Compares the ergonomics of bépo and Ergo-L on this keyboard, for French, English and code.

Run it with: python3 -m tools.analyze_layouts. It prints the measures and updates the numbers of
the web site, docs/js/data/analysis.js.
"""

import json
import re
from collections import Counter
from dataclasses import asdict, dataclass
from itertools import pairwise

from tools.common.firmware_layouts import BEPO, ERGOL
from tools.common.paths import ERGOL as ERGOL_SOURCES
from tools.common.paths import KALAMINE, QMK, ROOT
from tools.common.strokes import CENTER_COLUMN, THUMB, character_strokes, key_places

OUTPUT = ROOT / "docs/js/data/analysis.js"
LAYOUTS = {"bepo": BEPO, "ergol": ERGOL}
BLANKS = " \t\n"


@dataclass
class Measures:
    """What the analysis measures. Everything is a share of the strokes, or of the pairs of strokes."""

    same_finger: float  # two different keys in a row with the same finger: the hardest movement
    left_index_load: float
    right_little_finger_load: float
    inward_rolls: float  # two fingers of a hand in a row, towards the index: the easiest movement
    alternation: float  # the other hand types the next key
    redirections: float  # three keys with one hand, changing direction
    lateral_stretches: float  # the index reaches the center column next to the middle finger
    with_modifier: float  # strokes that need Shift or AltGr


def read_corpora():
    """Returns {name: text}. Code is stripped of its indentation and of its block comments."""
    straight_quotes = str.maketrans({"’": "'", "“": '"', "”": '"'})
    french = (ERGOL_SOURCES / "corpus/fr.txt").read_text(errors="ignore").replace("’", "'")
    english = (ERGOL_SOURCES / "corpus/en.txt").read_text(errors="ignore").translate(straight_quotes)

    paths = [
        *sorted(KALAMINE.glob("kalamine/*.py")),
        *sorted(path for path in ERGOL_SOURCES.glob("code/[cdklsx]*.js") if "purify" not in path.name),
        *sorted(QMK.glob("quantum/*.c")),
        *sorted(QMK.glob("lib/python/qmk/*.py")),
    ]
    code = "\n".join(path.read_text(errors="ignore") for path in paths)
    code = re.sub(r"/\*.*?\*/", "", code, flags=re.S)
    return {"french": french, "english": english, "code": re.sub(r"(?m)^[ \t]+", "", code)}


def to_strokes(text, strokes_of):
    """Converts a text to strokes. None marks a pause: a blank, or a character the layout lacks."""
    strokes = []
    for character in text:
        found = None if character in BLANKS else strokes_of.get(character)
        strokes += found or [None]
    return strokes


def is_redirection(first, second, third):
    """Tells whether three keys of one hand change direction, as in "sef" on QWERTY."""
    keys = (first, second, third)
    one_hand = len({key.hand for key in keys}) == 1 and all(key.finger != THUMB for key in keys)
    return one_hand and (second.finger - first.finger) * (third.finger - second.finger) < 0


def measure_pairs(strokes):
    """Classifies the pairs of strokes that follow each other without a pause."""
    places, counts = key_places(), Counter()
    pairs = Counter((a[0], b[0]) for a, b in pairwise(strokes) if a and b)
    for (first, second), count in pairs.items():
        a, b = places[first], places[second]
        if a.hand != b.hand or THUMB in (a.finger, b.finger):
            counts["alternation"] += count
        elif first != second and a.finger == b.finger:
            counts["same_finger"] += count
        elif first != second:
            counts["inward_rolls"] += count if b.finger > a.finger else 0
            is_stretch = {a.finger, b.finger} == {2, 3} and CENTER_COLUMN in (a.column, b.column)
            counts["lateral_stretches"] += count if is_stretch else 0
    total = sum(pairs.values())
    return {name: counts[name] / total for name in ("alternation", "same_finger", "inward_rolls", "lateral_stretches")}


def measure(text, layout):
    """Measures a text typed in a layout."""
    places, strokes = key_places(), to_strokes(text, character_strokes(layout))
    pressed = [stroke for stroke in strokes if stroke]
    loads = Counter((places[key].hand, places[key].finger) for key, _ in pressed)
    triples = Counter(
        (a[0], b[0], c[0]) for a, b, c in zip(strokes, strokes[1:], strokes[2:], strict=False) if a and b and c
    )
    redirections = sum(count for keys, count in triples.items() if is_redirection(*(places[key] for key in keys)))
    return Measures(
        left_index_load=loads[0, 3] / len(pressed),
        right_little_finger_load=loads[1, 0] / len(pressed),
        redirections=redirections / triples.total(),
        with_modifier=sum(level > 0 for _, level in pressed) / len(pressed),
        **measure_pairs(strokes),
    )


def main():
    """Measures every text in every layout."""
    results = {
        corpus: {name: asdict(measure(text, layout)) for name, layout in LAYOUTS.items()}
        for corpus, text in read_corpora().items()
    }
    print(f"{'':28}" + "".join(f"{corpus + ' ' + name:>16}" for corpus in results for name in LAYOUTS))
    for measure_name in Measures.__dataclass_fields__:
        values = (results[corpus][name][measure_name] for corpus in results for name in LAYOUTS)
        print(f"{measure_name:28}" + "".join(f"{100 * value:15.2f}%" for value in values))

    rounded = json.dumps(results, indent=4, default=str)
    rounded = re.sub(r"\d\.\d+(e-\d+)?", lambda match: f"{float(match[0]):.4f}", rounded)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(
        "// SPDX-License-Identifier: GPL-2.0-or-later\n"
        "// GENERATED by tools/analyze_layouts.py: do not edit.\n\n"
        "/** Share of the strokes, or of the pairs of strokes: {corpus: {layout: {measure: 0 to 1}}}. */\n"
        f"export const ANALYSIS = {rounded};\n"
    )


if __name__ == "__main__":
    main()
