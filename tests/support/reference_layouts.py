# SPDX-License-Identifier: GPL-2.0-or-later
"""The official layouts, read from X.Org, independently from the tables of the firmware.

A layout is {keycode number: levels}. A level is a character, the name of a dead key such as
"dead_acute", STAR, or None. Levels follow `enum key_level`: plain, Shift, AltGr, AltGr+Shift, and
for Ergo-L after ★, after ★ with Shift.
"""

import re
from functools import cache

from tools.common.keymap_file import keycode_values
from tools.common.paths import X11_KEYSYMS, XKB_FRENCH

STAR = "★"

# X11 names of the keys, row by row, and the QMK keycodes at the same places.
KEY_ROWS = {
    "AE": "1 2 3 4 5 6 7 8 9 0 MINS EQL",
    "AD": "Q W E R T Y U I O P LBRC RBRC",
    "AC": "A S D F G H J K L SCLN QUOT",
    "AB": "Z X C V B N M COMM DOT SLSH",
}
_LONE_KEYS = {"TLDE": "GRV", "BKSL": "BSLS", "LSGT": "NUBS", "SPCE": "SPC"}

# Where this keyboard departs from standard bépo, on purpose: {(keycode, level): character}.
BEPO_DEPARTURES = {("KC_MINS", 2): "%", ("KC_MINS", 3): "≠", ("KC_COMM", 3): "µ"}


@cache
def keycodes_by_x11_name():
    """Returns {"AD01": number of KC_Q...}."""
    names = dict(_LONE_KEYS)
    for row, keys in KEY_ROWS.items():
        names |= {f"{row}{rank:02}": key for rank, key in enumerate(keys.split(), 1)}
    return {name: keycode_values()[f"KC_{key}"] for name, key in names.items()}


@cache
def characters_by_keysym():
    """Returns {"eacute": "é"...}."""
    characters = {}
    for line in X11_KEYSYMS.read_text().splitlines():
        match = re.match(r"#define XK_(\w+)\s+0x(\w+)\s*(?:/\*[ (]U\+([0-9A-F]{4}))?", line)
        if not match:
            continue
        name, value, code_point = match[1], int(match[2], 16), match[3]
        if code_point:
            characters[name] = chr(int(code_point, 16))
        elif 0x20 <= value <= 0xFF:  # Latin-1 keysyms are their own code point
            characters[name] = chr(value)
    return characters


def _parse_level(keysym):
    """Converts a level of an X.Org layout."""
    if len(keysym) == 1:
        return keysym
    if keysym == "VoidSymbol":
        return None
    if keysym == "ISO_Level5_Latch":
        return STAR
    if keysym.startswith("dead_"):
        return keysym
    if re.fullmatch(r"U[0-9A-F]{4}", keysym):
        return chr(int(keysym[1:], 16))
    return characters_by_keysym().get(keysym)  # None for the few signs outside our 16 bits


def _read_layout(name):
    """Reads a layout of the "fr" file of X.Org."""
    body = XKB_FRENCH.read_text().split(f'xkb_symbols "{name}" {{')[1].split("\n};")[0]
    layout = {}
    for key, levels in re.findall(r"key <(\w+)>[^\n]*?\[([^\[\]]*)\]\s*\}", body):
        if key in keycodes_by_x11_name():
            layout[keycodes_by_x11_name()[key]] = [_parse_level(level.strip()) for level in levels.split(",")]
    return layout


@cache
def standard_bepo():
    """Returns bépo as published."""
    layout = _read_layout("bepo")
    assert len(layout) == 49, "X.Org changed its bépo"
    return layout


@cache
def standard_bepo_1_1():
    """Returns bépo as standardized in 2019 (NF Z71-300). Its new dead keys have no name in X11."""
    body = XKB_FRENCH.read_text().split('xkb_symbols "bepo_afnor" {')[1].split("\n};")[0]
    layout = {}
    for key, levels in re.findall(r"key <(\w+)>.*?\[([^\[\]]*)\]\s*\}", body):
        if key in keycodes_by_x11_name():
            layout[keycodes_by_x11_name()[key]] = [_parse_level(level.strip()) for level in levels.split(",")]
    assert len(layout) == 49, "X.Org changed its bépo 1.1"
    return layout


@cache
def our_bepo():
    """Returns bépo with the departures of this keyboard."""
    layout = {keycode: list(levels) + [None] * (4 - len(levels)) for keycode, levels in standard_bepo().items()}
    for (keycode, level), character in BEPO_DEPARTURES.items():
        layout[keycode_values()[keycode]][level] = character
    return layout


@cache
def ergol():
    """Returns Ergo-L as published."""
    layout = _read_layout("ergol")
    assert len(layout) >= 45, "X.Org changed its Ergo-L"
    return layout
