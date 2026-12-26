// SPDX-License-Identifier: GPL-2.0-or-later
// The layers: make the gesture that is asked, or point at its key on the drawing.
import { KEYS, LAYER_LABELS, NAMED_KEYS } from "./data/keyboard.js";
import { GESTURES, SETTINGS_TO_LEARN } from "./data/lessons.js";
import { byId, escapeHtml, shuffle } from "./helpers.js";
import { formatNumber, formatPercent, language, translate, translateCount } from "./i18n.js";
import { THUMB_KEYS } from "./keymap.js";
import { drawKeyboard, onKeyPointed } from "./keyboard-view.js";
import { addSession } from "./progress.js";

const QUESTION_COUNT = 16;
const CORRECTION_TIME = 1100; // ms during which the right key is shown after a mistake
const IGNORED_KEYS = ["Shift", "Control", "Alt", "AltGraph", "Meta", "Tab", "CapsLock", "Dead"];

let lesson = null;
let onFinished = () => {};

/** The series of questions in progress. */
let series = null;

/** Tells whether the user points at keys, instead of making the gestures. */
function isQuiz() {
    return lesson.kind === "settings" || byId("gesture-mode").value === "quiz";
}

/** Returns the name of a question, and the keys that answer it: the main one first. */
function describeQuestion(id) {
    if (lesson.kind === "settings") return { name: translate("gestures.settings")[id], keys: [NAMED_KEYS.settings[id]] };
    return { name: gestureName(id), keys: GESTURES[id] };
}

/** Returns the name of a gesture. Function keys have no other name than themselves. */
function gestureName(id) {
    return translate("gestures.names")[id] ?? id;
}

/** Returns the thumb keys to hold for this lesson. */
function heldKeys() {
    return lesson.kind === "settings" ? [THUMB_KEYS.NAVIGATION, THUMB_KEYS.ALTGR] : [THUMB_KEYS.NAVIGATION];
}

/** Draws questions at random, never the same twice in a row. */
function drawQuestions() {
    const choices = lesson.kind === "settings" ? SETTINGS_TO_LEARN : lesson.gestures;
    const questions = [];
    while (questions.length < QUESTION_COUNT) {
        const round = shuffle(choices);
        if (round[0] === questions.at(-1)) round.push(round.shift());
        questions.push(...round);
    }
    return questions.slice(0, QUESTION_COUNT);
}

/** Tells what to draw on a key. */
function faceOf(key, { answer, mistake }) {
    const label = lesson.kind === "settings" ? "" : LAYER_LABELS.navigation[language()][key];
    if (heldKeys().includes(key)) return { role: "held", label: translate("gestures.hold") };
    if (answer.includes(key)) return { role: "wanted", label: isQuiz() ? translate("gestures.here") : label };
    if (key === mistake) return { role: "mistake" };
    return { role: KEYS[key].isHome ? "home" : "letter", label: isQuiz() ? "" : label };
}

/**
 * Shows the question and the keyboard.
 *
 * @param {object} [options]
 * @param {boolean} [options.showAnswer] shows the right key even if the user chose not to see it
 * @param {number} [options.mistake]     key pressed by mistake
 */
function show({ showAnswer = false, mistake } = {}) {
    const { name, keys } = series.isFinished ? { name: translate("gestures.finished"), keys: [] } : describeQuestion(series.questions[series.rank]);
    byId("gesture-name").textContent = name;
    byId("gesture-message").textContent = series.message;

    const number = series.isFinished ? QUESTION_COUNT : series.rank + 1;
    const progress = `<span><b>${number}</b>${translate("gestures.progress", { total: QUESTION_COUNT })}</span>`;
    const mistakes = `<span><b>${series.mistakes}</b>${escapeHtml(translateCount("gestures.errors", series.mistakes))}</span>`;
    byId("gesture-status").innerHTML = progress + mistakes;

    const isAnswerShown = showAnswer || (!isQuiz() && byId("show-gesture").checked);
    drawKeyboard((key) => faceOf(key, { answer: isAnswerShown ? keys : [], mistake }), isQuiz() && !series.isFinished);
}

