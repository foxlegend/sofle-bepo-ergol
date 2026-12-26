// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of the site that need no browser. Run them with: node --test tests/site/modules.test.mjs
import assert from "node:assert/strict";
import { test } from "node:test";

// i18n.js reads the language of the browser when it loads.
globalThis.location = { search: "", href: "http://localhost/" };

const { ANALYSIS } = await import("../../docs/js/data/analysis.js");
const { KEYS, LAYOUTS } = await import("../../docs/js/data/keyboard.js");
const { COURSES, GESTURES, SETTINGS_TO_LEARN } = await import("../../docs/js/data/lessons.js");
const { CODE_LINES, CODE_TOKENS, NUMBER_PAD_TOKENS, NUMBERS, OTHER_SIGNS, PAIRS, SENTENCES } = await import("../../docs/js/data/texts.js");
const { WORDS } = await import("../../docs/js/data/words.js");
const { makeExerciseText, wordsWith } = await import("../../docs/js/exercise-texts.js");
const { ErgolEmulator, identifyGesture, isBepoReflex, laneOf, NUMBER_PAD_STROKES, strokesOf } = await import("../../docs/js/keymap.js");
const { ENGLISH } = await import("../../docs/js/locales/en.js");
const { FRENCH } = await import("../../docs/js/locales/fr.js");

/** Lists the paths of all the texts of a locale, with the names between braces they contain. */
function describeTexts(node, path = "") {
    if (typeof node === "string") return [`${path} ${(node.match(/\{\w+\}/g) ?? []).sort().join(" ")}`];
    return Object.entries(node).flatMap(([key, child]) => describeTexts(child, `${path}.${key}`));
}

/** Makes the event of a key press, for the emulator. */
function keyEvent(code, { shiftKey = false, altgr = false } = {}) {
    return { code, shiftKey, ctrlKey: false, altKey: false, metaKey: false, getModifierState: (name) => name === "AltGraph" && altgr };
}

test("both languages have the same texts, with the same blanks", () => {
    assert.deepEqual(describeTexts(FRENCH), describeTexts(ENGLISH));
});

test("every lesson, gesture and setting has a name", () => {
    for (const [course, lessons] of Object.entries(COURSES)) {
        assert.deepEqual(Object.keys(ENGLISH.lessons[course]), lessons.map(({ id }) => id));
    }
    for (const [gesture, keys] of Object.entries(GESTURES)) {
        assert.ok(ENGLISH.gestures.names[gesture] || /^F\d+$/.test(gesture), gesture);
        assert.ok(keys.every((key) => KEYS[key]), gesture);
    }
    for (const setting of SETTINGS_TO_LEARN) assert.ok(ENGLISH.gestures.settings[setting], setting);
});

test("every text can be typed in both layouts", () => {
    const texts = [...Object.values(SENTENCES).flat(), ...CODE_LINES, ...CODE_TOKENS, ...PAIRS, ...OTHER_SIGNS, ...NUMBERS, ...Object.values(WORDS).flat()];
    for (const layout of Object.keys(LAYOUTS)) {
        const missing = new Set(texts.join("")).difference(new Set(Object.keys(LAYOUTS[layout].strokes)));
        assert.deepEqual([...missing], [], layout);
    }
    for (const character of NUMBER_PAD_TOKENS.join("")) assert.ok(NUMBER_PAD_STROKES[character], character);
});

test("exercises only use the letters of their lesson", () => {
    for (const lesson of [...COURSES.bepo, ...COURSES.ergol, ...COURSES.layers].filter(({ kind }) => kind === "typing")) {
        for (const type of lesson.exercises) {
            const text = makeExerciseText(type, lesson, "mix", ["m"]);
            assert.ok(text.length > 50, `${lesson.id} ${type}`);
            const usesLetters = ["words", "sequences"].includes(type);
            if (usesLetters) assert.ok([...text].every((letter) => letter === " " || lesson.letters.includes(letter)), text);
        }
    }
});

test("words are filtered by letters", () => {
    assert.ok(wordsWith("asenrtiu", "", "fr").every((word) => /^[asenrtiu]+$/.test(word)));
    assert.ok(wordsWith("abcdefghijklmnopqrstuvwxyz", "w", "en").every((word) => word.includes("w")));
});

test("the emulator turns a plain keyboard into Ergo-L", () => {
    const emulator = new ErgolEmulator();
    const type = (...events) => events.map((event) => emulator.convert(event)).join("");
    assert.equal(type(keyEvent("KeyS"), keyEvent("KeyD"), keyEvent("KeyF")), "sen");
    assert.equal(type(keyEvent("KeyO"), keyEvent("KeyS")), "é"); // ★ then S
    assert.equal(type(keyEvent("KeyS", { altgr: true })), "(");
    assert.equal(type(keyEvent("KeyA", { shiftKey: true })), "A");
    assert.equal(type(keyEvent("KeyO"), keyEvent("Space")), "'");
    assert.equal(emulator.convert(keyEvent("ArrowLeft")), undefined);
});

test("on a Mac, Option chooses the signs of the emulator", () => {
    const optionA = { ...keyEvent("KeyA"), altKey: true };
    assert.equal(new ErgolEmulator().convert(optionA, true), "{");
    assert.equal(new ErgolEmulator().convert(optionA, false), undefined); // Alt + A is a shortcut on a PC
});

test("a Mac makes the same gestures with other shortcuts", () => {
    const onMac = {
        Home: { metaKey: true, key: "ArrowLeft" },
        "Shift+End": { metaKey: true, shiftKey: true, key: "ArrowRight" },
        "Ctrl+ArrowLeft": { altKey: true, key: "ArrowLeft" },
        "Ctrl+Shift+ArrowRight": { altKey: true, shiftKey: true, key: "ArrowRight" },
        "Ctrl+Backspace": { altKey: true, key: "Backspace" },
        "Ctrl+c": { metaKey: true, key: "c" },
        ArrowUp: { key: "ArrowUp" },
    };
    for (const [gesture, event] of Object.entries(onMac)) {
        assert.equal(identifyGesture(event, true), gesture);
        assert.ok(gesture in GESTURES, gesture);
    }
    assert.equal(identifyGesture({ ctrlKey: true, shiftKey: true, key: "ArrowLeft" }, false), "Ctrl+Shift+ArrowLeft");
});

test("bépo reflexes are recognized", () => {
    // In bépo, U is where Ergo-L has S.
    assert.ok(isBepoReflex("s", "u"));
    assert.ok(!isBepoReflex("t", "u"));
});

test("lanes follow the fingers, from left to right", () => {
    assert.deepEqual([..."auietsrn"].map((letter) => laneOf("bepo", letter)), [0, 1, 2, 3, 4, 5, 6, 7]);
    assert.deepEqual([..."asenrtiu"].map((letter) => laneOf("ergol", letter)), [0, 1, 2, 3, 4, 5, 6, 7]);
    assert.equal(laneOf("bepo", "A"), -1);
    assert.equal(strokesOf("bepo", "ê").length, 2);
});

test("the headline of the analysis is still true", () => {
    for (const { bepo, ergol } of Object.values(ANALYSIS)) assert.ok(ergol.same_finger < bepo.same_finger);
});
