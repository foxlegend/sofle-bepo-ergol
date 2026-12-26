// SPDX-License-Identifier: GPL-2.0-or-later
// The typing exercise: a text to copy, with the next key shown on the drawing.
import { BASE_LABELS, KEYS, LAYER_LABELS, LAYOUTS } from "./data/keyboard.js";
import { makeExerciseText } from "./exercise-texts.js";
import { byId, escapeHtml, isLetter, topCharacters } from "./helpers.js";
import { formatNumber, formatPercent, language, translate, translateCount } from "./i18n.js";
import { ErgolEmulator, isBepoReflex, isSameCharacter, LEVEL, NUMBER_PAD_STROKES, strokesOf, THUMB_KEYS } from "./keymap.js";
import { drawKeyboard } from "./keyboard-view.js";
import { addSession, weakLetters } from "./progress.js";

const TARGET_ACCURACY = 97; // percent
const TARGET_SPEED = 20; // words per minute
const CHARACTERS_PER_WORD = 5; // usual convention
const MIN_TIME = 1200; // ms before a speed means something

const emulator = new ErgolEmulator();

/** The exercise in progress. */
let course = "bepo";
let lesson = null;
let onFinished = () => {};
let attempt = null;

/** Starts counting from zero, on a new text. */
function newAttempt(text) {
    return { target: [...text], typed: [], startTime: 0, endTime: 0, keystrokes: 0, mistakes: {}, bepoReflexes: 0, isFinished: false };
}

/** Returns the layout to draw: the one of the course, or the one chosen in the layers course. */
function shownLayout() {
    return course === "layers" ? byId("exercise-layout").value : course;
}

// ------------------------------------------------------------------------------------------------
// Results
// ------------------------------------------------------------------------------------------------

/** Returns the accuracy in percent and the speed in words per minute. */
function measure() {
    const mistakeCount = Object.values(attempt.mistakes).reduce((sum, count) => sum + count, 0);
    const accuracy = attempt.keystrokes ? Math.max(0, 100 * (1 - mistakeCount / attempt.keystrokes)) : 100;
    const elapsed = (attempt.endTime || performance.now()) - attempt.startTime;
    const isMeasurable = attempt.startTime && elapsed > MIN_TIME;
    const speed = isMeasurable ? attempt.typed.length / CHARACTERS_PER_WORD / (elapsed / 60000) : 0;
    return { accuracy, speed, mistakeCount };
}

/** Writes the advice given at the end of a text. */
function finalAdvice({ accuracy, speed }) {
    const target = formatPercent(TARGET_ACCURACY / 100);
    const isAccurate = accuracy >= TARGET_ACCURACY;
    const verdict = !isAccurate ? "slowDown" : speed >= TARGET_SPEED ? "passed" : "accurate";
    const missed = topCharacters(attempt.mistakes, 4).map((character) => (character === " " ? translate("trainer.space") : character));
    const review = missed.length ? translate("trainer.toReview", { letters: missed.join("  ") }) : "";
    return `${translate(`trainer.${verdict}`, { target })} ${review} ${translate("trainer.pressEnter")}`;
}

/** Shows the accuracy, the speed and a hint. */
function showStatus(hint) {
    const { accuracy, speed, mistakeCount } = measure();
    const numbers = [
        [formatPercent(accuracy / 100), translate("trainer.accuracy")],
        [formatNumber(speed), translate("trainer.wordsPerMinute")],
    ];
    if (course === "ergol") numbers.push([formatNumber(attempt.bepoReflexes), translateCount("trainer.bepoReflexes", attempt.bepoReflexes)]);

    const seemsWrongLayout = mistakeCount >= 6 && mistakeCount / attempt.keystrokes > 0.6;
    const wrongLayout = translate("trainer.wrongLayout", { layout: translate(`trainer.layouts.${shownLayout()}`) });
    const message = attempt.isFinished ? finalAdvice(measure()) : seemsWrongLayout ? wrongLayout : hint;
    const cells = numbers.map(([value, label]) => `<span><b>${value}</b>${label}</span>`).join("");
    byId("typing-status").innerHTML = `${cells}<span class="hint">${escapeHtml(message)}</span>`;
}

// ------------------------------------------------------------------------------------------------
// The drawing of the keyboard
// ------------------------------------------------------------------------------------------------

