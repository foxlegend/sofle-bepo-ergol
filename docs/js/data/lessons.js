// SPDX-License-Identifier: GPL-2.0-or-later
// The three courses: bépo on the Sofle, Ergo-L, and the layers. Titles and advice are in the
// locales, under "lessons".
import { NAMED_KEYS } from "./keyboard.js";

/** Every letter the exercises may use. */
export const ALL_LETTERS = "abcdefghijklmnopqrstuvwxyzéèêëàâçîïôùûœ";

/**
 * A gesture of the Navigation layer: which keys to press, besides the thumb that holds the layer.
 * The identifier is what the browser reports on a PC, for instance "Ctrl+Shift+ArrowLeft".
 */
const { navigation } = NAMED_KEYS;
const SHIFT = navigation.KC_LSFT;
const MOVES = {
    ArrowLeft: [navigation.KC_LEFT],
    ArrowDown: [navigation.KC_DOWN],
    ArrowUp: [navigation.KC_UP],
    ArrowRight: [navigation.KC_RGHT],
};
const JUMPS = {
    Home: [navigation.LINE_START],
    End: [navigation.LINE_END],
    PageUp: [navigation.KC_PGUP],
    PageDown: [navigation.KC_PGDN],
    "Ctrl+ArrowLeft": [navigation.WORD_LEFT],
    "Ctrl+ArrowRight": [navigation.WORD_RIGHT],
};
const DELETIONS = {
    Delete: [navigation.KC_DEL],
    Backspace: [navigation.KC_BSPC],
    "Ctrl+Backspace": [navigation.ERASE_WORD],
};
const SELECTIONS = {
    "Shift+ArrowLeft": [navigation.KC_LEFT, SHIFT],
    "Shift+ArrowRight": [navigation.KC_RGHT, SHIFT],
    "Shift+ArrowDown": [navigation.KC_DOWN, SHIFT],
    "Shift+Home": [navigation.LINE_START, SHIFT],
    "Shift+End": [navigation.LINE_END, SHIFT],
    "Ctrl+Shift+ArrowLeft": [navigation.WORD_LEFT, SHIFT],
    "Ctrl+Shift+ArrowRight": [navigation.WORD_RIGHT, SHIFT],
};
const CLIPBOARD = {
    "Ctrl+z": [navigation.UNDO],
    "Ctrl+x": [navigation.CUT],
    "Ctrl+c": [navigation.COPY],
    "Ctrl+v": [navigation.PASTE],
};
const FUNCTION_KEYS = Object.fromEntries(Array.from({ length: 10 }, (_, i) => [`F${i + 1}`, [navigation[`KC_F${i + 1}`]]]));

/** Every gesture: {identifier: keys to press}. */
export const GESTURES = { ...MOVES, ...JUMPS, ...DELETIONS, ...SELECTIONS, ...CLIPBOARD, ...FUNCTION_KEYS };

/** Keys of the Settings layer worth knowing by heart. They are asked by pointing, not by typing. */
export const SETTINGS_TO_LEARN = [
    ..."QK_BOOT SET_LAYOUT_BEPO SET_LAYOUT_ERGOL SET_SYSTEM_WINDOWS SET_SYSTEM_LINUX SET_SYSTEM_MACOS".split(" "),
    ..."SET_HOST_US SET_HOST_FR SET_HOST_BEPO SET_HOST_ERGOL SET_UNICODE SET_HELP_COLORS".split(" "),
    ..."RM_TOGG RM_VALU RM_VALD RM_NEXT SET_PINNED_SHEET SET_SCENE".split(" "),
    ..."KC_VOLD KC_MUTE KC_VOLU KC_MPRV KC_MPLY KC_MNXT".split(" "),
];

/**
 * A lesson.
 *
 * @typedef {object} Lesson
 * @property {string} id            identifier, unique in its course
 * @property {string} kind          "typing", "gestures", "settings" or "editing"
 * @property {string[]} [exercises] typing: kinds of exercises offered, the first one by default
 * @property {string} [letters]     typing: letters the words may contain
 * @property {string} [focus]       typing: characters being learned; each word has one at least
 * @property {string} [wordLanguage]   typing: language selected at first
 * @property {boolean} [onNumberPad]   typing: shows the number pad instead of the letters
 * @property {boolean} [choosesLayout] typing: the user picks bépo or Ergo-L
 * @property {string[]} [gestures]  gestures: identifiers to practice
 */

