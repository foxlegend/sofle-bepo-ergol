# SPDX-License-Identifier: GPL-2.0-or-later
"""Draws the map of each layer, in both languages. Run it with: python3 -m tools.draw_layers

The images show what keymap.c and layouts.c really contain: nothing is written twice.
"""

from dataclasses import dataclass

from tools.common import svg
from tools.common.firmware_layouts import (
    ALTGR,
    ALTGR_SHIFTED,
    BEPO,
    ERGOL,
    PLAIN,
    SHIFTED,
    STAR,
    STAR_SHIFTED,
    firmware_layout,
)
from tools.common.keymap_file import DISABLED, TRANSPARENT, keycode_of, layers, physical_keys
from tools.common.labels import LANGUAGES, SPACE_NAMES, label_of
from tools.common.paths import IMAGES

UNIT = 150  # pixels per key
MARGIN = 60
KEYS_TOP = 200
GAP_REMOVED = 2  # key widths taken out of the middle of the keyboard
WIDTH = int(14.5 * UNIT) + 2 * MARGIN
HEIGHT = KEYS_TOP + int(5.75 * UNIT) + 150

INK, SOFT_INK, PALE_INK = "#1c2430", "#566173", "#a3abb7"
BLUE, RED, PURPLE = "#1f5fbf", "#c2410c", "#7c3aed"


@dataclass(frozen=True)
class Style:
    """Colors of a key."""

    fill: str
    border: str
    ink: str


CHARACTER = Style("#ffffff", "#cfd5de", INK)
FUNCTION = Style("#e6eaf0", "#c3cad5", "#3a4555")
UNUSED = Style("#f1f3f6", "#e3e7ec", PALE_INK)
HELD = Style(BLUE, BLUE, "#ffffff")
ACTIVE = Style("#dcebff", "#8db8f0", "#123f80")

ENCODERS = (42, 43)  # ranks of the two round keys

# Characters that only Unicode input can type on Windows, in US International or AZERTY. Most of
# them are replaced when it is off, see replacements.c.
NEEDS_UNICODE = set("⁰⁴⁵⁶⁷⁸⁹₀₁₂₃₄₅₆₇₈₉≤≥−≠′″ĳĲəƏſẞ\u202f\u2011")

# Keys that are not where a TypeMatrix 2030 has them.
MOVED_KEYS = {"BP_W", "KC_TAB", "THUMB_SHIFT"}

# Layers opened by the dual-role thumb keys.
LAYER_TAGS = {"THUMB_BACKSPACE": ("NAV", "NAV"), "THUMB_ENTER": ("NUMBERS", "CHIFFRES")}


# ----------------------------------------------------------------------------------------------
# Drawing a key
# ----------------------------------------------------------------------------------------------


def label_size(label):
    """Chooses the size of a label from its length."""
    lines = label.split("\n")
    longest = max(map(len, lines))
    if longest <= 2:
        return 60
    if longest <= 3 and len(lines) == 1:
        return 44
    if longest <= 6 and len(lines) == 1:
        return 36 if longest < 6 else 32
    if label.isupper() and len(lines) == 1:
        return 23
    return 28 if longest <= 7 else 25


def draw_label(x, y, label, color):
    """Writes the name of a key at its center."""
    return svg.centered_text(x, y, label, label_size(label), color)


