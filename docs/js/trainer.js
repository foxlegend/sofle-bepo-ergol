// SPDX-License-Identifier: GPL-2.0-or-later
// The trainer: chooses the lesson, and opens the right kind of exercise.
import { COURSES } from "./data/lessons.js";
import { openEditingLesson, setUpEditingExercise } from "./editing-exercise.js";
import { focusGestureZone, openGestureLesson, setUpGestureExercise } from "./gesture-exercise.js";
import { byId } from "./helpers.js";
import { translate } from "./i18n.js";
import { isMastered } from "./progress.js";
import { focusTypingField, openTypingLesson, redrawTypingExercise, setUpTypingExercise } from "./typing-exercise.js";

/** Which part of the page each kind of lesson uses. */
const PANELS = { typing: "typing-exercise", editing: "editing-exercise", gestures: "gesture-exercise", settings: "gesture-exercise" };

let course = "bepo";
let lessonRank = 0;

/** Returns the rank of the first lesson that is not learned yet. Editing has no score: it is skipped. */
export function nextLessonRank(courseName) {
    const lessons = COURSES[courseName];
    const rank = lessons.findIndex((lesson) => lesson.kind !== "editing" && !isMastered(courseName, lesson.id));
    return rank < 0 ? lessons.length - 1 : rank;
}

/** Returns the lesson in progress. */
function currentLesson() {
    return COURSES[course][lessonRank];
}

/** Draws the list of lessons, with a mark on the learned ones. */
function drawLessonList() {
    byId("lesson-list").innerHTML = COURSES[course]
        .map((lesson, rank) => {
            const [title] = translate(`lessons.${course}.${lesson.id}`);
            const mastered = isMastered(course, lesson.id) ? "mastered" : "";
            return `<button data-rank="${rank}" aria-pressed="${rank === lessonRank}" class="${mastered}">${title}</button>`;
        })
        .join("");
}

/** Shows what the lesson is about. */
function drawAdvice() {
    byId("lesson-advice").innerHTML = translate(`lessons.${course}.${currentLesson().id}`)[1];
}

/** Scrolls the list so that the current lesson is in the middle. */
function centerCurrentLesson() {
    const list = byId("lesson-list");
    const button = list.children[lessonRank];
    list.scrollLeft = button.offsetLeft - (list.clientWidth - button.clientWidth) / 2;
}

/** Opens the lesson in progress. */
function openLesson() {
    const lesson = currentLesson();
    drawLessonList();
    drawAdvice();
    centerCurrentLesson();
    for (const panel of new Set(Object.values(PANELS))) byId(panel).hidden = panel !== PANELS[lesson.kind];
    if (lesson.kind === "typing") {
        openTypingLesson(course, lesson, drawLessonList);
    } else if (lesson.kind === "editing") {
        openEditingLesson();
    } else {
        openGestureLesson(lesson, drawLessonList);
    }
}

/** Opens a course at the first lesson that is not learned yet. */
export function openCourse(name) {
    course = name;
    lessonRank = nextLessonRank(name);
    openLesson();
}

/** Redraws everything after a change of language. */
export function redrawTrainer() {
    if (currentLesson().kind === "typing") {
        drawLessonList();
        drawAdvice();
        redrawTypingExercise();
    } else {
        openLesson();
    }
}

/** Connects the trainer. Call it once. */
export function setUpTrainer() {
    setUpTypingExercise();
    setUpEditingExercise();
    setUpGestureExercise();
    byId("lesson-list").addEventListener("click", (event) => {
        const button = event.target.closest("button");
        if (!button) return;
        lessonRank = Number(button.dataset.rank);
        openLesson();
        if (currentLesson().kind === "typing") focusTypingField();
        if (currentLesson().kind === "gestures") focusGestureZone();
    });
}
