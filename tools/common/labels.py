# SPDX-License-Identifier: GPL-2.0-or-later
"""What to write on the keys of the images, in English and in French."""

import re

LANGUAGES = ("en", "fr")

# {name in keymap.c: (English, French)}. "\n" separates two lines.
_LABELS = {
    "CTRL_ESCAPE": ("Ctrl\nEscape", "Ctrl\nÉchap"),
    "THUMB_SHIFT": ("Shift", "Maj"),
    "THUMB_BACKSPACE": ("Back-\nspace", "Retour\narrière"),
    "THUMB_ENTER": ("Enter", "Entrée"),
    "KC_ESC": ("Escape", "Échap"),
    "KC_TAB": ("Tab", "Tab"),
    "KC_LSFT": ("Shift", "Maj"),
    "KC_LGUI": ("Win", "Win"),
    "KC_LALT": ("Alt", "Alt"),
    "KC_LCTL": ("Ctrl", "Ctrl"),
    "KC_RCTL": ("Ctrl", "Ctrl"),
    "KC_RALT": ("AltGr", "AltGr"),
    "KC_SPC": ("Space", "Espace"),
    "KC_ENT": ("Enter", "Entrée"),
    "KC_BSPC": ("Back-\nspace", "Retour\narrière"),
    "ERASE_WORD": ("Erase\nword ←", "Effacer\nmot ←"),
    "KC_DEL": ("Delete", "Suppr"),
    "KC_INS": ("Insert", "Inser"),
    "KC_CAPS": ("Caps\nLock", "Verr.\nmaj."),
    "SCREENSHOT": ("Print\nScreen", "Impr.\nécran"),
    "KC_APP": ("Menu", "Menu"),
    "KC_UP": ("↑", "↑"),
    "KC_DOWN": ("↓", "↓"),
    "KC_LEFT": ("←", "←"),
    "KC_RGHT": ("→", "→"),
    "KC_PGUP": ("Page ↑", "Page ↑"),
    "KC_PGDN": ("Page ↓", "Page ↓"),
    "LINE_START": ("Home", "Début"),
    "LINE_END": ("End", "Fin"),
    "WORD_LEFT": ("Word\n←", "Mot\n←"),
    "WORD_RIGHT": ("Word\n→", "Mot\n→"),
    "UNDO": ("Undo", "Annuler"),
    "CUT": ("Cut", "Couper"),
    "COPY": ("Copy", "Copier"),
    "PASTE": ("Paste", "Coller"),
    "FIX_EURO": ("€", "€"),
    "FIX_E_CIRCUMFLEX": ("ê", "ê"),
    "FIX_PER_MILLE": ("‰", "‰"),
    "FIX_PRIME": ("′", "′"),
    "FIX_DOUBLE_PRIME": ("″", "″"),
    "FIX_DEGREE": ("°", "°"),
    "MO(LAYER_SETTINGS)": ("Settings", "Réglages"),
    "QK_BOOT": ("Flash\nmode", "Mode\nflash"),
    "SET_LAYOUT_BEPO": ("Type in\nbépo", "Taper en\nbépo"),
    "SET_LAYOUT_ERGOL": ("Type in\nErgo-L", "Taper en\nErgo-L"),
    "SET_SYSTEM_WINDOWS": ("Windows", "Windows"),
    "SET_SYSTEM_LINUX": ("Linux", "Linux"),
    "SET_SYSTEM_MACOS": ("Mac", "Mac"),
    "SET_HOST_US": ("PC in\nUS", "PC en\nUS"),
    "SET_HOST_FR": ("PC in\nAZERTY", "PC en\nAZERTY"),
    "SET_HOST_BEPO": ("PC in\nbépo", "PC en\nbépo"),
    "SET_HOST_ERGOL": ("PC in\nErgo-L", "PC en\nErgo-L"),
    "SET_UNICODE": ("Unicode\ninput", "Saisie\nUnicode"),
    "SET_HELP_COLORS": ("Help\ncolors", "Couleurs\naide"),
    "SET_PINNED_SHEET": ("Pinned\nsheet", "Écran\nfixe"),
    "SET_SCENE": ("Next\nscene", "Décor\nsuivant"),
    "KC_VOLD": ("Vol −", "Vol −"),
    "KC_VOLU": ("Vol +", "Vol +"),
    "KC_MUTE": ("Mute", "Muet"),
    "KC_MPRV": ("Prev.\ntrack", "Piste\npréc."),
    "KC_MPLY": ("Play\npause", "Lecture\npause"),
    "KC_MNXT": ("Next\ntrack", "Piste\nsuiv."),
    "RM_TOGG": ("RGB\non/off", "RGB\non/off"),
    "RM_NEXT": ("Next\neffect", "Effet\nsuivant"),
    "RM_HUEU": ("Hue\n+", "Teinte\n+"),
    "RM_HUED": ("Hue\n−", "Teinte\n−"),
    "RM_SATU": ("Satur.\n+", "Satur.\n+"),
    "RM_SATD": ("Satur.\n−", "Satur.\n−"),
    "RM_VALU": ("Bright.\n+", "Lumin.\n+"),
    "RM_VALD": ("Bright.\n−", "Lumin.\n−"),
}

# Characters that would be invisible.
SPACE_NAMES = {
    "\u00a0": ("no-break", "insécable"),
    "\u202f": ("thin space", "esp. fine"),
    "\u2011": ("nb hyphen", "tiret inséc."),
}


def label_of(name, language):
    """Returns the label of a keycode of keymap.c, or None for a key that types a character."""
    column = LANGUAGES.index(language)
    if name in _LABELS:
        return _LABELS[name][column]
    if match := re.fullmatch(r"FIXED\('(.)'\)", name):
        return match[1]
    if match := re.fullmatch(r"KC_(F\d+)", name):
        return match[1]
    return None