/** @type {Lesson[]} */
const BEPO = [
    { id: "columns", kind: "typing", exercises: ["words"], letters: ALL_LETTERS, focus: "aeuitsrn" },
    { id: "thumbs", kind: "typing", exercises: ["sentences"], letters: ALL_LETTERS },
    { id: "w", kind: "typing", exercises: ["words", "sequences"], letters: ALL_LETTERS, focus: "w", wordLanguage: "en" },
    { id: "rightEdge", kind: "typing", exercises: ["words", "sequences"], letters: ALL_LETTERS, focus: "zmçjf" },
    { id: "signs", kind: "typing", exercises: ["pairs", "signs"] },
    { id: "digits", kind: "typing", exercises: ["numbers"] },
    { id: "arrows", kind: "editing" },
    { id: "code", kind: "typing", exercises: ["code"] },
    { id: "texts", kind: "typing", exercises: ["sentences", "words"], letters: ALL_LETTERS },
];

/** The first lessons of Ergo-L add letters little by little: [identifier, new letters, options]. */
const ERGOL_STEPS = [
    ["home", "asenrtiu", {}],
    ["oldc", "oldc", {}],
    ["mphg", "mphg", {}],
    ["accents", "éèêàçâîôûùœ'", { exercises: ["words", "sequences"], wordLanguage: "fr" }],
    ["fywvb", "fywvb", {}],
    ["qjkxz", "qjkxz", {}],
];

/** @type {Lesson[]} */
const ERGOL = [
    ...ERGOL_STEPS.map(([id, focus, options], rank) => ({
        id,
        kind: "typing",
        exercises: ["sequences", "words"],
        focus,
        letters: ERGOL_STEPS.slice(0, rank + 1).map(([, letters]) => letters).join(""),
        ...options,
    })),
    { id: "words", kind: "typing", exercises: ["words"], letters: ALL_LETTERS },
    { id: "sentences", kind: "typing", exercises: ["sentences"], letters: ALL_LETTERS },
    { id: "brackets", kind: "typing", exercises: ["pairs"] },
    { id: "operators", kind: "typing", exercises: ["signs"] },
    { id: "digits", kind: "typing", exercises: ["numbers"] },
    { id: "code", kind: "typing", exercises: ["code"] },
    { id: "texts", kind: "typing", exercises: ["sentences"], letters: ALL_LETTERS },
];

/** Returns the identifiers of several groups of gestures. */
const gesturesOf = (...groups) => groups.flatMap((group) => Object.keys(group));

/** @type {Lesson[]} */
const LAYERS = [
    { id: "arrows", kind: "gestures", gestures: gesturesOf(MOVES) },
    { id: "jumps", kind: "gestures", gestures: gesturesOf(JUMPS, MOVES) },
    { id: "deleting", kind: "gestures", gestures: [...gesturesOf(DELETIONS), "Ctrl+ArrowLeft", "Ctrl+ArrowRight"] },
    { id: "selecting", kind: "gestures", gestures: gesturesOf(SELECTIONS) },
    { id: "clipboard", kind: "gestures", gestures: gesturesOf(CLIPBOARD) },
    { id: "editing", kind: "editing" },
    { id: "functionKeys", kind: "gestures", gestures: gesturesOf(FUNCTION_KEYS) },
    { id: "numberPad", kind: "typing", exercises: ["numberPad"], onNumberPad: true },
    { id: "brackets", kind: "typing", exercises: ["pairs"], choosesLayout: true },
    { id: "otherSigns", kind: "typing", exercises: ["signs", "code"], choosesLayout: true },
    { id: "settings", kind: "settings" },
    { id: "everything", kind: "gestures", gestures: gesturesOf(MOVES, JUMPS, DELETIONS, SELECTIONS, CLIPBOARD) },
];

/** The courses, by identifier. */
export const COURSES = { bepo: BEPO, ergol: ERGOL, layers: LAYERS };
