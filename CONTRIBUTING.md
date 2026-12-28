# Working on this project

## Map of the repository

| Folder | Content |
|---|---|
| `keyboards/.../bepo_ergol/` | the firmware, see below |
| `docs/` | the web site, as served by GitHub Pages: no build step |
| `docs/fonts/` | the fonts of the site, as published by Red Hat |
| `docs/images/`, `docs/print/` | generated images and printable sheets, one folder per language |
| `tests/` | tests of the firmware (`test_*.py`) and of the site (`site/`) |
| `tests/simulator/` | programs that run the real firmware on a PC |
| `tools/` | generators and the comparison of the two layouts |

Everything is in English, except `README.fr.md` and the French texts of the site
(`docs/js/locales/fr.js`) and of the images (`tools/common/labels.py`, `tools/sheet_texts.py`).

**About names**: `bepo` and `ergol` only appear in what belongs to that layout alone. What serves both has a
neutral name: `translator.c`, `layouts.c`, `cheat_sheet.c`.

## The firmware

A key press goes through these modules, from top to bottom:

| Module | Role |
|---|---|
| `keymap.c` | what sits on each key, and the hooks QMK calls |
| `translator.c` | turns key presses into characters: levels, accents, shortcuts |
| `thumb_shift.c`, `thumb_altgr.c`, `custom_keycodes.c` | the tapped Shift and AltGr, and our own keycodes |
| `layouts.c`, `dead_keys.c` | the characters of bépo and Ergo-L, and what accents give |
| `typing_method.c`, `replacements.c` | chooses how to produce a character on the computer |
| `character_sender.c` | presses the keys that produce it |
| `host_layouts.c` | the layouts of the computer, for each system |
| `host_locks.c` | Caps Lock and Num Lock of the computer |
| `editing_keys.c` | the shortcuts that a Mac does its own way |
| `auto_repeat.c` | repeats what the computer can't repeat |
| `setting_keys.c`, `user_settings.c` | the Settings layer, and the saved choices |

The lights and screens only look at a snapshot of the keyboard, shared by both halves:

| Module | Role |
|---|---|
| `status_sync.c` | keeps `keyboard_status_t` the same on both halves |
| `key_views.c`, `legends.c` | what each key does now: its role and its sign |
| `lights.c`, `layout_wave.c` | colors, and the animation of a change of layout |
| `screen.c` | puts the picture together: scene, cheat sheet, banner, status line |
| `cheat_sheet.c`, `layout_banner.c`, `scenes/` | the parts of the picture |
| `canvas.c`, `font.c`, `pixel_math.c` | drawing tools |

The type `character_t` is the common language of all these modules: a Unicode character, or a dead key.

## Tests

Linux, with gcc, Python 3.12, PyYAML, Pillow, `rsvg-convert`, Node 22, and the X.Org data used as a reference.
On Ubuntu or Debian:

    sudo apt install gcc libx11-data x11proto-dev xkb-data libxkbcommon0 librsvg2-bin fonts-inter python3-yaml python3-click python3-pil
    tools/fetch_sources.sh   # QMK, Ergo-L, kalamine and the layouts of macOS, at the versions that were checked
    tests/run.sh             # builds the simulators, and runs the tests

The real firmware is compiled for the PC with the real sources of QMK. A simulated computer reads its USB
reports and writes the text. Linux is simulated with `libxkbcommon`, the library that real desktops use; Windows and
macOS from published lists of their characters, among them the files of Windows 11 (`tests/support/windows_11_*.txt`)
and the driver that the authors of Ergo-L generate. The expected characters come from X.Org's own description of bépo and Ergo-L, not
from our tables. The simulators are built with sanitizers: any illegal memory access fails the tests.

The site, in Google Chrome:

    npm install --no-save playwright-core
    node --test tests/site/browser.test.mjs

## Generated files

    tools/generate_all.sh

| Tool | Output |
|---|---|
| `generate_dead_key_tables.py`, `generate_font.py` | `dead_key_tables.h`, `font_glyphs.h` |
| `generate_site_data.py` | `docs/js/data/keyboard.js`, from the real keymap |
| `analyze_layouts.py` | `docs/js/data/analysis.js` |
| `draw_layers.py`, `draw_lights.py` | `docs/images/` |
| `draw_sheets.py` | `docs/print/` |

## Known gaps

`KNOWN_GAPS.md` lists what is missing. Its table of signs is measured: `python3 -m tests.test_known_gaps` writes it again,
and the tests fail when it is out of date.

## Style

- Every function and data structure says what it does and what it is for. `tests/test_documentation.py` and
  Ruff check it.
- Short functions, one job each. Names in full: a comment never has to translate a name.
- `clang-format`, `ruff check` and `ruff format` must be silent.
- Comments explain why. What the code does should be readable from the code.
