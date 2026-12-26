# Code review

Two reviews: [the rewrite](#first-review-the-rewrite) of the first public version, then [what was added
since](#second-review-what-was-added-since).

**Method.** The findings use the decay risks and the *Symptom, Source, Consequence, Remedy* format of
[brooks-lint](https://github.com/hyhmrright/brooks-lint): R1 cognitive overload, R2 change propagation, R3
knowledge duplication, R4 accidental complexity, R5 dependency disorder, R6 domain model distortion, T for tests.
Three questions come from Lauren Tan's [pstack](https://github.com/cursor/plugins): what can be removed before
adding anything, does it really work, and does the reader have to keep too much in mind.

Both were applied with one difference, asked by the owner of the project: **every function and data structure is
documented**, private ones included.

The reviewer, Claude, also wrote the code. Read this as a self-review, not as an outside opinion.

## First review: the rewrite

**Scope:** the first public version (commit `682babb`), then the rewrite that followed. Firmware, tests, tools
and web site. The numbers and the score below date from that rewrite: they say nothing of what came later.

| | Before | After |
|---|---|---|
| **Health Score** (balanced preset) | 61/100 | 97/100 |
| Longest function of the firmware | 142 lines | 36 lines |
| Functions over 40 lines | 6 | 0 |
| Firmware files, functions | 9, 98 | 59, 236 |
| Longest line of the site, data and texts aside | 868 characters | 164 characters |
| Undocumented functions of the firmware | 64 of 98 | none, checked by a test |

### How the rewrite was checked

Behavior had to stay the same. The old and the new firmware ran on the same random scripts: key presses in every
combination of settings, both halves, the four scenes. USB reports, LED colors and screens had to be identical,
byte for byte. Over ten thousand pictures were compared.

This caught one mistake of the rewrite: a counter of the firefly scene had become too small, and some lights went
out early. Then eight faults were planted on purpose in the new code, to test the tests. Seven were detected. The
eighth changed nothing at all: it was in a flag that had no effect, which was removed.

### Findings of the first version, all fixed

#### 🟡 Warning

**R1 Cognitive Overload — Functions that did everything (Warning)**
Symptom: `process_record_bepo_host()` took 142 lines and handled settings, accents, shortcuts, layers and sending.
Each scene was one function of 91 to 122 lines.
Source: Refactoring — Long Function.
Consequence: changing the rule of one accent meant reading all of it.
Remedy: split by responsibility into `translator.c`, `character_sender.c`, `thumb_shift.c`, `auto_repeat.c`, and one
function per element of a scene.

**R3 Knowledge Duplication — Rules written twice (Warning)**
Symptom: the rules of Caps Lock and of the fallback characters existed in the typing engine and in the drawing code.
The modifiers of a keycode were unpacked in two places. The keymap and the display each had their own list of layer
numbers. The bépo row of the computer's dead keys repeated the bépo table.
Source: The Pragmatic Programmer — DRY.
Consequence: a fix in one place would have made the lights lie about what a key types.
Remedy: `layout_caps_lock_affects()`, `layout_level()`, `replacement_for()`, `keycode_modifiers()` and `layers.h` are now
the only source of each rule.

**R6 Domain Model Distortion — Everything was called bépo (Warning)**
Symptom: `bepo_host.c`, the `bepo` keymap and the `BH_` keycodes also contained Ergo-L.
Source: Domain-Driven Design — Ubiquitous Language.
Consequence: nobody could tell what was specific to bépo.
Remedy: the keymap is `bepo_ergol`, shared modules have neutral names, and `bepo` only names what belongs to bépo.

**R6 Domain Model Distortion — One number, two meanings (Warning)**
Symptom: ★ had the value `0xE100`, which was also the “up arrow” icon of the font.
Source: Domain-Driven Design — Value Objects.
Consequence: ★ would have been drawn as an arrow by any code that forgot to treat it apart.
Remedy: characters, dead keys and icons have separate ranges, declared in `characters.h` and `icons.h`.

**R5 Dependency Disorder — Typing waited for the missing half (Warning)**
Symptom: when the other half did not answer, the exchange was tried again on every pass of the main loop.
Source: The Pragmatic Programmer — Temporal Coupling.
Consequence: a half used alone could have become slow, as each attempt blocks the keyboard until it times out.
Remedy: at most one attempt every 100 ms after a failure. `test_missing_half_does_not_slow_typing` protects it.

**T1 Test Obscurity — Tests glued together with `exec` (Warning)**
Symptom: test files executed pieces of one another's source, cut at a comment. Shortcuts were printed, and never
compared with anything.
Source: xUnit Test Patterns — Obscure Test.
Consequence: a broken shortcut passed the tests, and moving a comment broke them.
Remedy: `unittest`, with a simulated user (`Typist`) and a simulated computer (`Computer`). Every result is asserted.

**R1 Cognitive Overload — A web page nobody could edit (Warning)**
Symptom: two files, one-letter names, lines of 800 characters, texts mixed with code.
Source: Code Complete — Layout and Style.
Consequence: translating it, or fixing a game, meant rewriting it.
Remedy: 33 small modules, texts in `js/locales`, data generated from the keymap.

#### 🟢 Suggestion

**R3 Knowledge Duplication — The site had its own copy of the keymap (Suggestion)**
Symptom: the labels of the keys were typed by hand in the page.
Source: The Pragmatic Programmer — DRY.
Consequence: moving a key would have left the lessons wrong.
Remedy: `tools/generate_site_data.py` reads the compiled firmware, and the tests fail if the result is out of date.

**R4 Accidental Complexity — Functions nobody called (Suggestion)**
Symptom: three public functions had no caller.
Source: Refactoring — Speculative Generality.
Consequence: more to read, for nothing.
Remedy: removed.

**R1 Cognitive Overload — Characters as numbers (Suggestion)**
Symptom: the tables said `0x2019` where they meant `’`.
Source: Code Complete — Magic Numbers.
Consequence: nobody can check a layout written that way.
Remedy: `u'’'`, and names for the characters that can't be seen.

**R4 Accidental Complexity — A header full of code (Suggestion)**
Symptom: `decors.h` held 750 lines of functions, and relied on names defined by the file that included it.
Source: Clean Architecture — Common Closure Principle.
Consequence: a scene could not be understood, or compiled, alone.
Remedy: one file per scene, behind the small interface of `scenes/scene.h`.

**R2 Change Propagation — The translator also applied the settings (Suggestion)**
Symptom: `translator.c` handled the keys of the Settings layer next to the typing rules.
Source: Refactoring — Divergent Change.
Consequence: a new setting touched the file where mistakes cost the most.
Remedy: `setting_keys.c`, when the choice of the system brought the settings to twelve.

## Second review: what was added since

**Scope:** commits `83d3175` to `59ca3b3`: replacements of rare signs, macOS, Linux, computers that have bépo or Ergo-L,
the other AZERTYs, the locks. The whole repository was read again.

| | |
|---|---|
| Longest function of the firmware | 39 lines, the list of settings |
| Functions over 40 lines | 0 |
| Firmware files, functions | 69, 264 |
| Undocumented functions | none |

### Findings of the second review, all fixed

#### 🟡 Warning

**R4 Accidental Complexity — The screens never rested (Warning)**
Symptom: QMK switches a screen off when its picture stays the same for a minute. The scenes always move. After thirty minutes
without a key, all four were still playing, and the half without the cable kept its screen on while the computer slept.
Source: Release It! — Steady State.
Consequence: OLED screens that stay on all day wear out unevenly and keep a ghost of the picture.
Remedy: `must_rest()` in `screen.c` and `IDLE_TIMEOUT`, shared with the lights. `RestTest` checks both halves.

**R6 Domain Model Distortion — Advice that could lose letters (Warning)**
Symptom: the guide advised to triple `SENDER_STEP_DELAY` for slow programs. It did not say that the keyboard reads no key
during these steps.
Source: The Pragmatic Programmer — Design by Contract.
Consequence: É could have taken more than a quarter of a second, enough to swallow the next letter.
Remedy: smaller advice, and the cost is written in the guide, in the header and in `KNOWN_GAPS.md`.

**T3 Coverage Illusion — The speed went on falling after the exercise (Warning)**
Symptom: the site measured the speed again each time the page was drawn, even once the text was finished.
Source: Working Effectively with Legacy Code — Characterization Tests.
Consequence: 180 words per minute became 95 after changing an option. The saved result was right.
Remedy: the end of the attempt is remembered, and a browser test compares the numbers.

#### 🟢 Suggestion

**R5 Dependency Disorder — Fonts asked from another company (Suggestion)**
Symptom: the pages loaded their fonts from Google.
Source: Clean Architecture — Stable Dependencies Principle.
Consequence: Google saw the address of each visitor, and the site looked different where it is blocked.
Remedy: the fonts are in `docs/fonts/`. The browser tests fail if a page asks anything from another site.

**R1 Cognitive Overload — Two passages hard to read (Suggestion)**
Symptom: `encode()` packed all the settings in one line of 600 characters, and `clang-format` had broken the table of
`editing_keys.c` in the middle of its keys.
Source: Code Complete — Layout and Style.
Consequence: a wrong bit there would have been hard to see.
Remedy: one line per setting, and compile-time checks that each one fits in its bits.

## What remains

### 🟢 Suggestion

**R2 Change Propagation — The memory of the settings is full (Suggestion)**
Symptom: `user_settings.c` uses the 32 bits that QMK gives a keymap: 20 for a signature, 12 for the settings.
Source: The Pragmatic Programmer — Reversibility.
Consequence: another setting can't be added without changing the format, and the user may have to choose everything again.
Remedy: `EECONFIG_USER_DATA_SIZE`, the day a setting is worth it.

**R5 Dependency Disorder — Exercises keep their state in the module (Suggestion)**
Symptom: `typing-exercise.js`, `gesture-exercise.js` and `games.js` hold their state in module variables.
Source: Working Effectively with Legacy Code — Hidden Dependencies.
Consequence: they can only be tested in a browser.
Remedy: turn them into classes, as the games already are, if a second exercise ever has to live on the same page.

**T2 Test Brittleness — The rhythm game is tested in real time (Suggestion)**
Symptom: one test plays a whole tune, which takes a minute and depends on the speed of the machine.
Source: xUnit Test Patterns — Slow Tests.
Consequence: the browser tests take more than two minutes, and a slow machine could fail them.
Remedy: give the game a clock that the test can advance.

## Not covered

- **The real keyboard.** The firmware compiles for the RP2040 and passes its tests on a PC. Timing, brightness and
  comfort can only be judged with the hands on the keys.
- **The sounds of the games.** The tests check that they play, not that they are pleasant.