/** Returns the strokes of a character in this lesson. */
function lessonStrokes(character) {
    return lesson.onNumberPad ? NUMBER_PAD_STROKES[character] : strokesOf(shownLayout(), character);
}

/** Names a stroke: "AltGr + Shift + Q". */
function nameStroke([key, level]) {
    const names = translate("trainer.keys");
    const parts = [];
    if (level & LEVEL.ALTGR) parts.push(names.altgr);
    if (level & LEVEL.SHIFT) parts.push(names.shift);
    const label = lesson.onNumberPad ? LAYER_LABELS.numbers[language()][key] : LAYOUTS[shownLayout()].levels[key][LEVEL.PLAIN];
    parts.push(key === THUMB_KEYS.SPACE ? names.space : label.toUpperCase());
    return parts.join(" + ");
}

/** Describes how to type a character: keys, then finger. */
function describeStrokes(strokes) {
    const { finger, isRight } = KEYS[strokes.at(-1)[0]];
    const layer = lesson.onNumberPad ? `${translate("trainer.hold", { key: translate("trainer.keys.enter") })} + ` : "";
    const keys = strokes.map(nameStroke).join(` ${translate("trainer.then")} `);
    return `${layer}${keys}, ${translate("trainer.fingers")[Number(isRight)][finger]}`;
}

/** Lists the keys to press for a character, modifiers included. */
function keysToPress(strokes) {
    const keys = strokes.map(([key]) => key);
    if (strokes.some(([, level]) => level & LEVEL.SHIFT)) keys.push(THUMB_KEYS.SHIFT);
    if (strokes.some(([, level]) => level & LEVEL.ALTGR)) keys.push(THUMB_KEYS.ALTGR);
    return new Set(keys);
}

/** Tells which level the drawing shows: what AltGr or ★ gives when the next character needs it. */
function shownLevel(strokes) {
    const [first, ...others] = strokes;
    const needsStar = others.length && LAYOUTS[shownLayout()].levels[first[0]]?.[first[1]] === "★";
    if (needsStar) return LEVEL.STAR;
    return strokes.at(-1)[1] & LEVEL.ALTGR ? LEVEL.ALTGR : LEVEL.PLAIN;
}

/** Returns the label of a key, and the AltGr character to show in its corner. */
function labelsOf(key, level) {
    if (lesson.onNumberPad) return { label: LAYER_LABELS.numbers[language()][key] };
    const layout = shownLayout();
    const levels = LAYOUTS[layout].levels[key];
    const isSpace = key === THUMB_KEYS.SPACE;
    if (!levels || isSpace) return { label: BASE_LABELS[layout][language()][key] };
    if (level !== LEVEL.PLAIN) return { label: levels[level] || (levels[0] === "★" ? "★" : "") };
    return { label: isLetter(levels[0]) ? levels[0].toUpperCase() : levels[0], corner: levels[LEVEL.ALTGR] };
}

/** Draws the keyboard, with the keys of the next character if the user wants to see them. */
function drawNextKey() {
    const next = attempt.target[attempt.typed.length];
    const strokes = byId("show-key").checked && next !== undefined ? lessonStrokes(next) : undefined;
    const wanted = strokes ? keysToPress(strokes) : new Set();
    const learning = new Set([...(lesson.focus ?? "")].flatMap((character) => (lessonStrokes(character) ?? []).map(([key]) => key)));
    const level = strokes ? shownLevel(strokes) : LEVEL.PLAIN;

    drawKeyboard((key) => {
        if (lesson.onNumberPad && key === THUMB_KEYS.NUMBERS) return { role: "held", label: translate("gestures.hold") };
        const isCharacterKey = lesson.onNumberPad ? LAYER_LABELS.numbers[language()][key] : LAYOUTS[shownLayout()].levels[key];
        let role = isCharacterKey ? "letter" : "plain";
        if (KEYS[key].isHome) role = "home";
        if (learning.has(key)) role = "learning";
        if (wanted.has(key)) role = "wanted";
        return { role, ...labelsOf(key, level) };
    });
    showStatus(strokes ? describeStrokes(strokes) : "");
}

// ------------------------------------------------------------------------------------------------
// Typing
// ------------------------------------------------------------------------------------------------

