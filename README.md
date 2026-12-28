# Bépo and Ergo-L on the Aurora Sofle v2

**English** | [Français](README.fr.md)

A QMK firmware that types in **bépo** or in **Ergo-L** on **computers where you can't install
those layouts**: a locked work PC, a shared machine, a school computer. On **Windows, macOS or Linux**,
the computer stays in a **US** layout or in **AZERTY**, and the keyboard does the translation.

**[Learn it on the web site](https://foxlegend.github.io/sofle-bepo-ergol/)**: lessons, games and
printable sheets, in English and in French.

![The keyboard, its lights and its screens while typing](docs/images/en/demo.gif)

It was created for someone who typed bépo on a **TypeMatrix 2030**: letters stay where those
fingers expect them, and [the guide](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol/README.md#coming-from-a-typematrix-2030)
lists the few keys that moved.

## Hardware

| | |
|---|---|
| Keyboard | **splitkb.com Aurora Sofle v2** (rev1), QMK target `splitkb/aurora/sofle_v2/rev1` |
| Microcontroller | **splitkb.com Liatris**, based on the **RP2040**, one per half |
| Lights | per-key RGB and underglow |
| Screens | two 128 × 32 OLED |
| Encoders | one per half: volume on the left, page up and down on the right |

The `.uf2` file only suits this hardware. Any other controller needs a new build, see below.

## What it does

- **Every key** of bépo and Ergo-L, accents and dead keys included. A few rare signs depend on the computer: see
  [what does not come out](KNOWN_GAPS.md#signs-that-do-not-come-out).
- **Three systems**: Windows, macOS and Linux, each in a US layout, in AZERTY, or in bépo or Ergo-L where they are installed.
- **Layers under the thumbs**: navigation, number pad, symbols, settings.
- **Lights that help**: each layer has its color, and the useful keys light up.
- **Animated screens**: aurora, Japanese garden, fireflies, Milky Way, and a cheat sheet as soon as
  you hesitate. Lights and screens go off after five minutes without a key.

| Bépo | Ergo-L |
|---|---|
| ![Bépo](docs/images/en/bepo.png) | ![Ergo-L](docs/images/en/ergol.png) |

## Status

The firmware compiles, and automatic tests read what it types on simulated Windows, Mac and Linux
computers. **It has not been tried on a real keyboard yet.** Keep your current firmware at hand.

## Install

1. Download the `.uf2` file from **Releases**, on the right of this page.
2. Unplug USB, then the cable between the halves. Never the other way round.
3. Plug one half into USB and press reset twice, quickly. A drive named `RPI-RP2` appears: copy the
   file to it.
4. Do the same with the other half and the same file.
5. Unplug USB, connect the halves, then plug USB back in.
6. On the computer, choose one of these layouts:

   | | US | AZERTY |
   |---|---|---|
   | Windows | United States-International | French (Legacy, AZERTY) |
   | macOS | ABC, or U.S. | French |
   | Linux | English (US, intl., with dead keys) | French (alt.) |

7. Tell the keyboard. Hold Backspace, then AltGr, and tap:
   - the fourth key of the top row for Windows, the fifth for Linux, the sixth for a Mac;
   - then B for US, or É for AZERTY. Tap É again for the other AZERTYs, such as the new one of Windows 11 (the
     screen shows `FN`). If the computer has bépo or Ergo-L, tap P or W instead.

To change what you type: hold Backspace, then AltGr, and tap the second key of the top row (bépo) or
the third one (Ergo-L).

On a Mac, [Ctrl and Command trade places](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol/README.md#windows-macos-linux),
so that the same fingers copy and paste everywhere.

Nothing else is needed for French, English and code. A few rare signs are written with plain ones, `<=` for ≤, unless
you turn on [Unicode input](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol/README.md#with-unicode-input).

## Layers

| Layer | How | Map |
|---|---|---|
| Navigation | hold Backspace | [see](docs/images/en/navigation.png) |
| Numbers | hold Enter | [see](docs/images/en/numbers.png) |
| Symbols | hold AltGr, or tap it for one sign | [bépo](docs/images/en/bepo-altgr.png), [Ergo-L](docs/images/en/ergol-altgr.png) |
| Accents of Ergo-L | tap ★ | [see](docs/images/en/ergol-star.png) |
| Settings | hold Backspace, then AltGr | [see](docs/images/en/settings.png) |

To print, two A4 pages each: [bépo](docs/print/en/bepo.pdf), [Ergo-L](docs/print/en/ergol.pdf).

## Build it yourself

    qmk config user.overlay_dir="$(pwd)"
    qmk compile -kb splitkb/aurora/sofle_v2/rev1 -km bepo_ergol

For another controller, change `CONVERT_TO` in the `rules.mk` of the keymap.

## Documentation

- [Guide of the keymap](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol/README.md): every key,
  colors, screens, Unicode input, options.
- [CONTRIBUTING.md](CONTRIBUTING.md): how the code is organized, tests and generators.
- [KNOWN_GAPS.md](KNOWN_GAPS.md): what does not work, or was never tried for real.
- [CODE_REVIEW.md](CODE_REVIEW.md): what a review found, and what was changed.

## Made with an AI

Claude, Anthropic's AI, wrote this project: firmware, tests, images, web site and documentation. The
person who types on the keyboard asked for it, chose and corrected.

## License

[GPL-2.0-or-later](LICENSE), the free and open source license of QMK. You may use, change and share
this project, provided you keep the same license and give the sources. Borrowed work and thanks:
[CREDITS.md](CREDITS.md).
