# SPDX-License-Identifier: GPL-2.0-or-later
"""Where things are in this repository."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

KEYMAP = ROOT / "keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol"
IMAGES = ROOT / "docs/images"
SIMULATORS = ROOT / "tests/build"  # filled by tests/build.sh

SOURCES = ROOT / ".sources"  # filled by tools/fetch_sources.sh
QMK = SOURCES / "qmk_firmware"
ERGOL = SOURCES / "ergol"
KALAMINE = SOURCES / "kalamine"
CLDR_MAC_LAYOUTS = SOURCES / "cldr/keyboards/osx"

# Reference data installed with X.Org.
XKB_FRENCH = Path("/usr/share/X11/xkb/symbols/fr")
X11_COMPOSE = Path("/usr/share/X11/locale/en_US.UTF-8/Compose")
X11_KEYSYMS = Path("/usr/include/X11/keysymdef.h")
