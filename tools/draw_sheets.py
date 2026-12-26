# SPDX-License-Identifier: GPL-2.0-or-later
"""Draws the printable cheat sheets: two A4 pages per layout, in each language, as PDF files.

Run it with: python3 -m tools.draw_sheets
"""

import subprocess
import tempfile
from html import escape
from pathlib import Path

from tools.common import svg
from tools.common.firmware_layouts import (
    ALTGR,
    BEPO,
    ERGOL,
    STAR,
    Symbol,
    firmware_layout,
)
from tools.common.keymap_file import DISABLED, TRANSPARENT, keycode_of, layers, physical_keys
from tools.common.labels import LANGUAGES, SPACE_NAMES, label_of
from tools.common.paths import ROOT
from tools.common.strokes import CENTER_COLUMN, THUMB, key_places
from tools.draw_layers import NEEDS_UNICODE
from tools.sheet_texts import KEY_NOTES, LAYER_FOOTERS, LIGHT_NOTES, TAB_PLACES, TITLES

OUTPUT = ROOT / "docs/print"
LAYOUTS = {"bepo": ("Bépo", BEPO), "ergol": ("Ergo-L", ERGOL)}

WIDTH, HEIGHT = 1123, 794  # A4 landscape, at 96 pixels per inch
MARGIN = 42

INK, SOFT_INK = "#14181a", "#4b5559"
DEAD_KEY, ALTGR_INK, STAR_INK = "#b23a00", "#0b4fa8", "#a3126b"
FINGER_COLORS = ["#ffdcec", "#fff0c9", "#d6f3e4", "#dbe8ff", "#eef0f1"]  # little finger to thumb
CYAN, GREEN, YELLOW, PINK = "#cdeff2", "#d6f3e4", "#fff0c9", "#ffdcec"

THUMB_ICONS = {"THUMB_BACKSPACE": ("⌫", "hold_navigation"), "THUMB_ENTER": ("↵", "hold_numbers")}
INDEX_KEYS = {"LEFT_INDEX", "RIGHT_INDEX"}


# ----------------------------------------------------------------------------------------------
# Text
# ----------------------------------------------------------------------------------------------


def rich_text(x, y, line, size, color=INK):
    """Writes a line where *stars* put a part in bold. A star between spaces is a real one."""
    line = line.replace(" * ", " \0 ")
    parts = [part.replace("\0", "*") for part in line.split("*")]
    spans = "".join(
        f'<tspan font-weight="{800 if rank % 2 else 400}">{escape(part)}</tspan>' for rank, part in enumerate(parts)
    )
    return (
        f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-family="{svg.FONT}" '
        f'xml:space="preserve">{spans}</text>'
    )


def note(x, y, width, title, lines):
    """Writes a titled block under a thick rule."""
    drawing = svg.rectangle(x, y, width, 3, fill=INK) + svg.text(x, y + 32, title, 19, INK, weight=800, anchor="start")
    return drawing + "".join(rich_text(x, y + 60 + rank * 24, line, 14.5) for rank, line in enumerate(lines))


# ----------------------------------------------------------------------------------------------
# First page: letters and signs
# ----------------------------------------------------------------------------------------------


def key_corner(key):
    """Returns the place of a key on the first page: left, top, size."""
    unit = 63
    return MARGIN + key.x * unit, 100 + key.y * unit, unit


def draw_sign(x, y, symbol, size, color, *, anchor="start", weight=700):
    """Writes a small sign in a corner. Dead keys get a dot, rare signs a dotted underline."""
    if symbol is None or symbol.text in SPACE_NAMES or symbol.text == " ":
        return ""
    ink = DEAD_KEY if symbol.dead_key else color
    names = {"horn": "ơ", "hook": "ả"}  # their signs only exist on a letter
    drawing = svg.text(x, y, names.get(symbol.dead_key, symbol.text), size, ink, weight=weight, anchor=anchor)
    if symbol.dead_key:
        dot_x = x + (3 if anchor == "end" else size * 0.62 + 4)
        drawing += f'<circle cx="{dot_x:.1f}" cy="{y - size * 0.62:.1f}" r="1.8" fill="{DEAD_KEY}"/>'
    if symbol.text in NEEDS_UNICODE:
        left = x - size * 0.6 if anchor == "end" else x
        drawing += (
            f'<path d="M{left:.1f} {y + 3:.1f}h{size * 0.6:.1f}" stroke="{ink}" stroke-width="1.6" '
            f'stroke-dasharray="1.6 1.8"/>'
        )
    return drawing