def draw_symbol(x, y, symbol, size, language, *, color=INK, weight=600):
    """Writes a character or a dead key. Small signs are drawn bigger, to be readable."""
    if symbol.text in SPACE_NAMES:
        ink = PURPLE if symbol.text in NEEDS_UNICODE else color
        return svg.text(x, y - 8, SPACE_NAMES[symbol.text][LANGUAGES.index(language)], 19, ink, weight=600)

    is_dead = symbol.dead_key is not None
    ink = RED if is_dead else PURPLE if symbol.text in NEEDS_UNICODE else color
    dot = f'<circle cx="{x - 48:.0f}" cy="{y - size * 0.86 - 12:.0f}" r="8" fill="{RED}"/>' if is_dead else ""
    if symbol.dead_key in ("horn", "hook"):
        names = {"horn": ("horn", "cornu"), "hook": ("hook", "crochet")}
        return svg.text(x, y - 6, names[symbol.dead_key][LANGUAGES.index(language)], 21, RED, weight=600) + dot

    is_quote, is_accent = symbol.text in "„“”‘’′″‚", is_dead and symbol.text in "´`¨¸˚ˇ~^¯ˉ˘˛˙˝"
    if not is_quote and not is_accent:
        return svg.text(x, y, symbol.text, size, ink, weight=weight) + dot
    scale = 1.45 if is_quote else 1.9
    if symbol.text in "¸˛„‚":
        drop = -14
    elif symbol.text == "~":
        drop = size * scale * 0.30
    else:
        drop = size * scale * (0.42 if is_accent else 0.12)
    return svg.text(x, y + drop, symbol.text, size * scale, ink, weight=weight, font="DejaVu Serif") + dot


def draw_symbol_pair(x, y, lower, upper, language, *, color=INK):
    """Writes what a key gives, and above it, smaller, what it gives with Shift."""
    if lower and upper and lower.text.isalpha() and lower.text.upper() == upper.text and not lower.dead_key:
        return svg.text(x, y + 22, upper.text, 64, color, weight=600)
    drawing = ""
    if upper:
        drawing += draw_symbol(x, y - 12, upper, 42, language, color=SOFT_INK, weight=500)
    if lower:
        lift = 6 if lower.text == "_" else 0
        drawing += draw_symbol(x, y + 50 - lift, lower, 52, language, color=color)
    return drawing


def draw_layer_key(x, y, name, language):
    """Writes the name of a dual-role thumb key, and the layer it opens."""
    label, tag = label_of(name, language), LAYER_TAGS[name][LANGUAGES.index(language)]
    top = y + (38 if "\n" in label else 26)
    pill = svg.rectangle(x - 52, top, 104, 34, radius=17, fill=BLUE)
    size = 26 if len(tag) < 4 else 18
    return draw_label(x, y - 22, label, FUNCTION.ink) + pill + svg.text(x, top + 25, tag, size, "#fff", weight=700)


# ----------------------------------------------------------------------------------------------
# What each kind of map shows on a key: functions that return (style, drawing)
# ----------------------------------------------------------------------------------------------


def base_map(layout, layer, language):
    """Returns the function that draws the keys of a base layer."""

    def draw_key(name, x, y):
        symbols = firmware_layout(layout).get(keycode_of(name)) if keycode_of(name) else None
        if name in LAYER_TAGS:
            return FUNCTION, draw_layer_key(x, y, name, language)
        if name == "KC_SPC":
            space = draw_symbol(x, y - 54, symbols[SHIFTED], 42, language, color=SOFT_INK)
            return CHARACTER, draw_label(x, y - 20, label_of(name, language), INK) + space
        is_moved = layer == "BEPO" and name in MOVED_KEYS
        if symbols:
            style = ACTIVE if is_moved else CHARACTER
            return style, draw_symbol_pair(x, y, symbols[PLAIN], symbols[SHIFTED], language, color=style.ink)
        style = ACTIVE if is_moved else FUNCTION
        return style, draw_label(x, y, label_of(name, language), style.ink)

    return draw_key


def level_map(layout, lower_level, upper_level, held_key, held_label, language):
    """Returns the function that draws the keys while AltGr is held, or after ★."""

    def draw_key(name, x, y):
        if name == held_key:
            return HELD, draw_label(x, y, held_label, HELD.ink)
        symbols = firmware_layout(layout).get(keycode_of(name)) if keycode_of(name) else None
        if not symbols:
            return UNUSED, draw_label(x, y, label_of(name, language), UNUSED.ink)
        lower, upper = symbols[lower_level], symbols[upper_level]
        if not lower and not upper:
            return UNUSED, ""
        return CHARACTER, draw_symbol_pair(x, y, lower, upper, language)

    return draw_key


