// SPDX-License-Identifier: GPL-2.0-or-later
// The editing exercise: turn a text into another one without the mouse.
import { LAYER_LABELS } from "./data/keyboard.js";
import { EDITING_TASKS } from "./data/texts.js";
import { byId } from "./helpers.js";
import { language, translate, translateCount } from "./i18n.js";
import { THUMB_KEYS } from "./keymap.js";
import { drawKeyboard } from "./keyboard-view.js";

let task = 0; // rank in EDITING_TASKS
let startTime = 0; // 0 until the first key
let mouseWasUsed = false;

/** Shows a message under the texts. */
function showMessage(message) {
    byId("editing-status").innerHTML = `<span class="hint">${message}</span>`;
}

/** Returns the task in progress, as [with mistakes, corrected]. */
function currentTask() {
    return EDITING_TASKS[language()][task];
}

/** Draws the Navigation layer, with Backspace held. */
function drawNavigationLayer() {
    const labels = LAYER_LABELS.navigation[language()];
    drawKeyboard((key) => {
        if (key === THUMB_KEYS.NAVIGATION) return { role: "held", label: translate("gestures.hold") };
        return { role: labels[key] ? "home" : "plain", label: labels[key] };
    });
}

/** Shows the task from the start. */
export function openEditingLesson() {
    const [text, goal] = currentTask();
    byId("editing-field").value = text;
    byId("editing-goal").textContent = goal;
    startTime = 0;
    mouseWasUsed = false;
    showMessage(translate("editing.start"));
    drawNavigationLayer();
}

/** Shows the task again and puts the cursor in it. */
function restart() {
    openEditingLesson();
    byId("editing-field").focus();
}

/** Tells the time taken once the text is right. */
function checkResult() {
    if (byId("editing-field").value !== currentTask()[1]) return;
    const seconds = Math.round((performance.now() - startTime) / 1000);
    showMessage(`${translateCount("editing.done", seconds)}, ${translate(mouseWasUsed ? "editing.withMouse" : "editing.withoutMouse")}`);
}

/** Connects the field and the buttons. Call it once. */
export function setUpEditingExercise() {
    const field = byId("editing-field");
    field.addEventListener("keydown", () => {
        startTime ||= performance.now();
    });
    field.addEventListener("pointerdown", () => {
        if (startTime) mouseWasUsed = true; // the first click only places the cursor
    });
    field.addEventListener("input", checkResult);
    byId("restart-task").addEventListener("click", restart);
    byId("next-task").addEventListener("click", () => {
        task = (task + 1) % EDITING_TASKS[language()].length;
        restart();
    });
}