def draw_character_key(x, y, unit, levels, is_ergol):
    """Writes everything a key types: large alone, small in the corners with the modifiers."""
    plain, shifted, altgr, altgr_shifted, star, _ = levels
    is_letter = plain.text.isalpha() and not plain.dead_key and shifted and shifted.text == plain.text.upper()
    is_ergol_digit = is_ergol and plain.text.isdigit()  # AltGr gives small digits there: said in a word below
    middle = x + unit / 2
    size = 26 if plain.text in "WwMm@" else 29
    ink = DEAD_KEY if plain.dead_key and plain.text != "★" else INK
    drawing = svg.text(middle, y + 41, plain.text.upper() if is_letter else plain.text, size, ink, weight=800)
    if not is_letter:
        drawing += draw_sign(x + 7, y + 20, shifted, 16, INK)
    if not is_ergol_digit:
        is_capital = altgr and altgr_shifted and altgr_shifted.text == altgr.text.upper()
        if not is_capital:
            drawing += draw_sign(x + unit - 9, y + 19, altgr_shifted, 14, ALTGR_INK, anchor="end")
        drawing += draw_sign(x + unit - 9, y + unit - 9, altgr, 17, ALTGR_INK, anchor="end", weight=800)
    return drawing + draw_sign(x + 7, y + unit - 9, star, 17, STAR_INK, weight=800)


def draw_named_key(name, x, y, unit, height, language):
    """Writes the name of a key that types no character."""
    words, middle = TITLES[language], x + unit / 2
    if name in THUMB_ICONS:
        icon, hint = THUMB_ICONS[name]
        center = y + height / 2
        return svg.text(middle, center - 4, icon, 24, INK, weight=800) + svg.text(
            middle, center + 18, words[hint], 10.5, INK
        )
    if name == "CTRL_ESCAPE":
        return svg.text(middle, y + 30, "Ctrl", 16, INK, weight=800) + svg.text(
            middle, y + 47, words["tap_escape"], 12, INK, weight=400
        )
    return svg.text(middle, y + 37, label_of(name, language), 16, INK, weight=800)


def draw_space_key(x, y, unit, height, levels, language):
    """Writes the space bar, with the visible character it gives in each layout."""
    drawing = svg.text(x + unit / 2, y + height / 2 - 6, label_of("KC_SPC", language), 14, INK, weight=800)
    drawing += draw_sign(x + unit - 9, y + height - 12, levels[ALTGR], 17, ALTGR_INK, anchor="end", weight=800)
    return drawing + draw_sign(x + 9, y + height - 6, levels[STAR], 19, STAR_INK, weight=800)


def draw_finger_names(language):
    """Writes the finger above each column."""
    drawing = ""
    for key, place in zip(physical_keys(), key_places(), strict=True):
        if place.row != 0 or place.column in (CENTER_COLUMN, 5):
            continue
        x, y, unit = key_corner(key)
        drawing += svg.text(x + unit / 2, y - 6, TITLES[language]["fingers"][place.finger], 11.5, SOFT_INK, weight=600)
    return drawing


def draw_example_key(is_ergol, language):
    """Explains where each character is written, on a sample key."""
    words, x, y = TITLES[language], 690, 24
    sample = {
        True: [Symbol("."), Symbol(":"), Symbol("|"), Symbol("¦"), Symbol("…"), None],
        False: [Symbol("("), Symbol("4"), Symbol("["), Symbol("≤"), None, None],
    }[is_ergol]
    third = ("after_star", STAR_INK) if is_ergol else ("dead_key", DEAD_KEY)
    lines = [("top_left", INK), ("bottom_right", ALTGR_INK), third]
    drawing = svg.rectangle(x, y, 60, 60, radius=8, fill="#fff", stroke=INK, stroke_width=1.5)
    drawing += draw_character_key(x - 1, y - 1, 63, sample, False)
    for rank, (key, color) in enumerate(lines):
        drawing += svg.text(x + 72, y + 14 + rank * 19, words[key], 13, color, weight=600, anchor="start")
    return drawing


