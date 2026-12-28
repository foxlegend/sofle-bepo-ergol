# Guide of the `bepo_ergol` keymap

The computer stays in a US layout or in AZERTY, on Windows, macOS or Linux. The keyboard sends the key presses
that give the right character there, whether you type in bépo or in Ergo-L.

Installing it is described in the [main README](../../../../../../README.md).

- [Coming from a TypeMatrix 2030](#coming-from-a-typematrix-2030)
- [Thumbs and layers](#thumbs-and-layers)
- [Settings](#settings)
- [Windows, macOS, Linux](#windows-macos-linux)
- [Lights](#lights)
- [Screens](#screens)
- [Ergo-L](#ergo-l)
- [What is sent to the computer](#what-is-sent-to-the-computer)
- [Limits](#limits)
- [Changing the keymap](#changing-the-keymap)

## Coming from a TypeMatrix 2030

This keymap was created for someone who typed bépo on a TypeMatrix 2030. The six columns of each hand are
where that keyboard has them. Its seventh column on the right (%, W, Shift) does not exist on the Sofle:

| Key | New place |
|---|---|
| W | left of B. This is the place schodet chose in the thread “Bépo sur Sofle” of the bépo forum |
| Tab | left thumb, third key. Also left of B on the Navigation and Numbers layers |
| % | AltGr + =, the key right before its old place. Also on the Numbers layer |
| Right Shift | left thumb |
| Enter, Backspace | under the thumbs. Pressing the right encoder also gives Enter |
| Escape | left Ctrl, tapped alone |

Moving % pushes a few signs away: ≠ is on AltGr + Shift + =, and ′ ″ ‰ are on the Numbers layer, on the
bottom right, with °.

For Alt + Tab: Alt under the right thumb (fourth key), Tab under the left one.

## Thumbs and layers

| Thumb | Tapped | Held |
|---|---|---|
| left, fourth key | Shift for the next letter | Shift |
| left, large key | Backspace | Navigation layer |
| right, large key | Space | Space |
| right, second key | AltGr for the next character | AltGr |
| right, third key | Enter | Numbers layer |

- To repeat Backspace: tap it, then hold it at once. To repeat Enter, tap it again.
- A tapped Shift is for the next letter only. A second tap or Escape cancels it, and it is forgotten after
  two seconds.
- AltGr may be tapped in the same way: tap it, then Space, for `_`. The right thumb never has to press both at once.
  A second tap cancels it, and so does any key that types no character.
- A tapped Shift, then Space, gives an ordinary space. Hold Shift to get a no-break space.
- The encoders: the left one turns the volume and mutes when pressed, the right one turns the pages and gives Enter
  when pressed.
- Ctrl, Alt and Win go with the letter you read: Ctrl + the C of the layout copies.
- On the top row of bépo, Ctrl with + - / * keeps the sign (zoom, comment). The other keys, and all of them
  with Win or Shift, mean the digit.

Maps: [bépo](../../../../../../docs/images/en/bepo.png),
[AltGr in bépo](../../../../../../docs/images/en/bepo-altgr.png),
[Ergo-L](../../../../../../docs/images/en/ergol.png),
[★ in Ergo-L](../../../../../../docs/images/en/ergol-star.png),
[AltGr in Ergo-L](../../../../../../docs/images/en/ergol-altgr.png),
[Navigation](../../../../../../docs/images/en/navigation.png),
[Numbers](../../../../../../docs/images/en/numbers.png),
[Settings](../../../../../../docs/images/en/settings.png).

## Settings

Hold Backspace, then AltGr. Every choice is saved. The keys below are named after bépo.

| Key | Keycode | Effect |
|---|---|---|
| `"` | `SET_LAYOUT_BEPO` | type in bépo |
| `«` | `SET_LAYOUT_ERGOL` | type in Ergo-L |
| `»` | `SET_SYSTEM_WINDOWS` | the computer runs Windows (at first start) |
| `(` | `SET_SYSTEM_LINUX` | the computer runs Linux |
| `)` | `SET_SYSTEM_MACOS` | the computer is a Mac |
| B | `SET_HOST_US` | the computer uses a US layout (at first start) |
| É | `SET_HOST_FR` | the computer uses AZERTY; again for its other AZERTYs |
| P | `SET_HOST_BEPO` | the computer has bépo |
| W | `SET_HOST_ERGOL` | the computer has Ergo-L |
| O | `SET_UNICODE` | Unicode input: off, codes of the system (`H`) and, on Windows, WinCompose (`W`) |
| È | `SET_HELP_COLORS` | help colors, or the usual RGB effects |
| `,` | `SET_PINNED_SHEET` | cheat sheet always on the screens, or on demand |
| K | `SET_SCENE` | next animated scene |
| `$` | `QK_BOOT` | prepares this half for a new firmware |

## Windows, macOS, Linux

Tell the keyboard which system it is plugged into, then which layout is set there. These are the ones it expects:

| | US (key B) | AZERTY (key É) |
|---|---|---|
| Windows | United States-International | French (Legacy, AZERTY) |
| macOS | ABC, or U.S. | French |
| Linux | English (US, intl., with dead keys) | French (alt.) |

They all come with the system. There are other AZERTYs: tap É again to go through those of the system. The screens show
which one is chosen.

| Screen | É key | Windows | Linux |
|---|---|---|---|
| `FR` | `F` | French (Legacy, AZERTY) | French (alt.) |
| `FN` | `N` | French (Standard, AZERTY), the new standard, in Windows 11 | French (AZERTY, AFNOR) |
| `FB` | `B` | – | French |
| `FP` | `P` | – | French (AZERTY) |

On Linux, prefer “French (alt.)” if you may choose: the last two lack œ, and `FP` lacks « » as well. Their missing capitals
(É, È, Ç, À, Ù) are typed with Caps Lock, so they need a Caps Lock key that was not given another role.

**On a Mac**

- Ctrl and Command trade places, so that the same fingers copy and paste everywhere: the Ctrl key gives Command,
  the Win key gives Ctrl. In a terminal, use the Win key to interrupt a program. Alt gives Option.
- The keys of the Navigation layer send what a Mac expects: Command + arrow for the start and end of the line, Option +
  arrow for words, Command + Shift + 5 for a screenshot.
- When macOS asks for the type of the keyboard, choose **ANSI**. With another type, `` ` `` and `~` (US), or `<` and `>`
  (AZERTY), come out wrong.

**If the computer has bépo or Ergo-L**, tap P or W on the Settings layer. You may still type in either layout. The
keyboard expects these versions:

| | bépo (key P) | Ergo-L (key W, left of B) |
|---|---|---|
| Windows | version 1.1: “French (Standard, BÉPO)” of Windows 11, or the driver of [bepo.fr](https://bepo.fr) | the driver of [ergol.org](https://ergol.org) |
| macOS | version 1.1, from bepo.fr | from ergol.org |
| Linux | “French (BEPO)”, not “AFNOR” | “French (Ergo-L)” |

Bépo 1.0 and 1.1 differ on AltGr, and on one key that matters to programmers: the apostrophe gives ’ in 1.1. The
keyboard fetches `'` where it is.

## Lights

| Color | Meaning |
|---|---|
| blue | home row, function keys |
| soft white | other letters and signs |
| pink | W and Tab in bépo (they moved), shortcuts of the Navigation layer |
| yellow | Shift |
| dim purple | Ctrl, Alt, Win |
| cyan | Backspace, which opens Navigation, and the arrows of that layer |
| green | Enter, which opens Numbers, and the digits |
| orange | AltGr and accents |
| red | erasing, Escape |
| off | nothing there |

After an accent, only the letters that can take it pulse in orange.

The light underneath tells the mode: cyan for Navigation, green for Numbers, orange for AltGr or an accent,
yellow for Shift, red for Caps Lock, white for Settings. At rest it tells the computer's layout: blue for US,
white for AZERTY, purple for bépo, pink for Ergo-L.

Lights and screens go off after five minutes without a key, and at once when the computer sleeps. Any key brings them
back, and is typed as usual.

![Lights in bépo](../../../../../../docs/images/en/lights-bepo.png)

## Screens

At rest and while typing, a scene follows your speed:

1. **Aurora**, over mountains, a cabin and a lake. Each key lights a ray.
2. **Japanese garden**. Each key frees a petal, and typing fast raises the wind.
3. **Fireflies**, one per key. They go out one by one when you stop; the deer looks up when you type.
4. **Milky Way**. Your keys light stars that form constellations.

![The four scenes](../../../../../../docs/images/en/scenes.gif)

When you hold a layer key, the screens show what each key of that half does. The sheet opens at once for the
layers, and only if you hesitate for AltGr (0.2 s), Shift and accents (0.35 s). From top to bottom: the five
columns of letters, the thumb keys, and after ↕ the outer column. Pressed keys are inverted.

The bottom line always shows the computer's layout (US, FR, BP, EL...), yours (`b` or `e`), and the modifiers in
use. The titles of the sheets are in French, like the layouts: MAJ is Shift, RÉG is Settings.

## Ergo-L

When you switch, a wave of light crosses both halves in one second, orange and rightwards for Ergo-L, blue and
leftwards for bépo, and the screens write the name of the layout. There is nothing to wait for: the keyboard
already types in the new layout.

![Switching layouts](../../../../../../docs/images/en/layout-change.gif)

- The tables follow [Ergo-L 1.0](https://ergol.org).
- ★ is right of D. Tap ★, then a letter: ★ E = è, ★ S = é, ★ A = à, ★ N = ê, ★ C = ç, ★ O = œ. ★ then Space
  gives ’. ★ ★ then a vowel gives a diaeresis.
- A key without an accent just gives its letter after ★. Escape or Backspace cancels ★.
- The symbols of code are on AltGr, under the right thumb.
- Tab is back at the left of Q, and the third thumb key is a Ctrl.
- Outer columns: `` ` `` Tab Shift Ctrl on the left, / = ' \ on the right. The keys [ ] and < > have no room of
  their own: these signs are on AltGr.
- Every dead key of Ergo-L is there, on AltGr + Shift. Followed by a space, they give their sign.
- An accent may be combined with ★: ¯ then ★ Z = ǣ.

## What is sent to the computer

1. The key of the computer's layout that bears the character (é, «, €...);
2. otherwise one of its dead keys, then the letter (ê, à...);
3. otherwise, on Windows, the code Alt + 0nnn (œ, …, –, —, “ ”, no-break space, É in AZERTY);
4. otherwise Unicode input, if you turned it on: ₂ ⁴ ā ő ş ẞ α ₿...
5. otherwise plain characters that mean the same.

### Without Unicode input

This is how the keyboard starts, and French, English and code need nothing more. The signs that the computer can't
receive are replaced. On Windows:

| Sign | Sent | | Sign | Sent |
|---|---|---|---|---|
| ≤ ≥ ≠ | `<=` `>=` `!=` | | ₀ to ₉ | the digit |
| − ′ ″ | `-` `'` `"` | | ⁰, ⁴ to ⁹ | `^0`, `^4` to `^9` |
| ĳ Ĳ ẞ ſ | `ij` `IJ` `SS` `s` | | narrow no-break space | no-break space |

macOS and Linux have ≤ ≥ ≠ or some superscripts on their keys: then the real sign is sent. Conversely, Linux in US
International lacks … – — and the no-break space: it gets `...` `-` `--` and an ordinary space. Wherever © ™ or œ are missing, you get `(c)` `(tm)` `oe`.

Letters with the accents of other languages (ā, ő), Greek and rare currencies send nothing when the computer lacks them: losing an accent can
change a word without anybody noticing.

### With Unicode input

It is chosen with the O key of the Settings layer (P in Ergo-L). The screens show the choice.

- **Windows, codes (`H`)**, no program to install. Windows ignores these codes until you allow them, once, for your
  account: open [`enable_unicode_input.reg`](../../../../../../tools/windows/enable_unicode_input.reg), or run this
  in a command prompt. Then log out and back in.

      reg add "HKCU\Control Panel\Input Method" /v EnableHexNumpad /t REG_SZ /d 1

  Then tap the O key twice, until the screens show `H`. The keyboard can't do it by itself: as long as Windows
  does not expect these codes, they may open a menu. This is why they are off at first. Some programs ignore them,
  Firefox for instance.
- **Windows, WinCompose (`W`)**, more reliable where it is installed. In its settings, choose **Scroll Lock** as the
  Compose key, not right Alt, which is AltGr. Only use it where WinCompose runs: elsewhere the sequence would be
  typed in clear and end with **Enter**, which may send a message.
- **macOS (`H`)**: in the settings of the Mac, add the input source **Unicode Hex Input** and select it. It is a US
  layout, so this choice only exists with the US setting. It needs macOS 13.3 or later, where a bug that prevented à was
  fixed. Option + arrow may stop working in some programs: go back to ABC if you miss it.
- **Linux (`H`)**: Ctrl + Shift + U, then the code. It works on desktops that use IBus, such as GNOME, and in GTK programs.
  Elsewhere the code would be typed in clear.

## Limits

- One accent at a time: Vietnamese letters with two accents (ở, ế) are out of reach.
- `SEND_STRING`, `tap_code`, combos and key overrides are not translated.
- The keyboard reads no key while it sends a sign: from 10 to 50 ms as a rule, up to 90 ms for É on an AZERTY computer.
- If accents get lost in a slow program, add `#define SENDER_STEP_DELAY 8` to `config.h`. Do not go much further: the time
  above grows as much, and fast typing would lose letters.

The full list is in [KNOWN_GAPS.md](../../../../../../KNOWN_GAPS.md): what was never tried for real, the computers that are
not supported, and the signs that each one misses.

## Changing the keymap

- **Keys**: `keymap.c`. A keycode names a place; the characters come from `layouts.c`.
- **Hold Win, Alt, Ctrl and Shift on the home row**: remove the `//` before `#define HOME_ROW_MODS` in
  `config.h`. Try it once the rest feels natural.
- **Rest**: `IDLE_TIMEOUT` in `config.h`, the time without a key before lights and screens go off.
- **Timing**: `TAPPING_TERM` in `config.h`. Increase it if keys turn into layers too fast.
- **Colors**: the tables at the top of `lights.c`.
- **Scenes**: one file each in `scenes/`. `scenes/scene.h` tells what a scene must provide.

How the code is organized: [CONTRIBUTING.md](../../../../../../CONTRIBUTING.md).
