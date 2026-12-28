# SPDX-License-Identifier: GPL-2.0-or-later
"""The words of the printable cheat sheets, in English and in French.

In the notes, *stars* put a part in bold. Each string is one line: they must fit their column.
"""

TITLES = {
    "en": {
        "keys": "Aurora Sofle, letters and signs",
        "layers": "layers",
        "fingers": ["Little", "Ring", "Middle", "Index"],
        "tap_escape": "or Escape",
        "hold": "HOLD",
        "hold_navigation": "hold: NAV",
        "hold_numbers": "hold: 123",
        "top_left": "Top left: with Shift",
        "bottom_right": "Bottom right: with AltGr (above: AltGr + Shift)",
        "dead_key": "Orange and dot: dead key, then the letter",
        "after_star": "Bottom left: after ★",
        "navigation": (
            "Navigation",
            "hold Backspace (left thumb). Arrows on the right; Shift and Ctrl on the left, to select.",
        ),
        "numbers": ("Numbers", "hold Enter (right thumb). Number pad under the left hand."),
        "settings": ("Settings", "hold Backspace, then AltGr"),
        "settings_right": "Right hand: sound and music",
    },
    "fr": {
        "keys": "Aurora Sofle, les lettres et les signes",
        "layers": "les couches",
        "fingers": ["Auriculaire", "Annulaire", "Majeur", "Index"],
        "tap_escape": "ou Échap",
        "hold": "TENIR",
        "hold_navigation": "tenir : NAV",
        "hold_numbers": "tenir : 123",
        "top_left": "En haut à gauche : avec Maj",
        "bottom_right": "En bas à droite : avec AltGr (au-dessus : AltGr + Maj)",
        "dead_key": "Orange et point : touche morte, puis la lettre",
        "after_star": "En bas à gauche : après ★",
        "navigation": (
            "Navigation",
            "tenir Retour arrière (pouce gauche). Flèches à droite ; Maj et Ctrl à gauche, pour sélectionner.",
        ),
        "numbers": ("Chiffres", "tenir Entrée (pouce droit). Pavé numérique sous la main gauche."),
        "settings": ("Réglages", "tenir Retour arrière, puis AltGr"),
        "settings_right": "Main droite : son et musique",
    },
}