/** Shows the text, with what was typed so far. */
function drawText() {
    const position = attempt.typed.length;
    byId("target-text").innerHTML = attempt.target
        .map((character, rank) => {
            const isRight = rank < position && isSameCharacter(attempt.typed[rank], character);
            const state = rank === position ? "next" : rank > position ? "later" : isRight ? "right" : "wrong";
            return `<span class="${state}">${escapeHtml(character)}</span>`;
        })
        .join("");
}

/** Counts the characters typed since the last time, mistakes included. */
function countNewCharacters(typed) {
    const end = Math.min(typed.length, attempt.target.length);
    for (let rank = attempt.typed.length; rank < end; rank++) {
        const expected = attempt.target[rank];
        attempt.keystrokes++;
        if (isSameCharacter(typed[rank], expected)) continue;
        attempt.mistakes[expected] = (attempt.mistakes[expected] ?? 0) + 1;
        if (course === "ergol" && isBepoReflex(typed[rank], expected)) attempt.bepoReflexes++;
    }
}

/** Saves the result once the whole text is typed. */
function finish() {
    attempt.isFinished = true;
    attempt.endTime = performance.now();
    const { accuracy, speed } = measure();
    addSession({ course, lesson: lesson.id, accuracy, speed, mistakes: attempt.mistakes });
    onFinished();
}

/** Reads the typing field after a change. */
function readField() {
    if (attempt.isFinished) return;
    const typed = [...byId("typing-field").value];
    if (!attempt.startTime && typed.length) attempt.startTime = performance.now();
    countNewCharacters(typed);
    attempt.typed = typed;
    if (typed.length >= attempt.target.length) finish();
    drawText();
    drawNextKey();
}

/** Starts another text. */
function restart() {
    const type = byId("exercise-type").value;
    attempt = newAttempt(makeExerciseText(type, lesson, byId("word-language").value, weakLetters(course)));
    emulator.reset();
    byId("typing-field").value = "";
    byId("word-language").hidden = !["words", "sentences"].includes(type);
    drawText();
    drawNextKey();
}

/** Starts another text and gets ready to type it. */
function restartAndFocus() {
    restart();
    focusTypingField();
}

/** Puts the cursor in the typing field, without moving the page. */
export function focusTypingField() {
    byId("typing-field").focus({ preventScroll: true });
}

/** Fills the list of exercises of the lesson. */
function fillExerciseTypes() {
    const options = lesson.exercises.map((type) => `<option value="${type}">${translate(`trainer.exercises.${type}`)}</option>`);
    byId("exercise-type").innerHTML = options.join("");
    byId("exercise-type").hidden = lesson.exercises.length < 2;
}

/**
 * Opens a lesson.
 *
 * @param {string} nextCourse   "bepo", "ergol" or "layers"
 * @param {object} nextLesson   a lesson of kind "typing"
 * @param {Function} whenFinished called each time a text is finished
 */
export function openTypingLesson(nextCourse, nextLesson, whenFinished) {
    course = nextCourse;
    lesson = nextLesson;
    onFinished = whenFinished;
    fillExerciseTypes();
    byId("word-language").value = lesson.wordLanguage ?? "mix";
    byId("exercise-layout").hidden = !lesson.choosesLayout;
    byId("emulate-option").hidden = course !== "ergol";
    restart();
}

/** Redraws the exercise after a change of language, without losing the text. */
export function redrawTypingExercise() {
    const type = byId("exercise-type").value;
    fillExerciseTypes();
    byId("exercise-type").value = type;
    drawNextKey();
}

/** Connects the fields and buttons. Call it once. */
export function setUpTypingExercise() {
    const field = byId("typing-field");
    field.addEventListener("input", (event) => {
        if (!event.isComposing) readField();
    });
    // Accents typed with a dead key arrive at the end of a composition.
    field.addEventListener("compositionend", () => setTimeout(readField));
    field.addEventListener("keydown", (event) => {
        if (event.key === "Enter") {
            event.preventDefault();
            if (attempt.isFinished) restart();
            return;
        }
        const character = byId("emulate").checked && course === "ergol" ? emulator.convert(event) : undefined;
        if (character === undefined) return;
        event.preventDefault();
        field.value += character;
        readField();
    });
    byId("another-text").addEventListener("click", restartAndFocus);
    byId("emulate").addEventListener("change", restartAndFocus);
    byId("show-key").addEventListener("change", drawNextKey);
    for (const id of ["exercise-type", "word-language", "exercise-layout"]) byId(id).addEventListener("change", restart);
}
