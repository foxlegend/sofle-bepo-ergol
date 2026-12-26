# Bépo and Ergo-L on the Aurora Sofle v2

[Français](README.md) | **English**

A QMK firmware that types **bépo** or **Ergo-L**, two French ergonomic layouts, on a computer
set to **US International** or French **AZERTY**. The keyboard does the translation: nothing
to install on the computer, and one gesture switches layouts.

![The keyboard and its screens while typing](docs/images/8-demo-animee.gif)

## Target hardware

| | |
|---|---|
| Keyboard | **splitkb.com Aurora Sofle v2** (rev1), QMK target `splitkb/aurora/sofle_v2/rev1` |
| Microcontroller | **splitkb.com Liatris**, based on the **RP2040**, one per half |
| Lighting | per-key RGB and underglow |
| Screens | two 128 × 32 pixel OLEDs |
| Encoders | one per half |

The provided `.uf2` file only fits this hardware. For another controller, rebuild it (see
below).

## Features

- **Every character** of bépo and Ergo-L, including accents and dead keys.
- **Three computer settings**: US International, AZERTY, or native bépo.
- **Thumb-driven layers**: navigation, number pad, symbols, settings.
- **Lights that help**: each layer has its colour, and the keys in use light up.
- **Animated screens**: aurora, Japanese garden, fireflies, Milky Way, plus a cheat sheet that
  appears when you hesitate.

| Bépo | Ergo-L |
|---|---|
| ![Bépo](docs/images/1-bepo.png) | ![Ergo-L](docs/images/11-ergol.png) |

## Project status

The firmware compiles, and its engine is tested in simulation: a virtual computer reads back
its keystrokes in all three settings. **It has not been tried on a real keyboard yet.** Keep
your current firmware at hand before flashing.

## Install

1. In **Releases**, on the right of this page, download the `.uf2` file. GitHub builds it on
   every change (**Actions** tab).
2. Unplug USB, then the cable between the two halves. Never the other way round.
3. Plug one half in over USB and double-tap reset. An `RPI-RP2` drive appears: copy the file
   onto it.
4. Do the same with the other half, using the same file.
5. Unplug everything, connect the two halves, then plug USB back in.
6. In Windows, choose "United States-International" or "French (Legacy, AZERTY)", then set the
   keyboard to match: hold Backspace, then AltGr, and tap the bépo B key (US) or É key (AZERTY).

To switch layouts: hold Backspace, then AltGr, and tap the 2nd key of the top row (bépo) or the
3rd (Ergo-L).

The [full guide](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo/LISEZMOI.md) (in French) covers
every key, the colours, the screens, Unicode input and the settings.

## Layers

| Layer | How | Picture |
|---|---|---|
| Navigation | hold Backspace | [view](docs/images/3-navigation.png) |
| Numbers | hold Enter | [view](docs/images/5-chiffres.png) |
| Symbols | hold AltGr | [bépo](docs/images/2-bepo-altgr.png), [Ergo-L](docs/images/13-ergol-altgr.png) |
| Ergo-L accents | tap ★ | [view](docs/images/12-ergol-accents.png) |
| Settings | hold Backspace, then AltGr | [view](docs/images/4-reglages.png) |

## Learning

These are in French.

- **Practice page**: [`docs/index.html`](docs/index.html). Lessons for bépo, Ergo-L and the
  layers, three games with sound, and a measured comparison of the two layouts. Download it
  together with `docs/jeux.js` and open it in a browser, or put it online: Settings, Pages,
  `main` branch, `/docs` folder.
- **Printable cheat sheets**, double-sided A4: [bépo](docs/aide-memoire-bepo.pdf) and
  [Ergo-L](docs/aide-memoire-ergol.pdf).

## Build it yourself

    qmk config user.overlay_dir="$(pwd)"
    qmk compile -kb splitkb/aurora/sofle_v2/rev1 -km bepo

For another controller, change `CONVERT_TO` in the keymap's `rules.mk`. The tests are described
in [`outils/`](outils/LISEZMOI.md) (in French).

## License

[GPL-2.0-or-later](LICENSE): a free, open source license, the same as QMK's. You may use, modify
and redistribute this project, provided you keep the same license and make the source available.
Borrowed parts and thanks: [CREDITS.md](CREDITS.md) (in French).