/** Starts a series. */
function restart() {
    const message = translate(isQuiz() ? "gestures.pointKey" : "gestures.clickHere");
    series = { questions: drawQuestions(), rank: 0, mistakes: 0, startTime: 0, message, isFinished: false, isPaused: false };
    byId("gesture-mode").hidden = lesson.kind === "settings";
    byId("show-gesture-option").hidden = isQuiz();
    show();
}

/** Ends the series and saves the result. */
function finish() {
    const minutes = Math.max((performance.now() - series.startTime) / 60000, 0.001);
    const accuracy = QUESTION_COUNT / (QUESTION_COUNT + series.mistakes);
    const speed = (QUESTION_COUNT - 1) / minutes; // the clock starts with the first answer
    series.isFinished = true;
    series.message = translate("gestures.result", { accuracy: formatPercent(accuracy), speed: formatNumber(speed) });
    const isEasierVariant = isQuiz() && lesson.kind === "gestures"; // pointing does not prove the gesture is learned
    addSession({ course: "layers", lesson: isEasierVariant ? `${lesson.id}-quiz` : lesson.id, accuracy: accuracy * 100, speed, mistakes: {} });
    onFinished();
}

/** Moves on after a right answer. */
function acceptAnswer() {
    series.startTime ||= performance.now();
    series.message = translate("gestures.right");
    series.rank++;
    if (series.rank >= QUESTION_COUNT) finish();
    show();
}

/** Shows the right key after a mistake. When pointing, the drawing stays still for a moment. */
function refuseAnswer(message, mistake) {
    series.startTime ||= performance.now();
    series.mistakes++;
    series.message = message;
    show({ showAnswer: true, mistake });
    if (mistake === undefined) return;

    const refused = series;
    refused.isPaused = true;
    setTimeout(() => {
        refused.isPaused = false;
        if (series === refused && !byId("gesture-exercise").hidden) show();
    }, CORRECTION_TIME);
}

/** Names what the browser received, in the same way as GESTURES. */
function identifyGesture(event) {
    const modifiers = (event.ctrlKey ? "Ctrl+" : "") + (event.shiftKey ? "Shift+" : "");
    return modifiers + (event.key.length === 1 ? event.key.toLowerCase() : event.key);
}

/** Checks a gesture made on the keyboard. */
function checkGesture(event) {
    if (IGNORED_KEYS.includes(event.key)) return;
    if (series.isFinished) {
        if (event.key !== "Enter") return;
        event.preventDefault();
        restart();
        return;
    }
    if (isQuiz()) return;
    event.preventDefault();
    if (event.repeat) return;

    const gesture = identifyGesture(event);
    if (gesture === series.questions[series.rank]) {
        acceptAnswer();
    } else if (gesture in GESTURES) {
        refuseAnswer(translate("gestures.youDid", { gesture: gestureName(gesture) }));
    } else {
        refuseAnswer(translate("gestures.notTheLayer"));
    }
}

/** Checks the key the user points at. */
function checkPointedKey(key) {
    if (byId("gesture-exercise").hidden || !isQuiz() || series.isFinished || series.isPaused) return;
    const [mainKey, ...others] = describeQuestion(series.questions[series.rank]).keys;
    if (heldKeys().includes(key) || others.includes(key)) return; // right, but not enough
    if (key === mainKey) {
        acceptAnswer();
    } else {
        refuseAnswer(translate("gestures.itIsHere"), key);
    }
}

/**
 * Opens a lesson.
 *
 * @param {object} nextLesson     a lesson of kind "gestures" or "settings"
 * @param {Function} whenFinished called each time a series is finished
 */
export function openGestureLesson(nextLesson, whenFinished) {
    lesson = nextLesson;
    onFinished = whenFinished;
    restart();
}

/** Puts the keyboard focus on the exercise, without moving the page. */
export function focusGestureZone() {
    byId("gesture-zone").focus({ preventScroll: true });
}

/** Connects the exercise. Call it once. */
export function setUpGestureExercise() {
    byId("gesture-zone").addEventListener("keydown", checkGesture);
    byId("gesture-zone").addEventListener("click", () => {
        if (series.isFinished) {
            restart();
        } else if (!isQuiz()) {
            byId("gesture-message").textContent = translate("gestures.holdBackspace");
        }
    });
    onKeyPointed(checkPointedKey);
    byId("gesture-mode").addEventListener("change", restart);
    byId("show-gesture").addEventListener("change", () => show());
}
