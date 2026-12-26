# Known gaps

What does not work, what works only partly, and what nobody has checked. Everything the tests can measure was measured;
the rest says so.

- [Never tried for real](#never-tried-for-real)
- [Computers that are not supported](#computers-that-are-not-supported)
- [Signs that do not come out](#signs-that-do-not-come-out)
- [Behavior](#behavior)
- [Hardware](#hardware)
- [Web site](#web-site)

## Never tried for real

| What | What we have instead |
|---|---|
| **The keyboard itself**: timing of the thumb keys, comfort, brightness, link between the halves, rest of the lights and screens | the real firmware, compiled for a PC and tested there |
| **Alt codes and Unicode codes**, in real programs | a simulated computer that follows the rules of Windows. Programs that use Alt for themselves may react differently |
| **A real Mac** | layouts published by Unicode for OS X 10.9. ABC is assumed to be the same as U.S. |
| **A real Linux desktop** | the library that desktops use, but no desktop. Ctrl + Shift + U is imitated |
| **The drivers of bepo.fr**, and the one of Ergo-L for macOS | X.Org's description of bépo 1.1, and the Windows driver of Ergo-L |
| **The sounds of the games** | the tests check that they play, not that they are pleasant |
| **The web site in Firefox and Safari** | it is only tested in Chrome |

These checks have their own issues: [the keyboard](https://github.com/foxlegend/sofle-bepo-ergol/issues/1), [a Mac and a Linux desktop](https://github.com/foxlegend/sofle-bepo-ergol/issues/2), [Firefox](https://github.com/foxlegend/sofle-bepo-ergol/issues/3).

## Computers that are not supported

- **Other layouts.** On Windows: US without “International”, and the layouts of Belgium, Switzerland, Canada or the United
  Kingdom. On Linux: “French (legacy, alt.)” and “French (BEPO, AFNOR)”. On macOS: “French - PC”. Any of them gives
  wrong signs.
- **Bépo 1.0 on Windows or macOS**, from an old driver: a few signs of AltGr come out wrong.
- **Phones, tablets and ChromeOS.** Nothing was written for them.
- **Nothing is detected.** The keyboard can't see the system or the layout of the computer. After a change on either
  side, the text is wrong until the Settings layer is updated. This includes a login screen that uses another layout.

## Signs that do not come out

Letters, digits, ordinary punctuation, the accents of French and the signs of code come out everywhere. This table lists the
rest, without Unicode input: the signs written with plain ones, those that send nothing, and how many letters with rarer accents
send nothing, out of the 489 that the dead keys of bépo add, and the 370 of Ergo-L.

`tests/test_known_gaps.py` checks it: it can't be out of date.

<!-- measured -->
| Computer | Written with plain signs | Sends nothing | Accents lost, bépo and Ergo-L |
|---|---|---|---|
| Windows, US | Ĳ ĳ ſ ẞ ⁰ ⁴ ⁵ ⁶ ⁷ ⁸ ⁹ ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ − ≠ ≤ ≥, no-break hyphen, narrow no-break space | Ə ə | 410, 326 |
| Windows, AZERTY | Ĳ ĳ ſ ẞ ⁰ ⁴ ⁵ ⁶ ⁷ ⁸ ⁹ ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ − ≠ ≤ ≥, no-break hyphen, narrow no-break space | Ə ə | 410, 326 |
| Windows, standard AZERTY | Ĳ ĳ ſ ≤ ≥ | Ə ə | 48, 2 |
| Windows, bépo | Ĳ ĳ ẞ ≤ ≥ | Ə ə | 52, 6 |
| Windows, Ergo-L | Ĳ ĳ ſ − | Ə ə | 87, 3 |
| Linux, US | ª º Ĳ ĳ ſ ẞ – — ‚ „ • … ‰ − ≤ ≥, no-break space, no-break hyphen, narrow no-break space | Ə ə † ‡ | 87, 86 |
| Linux, AZERTY | ¦ ª º ¼ ½ ¾ Ĳ ĳ ſ ẞ • ‰ | ¶ Ə ə † ‡ | 250, 166 |
| Linux, standard AZERTY | ¦ ª ¬ º ¾ Ĳ ĳ ſ ‚ „ • | ¶ Ð Þ ð þ Ə ə | 46, 0 |
| Linux, “French” | ¼ ½ ¾ Ĳ ĳ Œ œ ſ – — … ‰ − ≠ ≤ ≥, no-break space, no-break hyphen, narrow no-break space | Ñ ñ Ə ə † ‡ | 152, 149 |
| Linux, “French (AZERTY)” | © ª « ¬ ® ± º » ¼ ½ ¾ Æ × ß æ ÷ Ĳ ĳ Œ œ ſ ẞ – — ‘ ’ ‚ “ ” „ • … ‰ ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ ™ − ≠ ≤ ≥, no-break space, no-break hyphen, narrow no-break space | ¡ ¢ ¶ ¿ Ð Ñ Þ ð ñ þ Ə ə † ‡ | 418, 331 |
| Linux, bépo | ‚ •, no-break hyphen | – | 0, 0 |
| Linux, Ergo-L | © ª ® º ¼ ½ ¾ Ĳ ĳ ſ ™ − | Ð Þ ð þ Ə ə † ‡ | 87, 3 |
| macOS, US | ¦ ² ³ ¹ ¼ ½ ¾ × Ĳ ĳ ſ ẞ ⁰ ⁴ ⁵ ⁶ ⁷ ⁸ ⁹ ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ −, no-break hyphen, narrow no-break space | Ð Þ ð þ Ə ə | 413, 329 |
| macOS, AZERTY | ¦ ² ³ ¹ ¼ ½ ¾ × Ĳ ĳ ſ ẞ ⁰ ⁴ ⁵ ⁶ ⁷ ⁸ ⁹ ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ −, no-break hyphen, narrow no-break space | Ð Þ ð þ Ə ə | 413, 329 |
| macOS, bépo | ¦ ª ¬ º ß Ĳ ĳ ẞ ‚ • ≤ ≥ | Ð Þ ð þ Ə ə | 52, 6 |
| macOS, Ergo-L | © ª ® º ¼ ½ ¾ Ĳ ĳ ſ ™ − | Ð Þ ð þ Ə ə † ‡ | 87, 3 |
<!-- /measured -->

- Unicode input brings all of them back where it exists, see the
  [guide](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol/README.md#with-unicode-input). It does not exist on a Mac in
  AZERTY, bépo or Ergo-L.
- Firefox, among others, ignores the Unicode codes of Windows. On Linux, they need IBus or a GTK program.
- On a Mac, “Unicode Hex Input” may disable Option + arrow in some programs.
- **Two accents on one letter**, as in Vietnamese (ở, ế), are out of reach everywhere.
- **Emoji** and other characters beyond U+FFFF are out of reach: the firmware stores a character in 16 bits.
- The keyboard types bépo 1.0. The dead keys that bépo 1.1 added (scientific signs, superscripts) are not there.

## Behavior

- **Caps Lock of the computer.** The keyboard has its own. If the computer's was left on from another keyboard, it is
  switched off at the first letter you type here. If its key was given another role there, letters come out in the wrong
  case.
- **Capitals on the simplest AZERTYs of Linux** need Caps Lock to be a real Caps Lock.
- **Num Lock** goes on and off again for each Alt code when it was off: its light flickers.
- **Slower signs.** A letter takes one key press; œ on Windows takes a whole code, about a twentieth of a second. If a slow
  program loses some, raise `SENDER_STEP_DELAY` a little.
- **Keys pressed during a slow sign.** The keyboard reads no key while it sends one: 10 to 50 ms as a rule, up to 90 ms for É
  on an AZERTY Windows. A key pressed and released within that time is lost, and two keys may come out in the wrong
  order. It should be rare at the default speed, but only a real keyboard can tell.
- **Repeating.** When the computer can't repeat a sign by itself, the keyboard does, at its own speed.
- **Shortcuts** made with an accented letter (Ctrl + É) send nothing, on purpose.
- **Games** receive the letters you type, not the places you press: W A S D are scattered in bépo and in Ergo-L.
- **On a Mac**, Menu and Insert do nothing useful, and the type of the keyboard has to be ANSI.
- `SEND_STRING`, `tap_code`, combos and key overrides are not translated.
- `HOME_ROW_MODS` is only tested in bépo.

## Hardware

- Only the Aurora Sofle v2 with two Liatris is built. Another controller needs a new build, and another keyboard a new
  keymap.
- Both halves need the same firmware. If they differ, the lights and screens of one half may stop following.
- The keymap can't be changed with VIA or Vial.
- **No room for another setting.** The 32 bits that QMK gives a keymap are full. The next one needs a shorter signature or
  more memory, and the saved choices will probably have to be made again.
- The titles on the screens are in French only.
- Bépo's Ê key does not exist on this keyboard: ê is on the Navigation layer, or ^ then e.

## Web site

- The exercises need a keyboard that already types: they can't check the settings of yours.
- Progress stays in one browser. It can't be moved to another.
- The words and sentences are only in French and in English.

Gaps of the code itself are in [CODE_REVIEW.md](CODE_REVIEW.md#what-remains).