def draw_first_page(name, language):
    """Draws the letters and signs of a layout."""
    title, layout = LAYOUTS[name]
    is_ergol = layout == ERGOL
    title_width = 150 if is_ergol else 106
    drawing = svg.text(MARGIN, 66, title, 40, INK, weight=800, anchor="start")
    subtitle = TITLES[language]["keys"]
    drawing += svg.text(MARGIN + title_width, 66, subtitle, 17, SOFT_INK, weight=400, anchor="start")
    drawing += draw_example_key(is_ergol, language) + draw_finger_names(language)

    for key, place, key_name in zip(physical_keys(), key_places(), layers()[name.upper()], strict=True):
        is_encoder = place.finger == THUMB and place.column == CENTER_COLUMN
        if is_encoder:
            continue
        x, y, unit = key_corner(key)
        height = key.height * unit
        border = 2.6 if place.is_home else 1.2
        frame = {"radius": 8, "fill": FINGER_COLORS[place.finger], "stroke": INK, "stroke_width": border}
        drawing += svg.rectangle(x + 2, y + 2, unit - 4, height - 4, **frame)
        levels = firmware_layout(layout).get(keycode_of(key_name)) if keycode_of(key_name) else None
        if key_name == "KC_SPC":
            drawing += draw_space_key(x, y, unit, height, levels, language)
        elif levels:
            drawing += draw_character_key(x, y, unit, levels, is_ergol)
        else:
            drawing += draw_named_key(key_name, x, y, unit, height, language)
        if key_name in INDEX_KEYS:
            drawing += svg.rectangle(x + unit / 2 - 9, y + unit - 9, 18, 3, fill=INK)

    notes = [*KEY_NOTES[language][name], KEY_NOTES[language]["both"]]
    for rank, (note_title, lines) in enumerate(notes):
        drawing += note(MARGIN + rank * 357, 492, 325, note_title, lines)
    footer = svg.text(MARGIN, 742, KEY_NOTES[language]["footer"], 13, SOFT_INK, weight=400, anchor="start")
    return svg.document(WIDTH, HEIGHT, "#fff", drawing + footer)


# ----------------------------------------------------------------------------------------------
# Second page: the layers
# ----------------------------------------------------------------------------------------------

# Colors that group the keys of each layer.
GROUPS = {
    "NAVIGATION": {
        CYAN: "KC_UP KC_DOWN KC_LEFT KC_RGHT LINE_START LINE_END KC_PGUP KC_PGDN WORD_LEFT WORD_RIGHT",
        PINK: "KC_DEL KC_BSPC ERASE_WORD",
        YELLOW: "UNDO CUT COPY PASTE",
        GREEN: "KC_LGUI KC_LALT KC_LCTL KC_LSFT",
    },
    "NUMBERS": {
        GREEN: " ".join(f"FIXED('{digit}')" for digit in range(10)),
        YELLOW: "FIXED('+') FIXED('-') FIXED('*') FIXED('/') FIXED(',') FIXED('.') FIXED('=') FIXED('%') "
        "FIX_EURO FIX_PRIME FIX_DOUBLE_PRIME FIX_DEGREE FIX_PER_MILLE",
        PINK: "KC_BSPC",
    },
    "SETTINGS": {
        PINK: "QK_BOOT",
        GREEN: "SET_LAYOUT_BEPO SET_LAYOUT_ERGOL",
        CYAN: "SET_SYSTEM_WINDOWS SET_SYSTEM_LINUX SET_SYSTEM_MACOS SET_HOST_US SET_HOST_FR "
        "SET_HOST_BEPO SET_HOST_ERGOL",
        YELLOW: "KC_VOLD KC_MUTE KC_VOLU KC_MPRV KC_MPLY KC_MNXT",
    },
}


def group_color(layer, name):
    """Returns the color of a key of a layer."""
    return next((color for color, names in GROUPS[layer].items() if name in names.split()), "#fff")


def layer_label_size(label):
    """Chooses the size of a label from its length."""
    longest = max(map(len, label.split("\n")))
    sizes = {1: 20, 2: 14, 3: 14, 4: 11, 5: 11, 6: 11, 7: 9.5}
    return sizes.get(longest, 8.6)


