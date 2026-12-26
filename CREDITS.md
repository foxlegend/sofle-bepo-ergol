# Credits and licenses

This repository is distributed under the GPL, version 2 or later (see `LICENSE`), like QMK, which it
depends on.

- **[QMK](https://github.com/qmk/qmk_firmware)**: GPL-2.0-or-later. `config.h` started from splitkb.com's
  configuration of the Aurora Sofle v2, and part of the signs of `font_glyphs.h` come from QMK's font.
- **[Bépo](https://bepo.fr)**: the layout and its dead keys.
- **[Ergo-L](https://ergol.org)**: the layout, under the WTFPL license.
- **[kalamine](https://github.com/OneDeadKey/kalamine)**: the dead key tables of `dead_key_tables.h`, under the
  MIT license copied below.
- **[Inter](https://rsms.me/inter/)**: font of the images and printable sheets, and
  **[Red Hat Display, Text and Mono](https://github.com/RedHatOfficial/RedHatFont)**: fonts of the web site, unmodified in
  `docs/fonts/` with their license. SIL Open Font License 1.1.
- **X.Org**: Compose tables, for the horn and hook of bépo, and the reference of the tests.
- **[CLDR](https://cldr.unicode.org)**, by Unicode: description of the layouts of macOS, used by the tests. Unicode
  License. **[libxkbcommon](https://xkbcommon.org)** runs the layouts of Linux in the tests.
- **[kbdlayout.info](https://kbdlayout.info)**: what the bépo and the new AZERTY of Windows 11 type, used by the tests.
- The place of W comes from the keymap that schodet shared on the bépo forum.
- **Claude**, Anthropic's AI, wrote the code and the documentation.

## License of kalamine

```
MIT License

Copyright (c) 2018 Fabien Cazenave

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