# Three columns under the keyboard: (title, lines).
KEY_NOTES = {
    "en": {
        "bepo": [
            (
                "Accents",
                [
                    "É, È, À and Ç have keys of their own.",
                    "*^ then E* ê, and likewise â, î, ô, û. *AltGr U* ù",
                    "*AltGr I, then E* ë, and likewise ï, ü. *AltGr O* œ",
                    "A *dead key* (orange, dot) waits for a letter.",
                    "Twice the same, or then Space: the sign alone.",
                ],
            ),
            (
                "For code, hold or tap AltGr",
                [
                    "*{ }* on Y and X, *[ ]* on ( and )",
                    "*< >* on « and », *|* on B, *&* on P",
                    "*\\* on À, *~* on K, *_* on Space",
                    "*%* on =, right before its TypeMatrix place",
                    "*`* is AltGr + Shift + È",
                ],
            ),
        ],
        "ergol": [
            (
                "Accents: ★, then the key",
                [
                    "*★ S* é   *★ E* è   *★ N* ê   *★ A* à   *★ C* ç",
                    "*★ O* œ   *★ P* ô   *★ T* î   *★ I* ï   *★ U* ù   *★ Y* û",
                    "*★ ★ then E* ë, and likewise ü, ä, ö. *★ Space* ’",
                    "Tap ★, let go, then tap the key.",
                    "With Shift on the second key: É, Ê, Ç...",
                ],
            ),
            (
                "For code, hold or tap AltGr",
                [
                    "*( )* on S E, under the fingers",
                    "*{ }* on A N, on both sides",
                    "*[ ]* below, *< >* above, *=* beside, on F",
                    'Right hand: *+ - / "* under the fingers,',
                    "*@ & * '* above, *| ! ; : ?* below",
                ],
            ),
        ],
        "both": (
            "Landmarks for blank keycaps",
            [
                "Thick border: the eight resting keys.",
                "The bar marks both indexes: a raised sticker",
                "there lets the fingers find their place.",
                "*Thumb Shift* tapped: next letter only.",
                "A second tap cancels it.",
            ],
        ),
        "footer": "Dotted underline: rare sign, for Unicode input (Settings). Without it, ≤ gives <=, ₂ gives 2. "
        "Color of the keys: the finger that presses them.",
    },
    "fr": {
        "bepo": [
            (
                "Les accents",
                [
                    "É, È, À et Ç ont leur touche.",
                    "*^ puis E* ê, comme â, î, ô, û. *AltGr U* ù",
                    "*AltGr I, puis E* ë, comme ï, ü. *AltGr O* œ",
                    "Une *touche morte* (orange, point) attend une lettre.",
                    "Deux fois la même, ou Espace : le signe seul.",
                ],
            ),
            (
                "Pour le code, tenir ou taper AltGr",
                [
                    "*{ }* sur Y et X, *[ ]* sur ( et )",
                    "*< >* sur « et », *|* sur B, *&* sur P",
                    "*\\* sur À, *~* sur K, *_* sur Espace",
                    "*%* sur =, juste avant sa place du TypeMatrix",
                    "*`* : AltGr + Maj + È",
                ],
            ),
        ],
        "ergol": [
            (
                "Les accents : ★, puis la touche",
                [
                    "*★ S* é   *★ E* è   *★ N* ê   *★ A* à   *★ C* ç",
                    "*★ O* œ   *★ P* ô   *★ T* î   *★ I* ï   *★ U* ù   *★ Y* û",
                    "*★ ★ puis E* ë, comme ü, ä, ö. *★ Espace* ’",
                    "Tapez ★, relâchez, puis la touche.",
                    "Avec Maj sur la seconde touche : É, Ê, Ç...",
                ],
            ),
            (
                "Pour le code, tenir ou taper AltGr",
                [
                    "*( )* sur S E, au repos",
                    "*{ }* sur A N, de part et d’autre",
                    "*[ ]* en dessous, *< >* au-dessus, *=* à côté, sur F",
                    'Main droite : *+ - / "* au repos,',
                    "*@ & * '* au-dessus, *| ! ; : ?* en dessous",
                ],
            ),
        ],
        "both": (
            "Repères pour touches vierges",
            [
                "Bordure épaisse : les huit touches de repos.",
                "Le trait marque les index : une pastille en relief",
                "à cet endroit aide à se replacer sans regarder.",
                "*Maj* du pouce, tapée : la lettre suivante.",
                "Un second appui l’annule.",
            ],
        ),
        "footer": "Souligné de points : signe rare, pour la saisie Unicode (Réglages). "
        "Sans elle, ≤ donne <=, ₂ donne 2. Couleur des touches : le doigt qui frappe.",
    },
}

LIGHT_NOTES = {
    "en": (
        "The light underneath",
        [
            "*Yellow*: Shift is on",
            "*Orange*: AltGr, or an accent waits",
            "*Cyan*: Navigation layer",
            "*Green*: Numbers layer",
            "*Red*: Caps Lock",
            "*Blue, white, purple, pink*: PC in",
            "US, AZERTY, bépo, Ergo-L",
        ],
    ),
    "fr": (
        "La lumière du dessous",
        [
            "*Jaune* : Maj active",
            "*Orange* : AltGr, ou accent en attente",
            "*Cyan* : couche Navigation",
            "*Vert* : couche Chiffres",
            "*Rouge* : majuscules verrouillées",
            "*Bleu, blanc, violet, rose* : PC en",
            "US, AZERTY, bépo, Ergo-L",
        ],
    ),
}

LAYER_FOOTERS = {
    "en": [
        "*Select a word*: hold Backspace, then Shift + word →.   *Switch windows*: Alt (right thumb) + Tab ({tab}).",
        "*Flash* stops the keyboard until it gets a firmware. Pressed by mistake: unplug it, plug it back in.   "
        "*On a Mac*, Ctrl gives Command, and Win gives Ctrl.",
    ],
    "fr": [
        "*Sélectionner un mot* : tenir Retour arrière, puis Maj + mot →.   "
        "*Changer de fenêtre* : Alt (pouce droit) + Tab ({tab}).",
        "*Flash* arrête le clavier en attendant un firmware. Touché par erreur : débranchez, rebranchez.   "
        "*Sur Mac*, Ctrl fait Cmd, et Win fait Ctrl.",
    ],
}

TAB_PLACES = {
    "en": {"bepo": "left thumb", "ergol": "left of Q"},
    "fr": {"bepo": "pouce gauche", "ergol": "à gauche de Q"},
}