def draw_layer(layer, x, y, unit, language, *, held=(), keys=None, shift=0.0):
    """Draws a layer, or some of its keys. `shift` moves the keys to the left, in key widths."""
    drawing = ""
    for key, place, name, base in zip(physical_keys(), key_places(), layers()[layer], layers()["BEPO"], strict=True):
        is_encoder = place.finger == THUMB and place.column == CENTER_COLUMN
        if is_encoder or (keys and not keys(place)):
            continue
        left, top, height = x + (key.x - shift) * unit, y + key.y * unit, key.height * unit
        is_held = base in held
        label = "" if name in (TRANSPARENT, DISABLED) else label_of(name, language)
        fill = INK if is_held else group_color(layer, name) if label else "#fff"
        frame = {"radius": 6, "fill": fill, "stroke": INK if label or is_held else "#9aa3a6", "stroke_width": 1.2}
        drawing += svg.rectangle(left + 1.5, top + 1.5, unit - 3, height - 3, **frame)
        text = TITLES[language]["hold"] if is_held else label
        if text:
            ink, size = "#fff" if is_held else INK, layer_label_size(text)
            drawing += svg.centered_text(left + unit / 2, top + height / 2, text, size, ink, weight=700)
    return drawing


def draw_layer_title(x, y, title, explanation):
    """Writes the name of a layer and how to reach it."""
    return svg.text(x, y, title, 19, INK, weight=800, anchor="start") + svg.text(
        x + len(title) * 11.5 + 14, y, explanation, 14, INK, weight=400, anchor="start"
    )


def draw_second_page(name, language):
    """Draws the layers, which are the same in both layouts."""
    title, _ = LAYOUTS[name]
    words, unit, column = TITLES[language], 44.5, 814
    drawing = svg.text(MARGIN, 66, f"{title}, {words['layers']}", 40, INK, weight=800, anchor="start")
    drawing += draw_layer_title(MARGIN, 106, *words["navigation"])
    drawing += draw_layer("NAVIGATION", MARGIN, 120, unit, language, held=["THUMB_BACKSPACE"])
    drawing += draw_layer_title(MARGIN, 412, *words["numbers"])
    drawing += draw_layer("NUMBERS", MARGIN, 426, unit, language, held=["THUMB_ENTER"])

    settings_title, how = words["settings"]
    drawing += svg.text(column, 106, settings_title, 19, INK, weight=800, anchor="start")
    drawing += svg.text(column, 126, how, 14, INK, weight=400, anchor="start")
    drawing += draw_layer(
        "SETTINGS", column, 138, unit, language, keys=lambda place: place.hand == 0 and place.finger != THUMB
    )
    drawing += svg.text(column, 356, words["settings_right"], 14, INK, weight=600, anchor="start")
    drawing += draw_layer(
        "SETTINGS",
        column,
        322,
        unit,
        language,
        keys=lambda place: place.hand == 1 and place.row in (1, 2),
        shift=10.5,
    )
    drawing += note(column, 482, 268, *LIGHT_NOTES[language])
    tab = TAB_PLACES[language][name]
    for rank, line in enumerate(LAYER_FOOTERS[language]):
        drawing += rich_text(MARGIN, 726 + rank * 24, line.format(tab=tab), 13.5)
    return svg.document(WIDTH, HEIGHT, "#fff", drawing)


def save_pdf(path, pages):
    """Writes SVG pages to an A4 PDF file."""
    with tempfile.TemporaryDirectory() as folder:
        files = []
        for rank, page in enumerate(pages):
            files.append(Path(folder) / f"{rank}.svg")
            files[-1].write_text(page)
        size = ["--width", "297mm", "--height", "210mm", "--page-width", "297mm", "--page-height", "210mm"]
        subprocess.run(["rsvg-convert", "--format", "pdf", *size, "--output", path, *files], check=True)


def main():
    """Draws every sheet in every language."""
    for language in LANGUAGES:
        (OUTPUT / language).mkdir(parents=True, exist_ok=True)
        for name in LAYOUTS:
            path = OUTPUT / language / f"{name}.pdf"
            save_pdf(path, [draw_first_page(name, language), draw_second_page(name, language)])
            print(path)


if __name__ == "__main__":
    main()