def layer_map(layer, held, language):
    """Returns the function that draws a layer above the base ones. `held` is {base key: label}."""
    base_names = iter(layers()["BEPO"])

    def draw_key(name, x, y):
        base_name = next(base_names)
        if base_name in held:
            return HELD, draw_label(x, y, held[base_name], HELD.ink)
        if name == DISABLED:
            return UNUSED, ""
        if name != TRANSPARENT:
            return ACTIVE, draw_label(x, y, label_of(name, language), ACTIVE.ink)
        base_symbols = firmware_layout(BEPO).get(keycode_of(base_name)) if keycode_of(base_name) else None
        label = label_of(base_name, language) or base_symbols[PLAIN].text
        return UNUSED, draw_label(x, y, label, UNUSED.ink)

    return draw_key


# ----------------------------------------------------------------------------------------------
# Whole maps
# ----------------------------------------------------------------------------------------------

LEGENDS = {
    "dead": (RED, "dot", ("dead key: accent first, then the letter", "touche morte (accent, puis lettre)")),
    "layer": (BLUE, "square", ("hold: opens the layer", "maintenue : ouvre la couche")),
    "moved": (ACTIVE.fill, "square", ("moved, compared with the TypeMatrix", "déplacée par rapport au TypeMatrix")),
    "held": (BLUE, "square", ("key to hold", "touche à maintenir")),
    "first": (BLUE, "square", ("key to tap first", "touche à taper avant")),
    "active": (ACTIVE.fill, "square", ("active key", "touche active")),
    "unicode": (PURPLE, "dot", ("real sign: needs Unicode input", "vrai signe : saisie Unicode")),
    "unused": (UNUSED.fill, "square", ("gray: unchanged, or empty", "grisée : inchangée, ou vide")),
}


def draw_legend(entries, language):
    """Explains the colors, at the bottom of the image."""
    x, drawing = MARGIN, ""
    for color, shape, texts in (LEGENDS[entry] for entry in entries):
        content = texts[LANGUAGES.index(language)]
        if shape == "dot":
            drawing += f'<circle cx="{x + 14}" cy="{HEIGHT - 62}" r="13" fill="{color}"/>'
        else:
            drawing += svg.rectangle(x, HEIGHT - 78, 32, 32, radius=7, fill=color, stroke="#8d98a8", stroke_width=2)
        drawing += svg.text(x + 44, HEIGHT - 51, content, 30, FUNCTION.ink, anchor="start")
        x += 104 + len(content) * 16
    return drawing


def draw_map(title, subtitle, legend, layer, draw_key, language):
    """Draws a whole keyboard. `draw_key` returns the style and the drawing of a key."""
    drawing = svg.text(MARGIN, 85, title, 58, INK, weight=700, anchor="start")
    drawing += svg.text(MARGIN, 142, subtitle, 34, SOFT_INK, weight=400, anchor="start")
    for rank, (key, name) in enumerate(zip(physical_keys(), layers()[layer], strict=True)):
        x = MARGIN + (key.x - (0 if key.is_left else GAP_REMOVED)) * UNIT
        y, height = KEYS_TOP + key.y * UNIT, key.height * UNIT
        style, content = draw_key(name, x + UNIT / 2, y + height / 2)
        radius = UNIT / 2 - 8 if rank in ENCODERS else 18
        frame = {"radius": radius, "fill": style.fill, "stroke": style.border, "stroke_width": 3}
        drawing += svg.rectangle(x + 6, y + 6, UNIT - 12, height - 12, **frame) + content
    return svg.render(svg.document(WIDTH, HEIGHT, "#f8f9fb", drawing + draw_legend(legend, language)))


