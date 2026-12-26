// SPDX-License-Identifier: GPL-2.0-or-later
// What the user achieved so far: finished exercises and best scores.
import { isLetter, topCharacters } from "./helpers.js";
import { readStored, writeStored } from "./storage.js";

const STORAGE_KEY = "sofle-progress";
const SESSIONS_KEPT = 400;
const RECENT_SESSIONS = 15;
const SESSIONS_TO_MASTER = 2;
const SPEED_TO_MASTER = 20; // words or gestures per minute
const ACCURACY_TO_MASTER = { bepo: 97, ergol: 97, layers: 90 }; // percent

/**
 * A finished exercise or game.
 *
 * @typedef {object} Session
 * @property {number} time      when it ended, in ms since 1970
 * @property {string} course    "bepo", "ergol" or "layers"
 * @property {string} lesson    identifier of the lesson or of the game
 * @property {number} accuracy  percent
 * @property {number} speed     words or gestures per minute
 * @property {object} mistakes  {expected character: number of mistakes}
 */

const saved = readStored(STORAGE_KEY, {});

/** @type {Session[]} */
const sessions = saved.sessions ?? [];

/** Best score of each game: {identifier: points}. */
const records = saved.records ?? {};

/** Writes everything to the browser's storage. */
function save() {
    writeStored(STORAGE_KEY, { sessions: sessions.slice(-SESSIONS_KEPT), records });
}

/** Adds a finished exercise. The time is filled in. */
export function addSession(session) {
    sessions.push({ time: Date.now(), ...session });
    save();
}

/** Tells whether a lesson went well enough, several times in a row. */
export function isMastered(course, lesson) {
    const latest = sessions.filter((session) => session.course === course && session.lesson === lesson).slice(-SESSIONS_TO_MASTER);
    const isGood = ({ accuracy, speed }) => accuracy >= ACCURACY_TO_MASTER[course] && speed >= SPEED_TO_MASTER;
    return latest.length === SESSIONS_TO_MASTER && latest.every(isGood);
}

/** Returns the letters the user misses most in a course: they come back more often. */
export function weakLetters(course) {
    const totals = {};
    for (const { mistakes } of sessions.filter((session) => session.course === course).slice(-RECENT_SESSIONS)) {
        for (const [character, count] of Object.entries(mistakes)) {
            if (isLetter(character)) totals[character] = (totals[character] ?? 0) + count;
        }
    }
    return topCharacters(totals, 4);
}

/** Returns the best score of a game, or 0. */
export function bestScore(game) {
    return records[game] ?? 0;
}

/** Saves a score. Returns true if it is a new record. */
export function submitScore(game, score) {
    if (score <= bestScore(game)) return false;
    records[game] = score;
    save();
    return true;
}