def maps(language):
    """Lists every map as {file name: arguments of draw_map}."""

    def say(english, french):
        return french if language == "fr" else english

    level_subtitle = say("Bottom: AltGr. Top: AltGr + Shift.", "En bas : AltGr. En haut : AltGr + Maj.")
    settings = say("Settings", "Réglages")
    held_layers = {
        "navigation": {"THUMB_BACKSPACE": "NAV"},
        "numbers": {"THUMB_ENTER": say("NUMBERS", "CHIFFRES")},
        "settings": {"THUMB_BACKSPACE": "NAV", "KC_RALT": f"{settings}\n(AltGr)"},
    }
    return {
        "bepo": (
            "Bépo",
            say(
                "Bottom: key alone. Top: with Shift. Thumb Shift: tapped or held. Ctrl tapped alone: Escape.",
                "En bas : touche seule. En haut : avec Maj. Maj du pouce : tapée ou maintenue. Ctrl tapée : Échap.",
            ),
            ["dead", "layer", "moved"],
            "BEPO",
            base_map(BEPO, "BEPO", language),
        ),
        "bepo-altgr": (
            say("Bépo with AltGr", "Bépo avec AltGr"),
            level_subtitle + say(" Departures from standard bépo: %, ≠ and µ.", " Écarts avec le bépo : %, ≠ et µ."),
            ["held", "dead", "unicode", "unused"],
            "BEPO",
            level_map(BEPO, ALTGR, ALTGR_SHIFTED, "KC_RALT", "AltGr", language),
        ),
        "ergol": (
            "Ergo-L",
            say(
                "Bottom: key alone. Top: with Shift. ★ opens the accents: tap it, then the letter.",
                "En bas : touche seule. En haut : avec Maj. ★ ouvre les accents : la taper, puis la lettre.",
            ),
            ["dead", "layer"],
            "ERGOL",
            base_map(ERGOL, "ERGOL", language),
        ),
        "ergol-star": (
            say("Ergo-L after ★", "Ergo-L après ★"),
            say(
                "Tap ★, let go, then tap the key. Top: the same with Shift. ★ twice: diaeresis.",
                "Taper ★, relâcher, puis la touche. En haut : la même avec Maj. ★ deux fois : tréma.",
            ),
            ["first", "dead", "unicode", "unused"],
            "ERGOL",
            level_map(ERGOL, STAR, STAR_SHIFTED, "KC_O", "★", language),
        ),
        "ergol-altgr": (
            say("Ergo-L with AltGr: symbols", "Ergo-L avec AltGr : les symboles"),
            level_subtitle,
            ["held", "dead", "unicode", "unused"],
            "ERGOL",
            level_map(ERGOL, ALTGR, ALTGR_SHIFTED, "KC_RALT", "AltGr", language),
        ),
        "navigation": (
            "Navigation",
            say(
                "Hold Backspace (left thumb). The left hand has Win, Alt, Ctrl and Shift under the fingers.",
                "Maintenir Retour arrière (pouce gauche). La main gauche a Win, Alt, Ctrl et Maj sous les doigts.",
            ),
            ["held", "active", "unused"],
            "NAVIGATION",
            layer_map("NAVIGATION", held_layers["navigation"], language),
        ),
        "numbers": (
            say("Numbers", "Chiffres"),
            say(
                "Hold Enter (right thumb): number pad on the left, ′ ″ ° ‰ on the right.",
                "Maintenir Entrée (pouce droit) : pavé numérique à gauche, ′ ″ ° ‰ à droite.",
            ),
            ["held", "active", "unused"],
            "NUMBERS",
            layer_map("NUMBERS", held_layers["numbers"], language),
        ),
        "settings": (
            settings,
            say(
                "Hold Backspace, then AltGr. This is where you tell the system and the layout of the computer.",
                "Maintenir Retour arrière, puis AltGr. On choisit ici le système et la disposition du PC.",
            ),
            ["held", "active", "unused"],
            "SETTINGS",
            layer_map("SETTINGS", held_layers["settings"], language),
        ),
    }


def main():
    """Draws every map in every language."""
    for language in LANGUAGES:
        folder = IMAGES / language
        folder.mkdir(parents=True, exist_ok=True)
        for name, arguments in maps(language).items():
            draw_map(*arguments, language).save(folder / f"{name}.png", optimize=True)
            print(folder / f"{name}.png")


if __name__ == "__main__":
    main()
