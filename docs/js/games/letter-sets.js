// SPDX-License-Identifier: GPL-2.0-or-later
// Which letters the games use, and the words made of them.
import { ALL_LETTERS, COURSES } from "../data/lessons.js";
import { CODE_TOKENS } from "../data/texts.js";
import { wordsContaining, wordsWith } from "../exercise-texts.js";
import { clamp, pick, unique } from "../helpers.js";
import { translate } from "../i18n.js";
import { weakLetters } from "../progress.js";
import { preferences } from "./preferences.js";

const MIN_WORDS = 14; // below this, words of other languages complete the list
const USEFUL_WORD_SHARE = 0.5; // share of words chosen for the letters to practice
const MIN_USEFUL_WORDS = 6;

/**
 * A set of letters offered to the player.
 *
 * @typedef {object} LetterSet
 * @property {string} name     what the player reads
 * @property {string} letters  letters allowed
 * @property {string} focus    letters learned last, that come more often
 * @property {boolean} isCode  signs of code instead of words
 */

/** Lists the sets of a layout. Ergo-L starts with its first lessons. @returns {LetterSet[]} */
export function letterSets(layout) {
    const steps = layout === "ergol" ? COURSES.ergol.filter((lesson) => lesson.focus) : [];
    const learned = steps.map(({ id, letters, focus }) => {
        const [title] = translate(`lessons.ergol.${id}`);
        const name = id === "home" ? translate("games.homeKeys") : translate("games.upTo", { lesson: title });
        return { name, letters, focus, isCode: false };
    });
    return [
        ...learned,
        { name: translate("games.allLetters"), letters: ALL_LETTERS, focus: "", isCode: false },
        { name: translate("games.codeSigns"), letters: ALL_LETTERS, focus: "", isCode: true },
    ];
}

/** Returns the set the player chose. */
export function chosenLetterSet() {
    const sets = letterSets(preferences.layout);
    return sets[clamp(preferences.letterSets[preferences.layout] ?? 0, 0, sets.length - 1)];
}

/** Returns the letters to practice: the latest ones, and those the player often misses. */
export function lettersToPractice() {
    return unique([...chosenLetterSet().focus, ...weakLetters(preferences.layout)]);
}

/** Gives words one after the other, with more of the letters to practice. */
export class WordSource {
    /**
     * @param {object} [options]
     * @param {number} [options.maxLength]
     * @param {(word: string) => boolean} [options.accepts] refuses the words a game can't use. Signs
     *        of code are then replaced with words.
     */
    constructor({ maxLength = 9, accepts } = {}) {
        const { letters, isCode } = chosenLetterSet();
        if (isCode && !accepts) {
            this.words = CODE_TOKENS;
            this.usefulWords = [];
            return;
        }
        const list = (language) =>
            wordsWith(letters, "", language).filter((word) => word.length >= 2 && word.length <= maxLength && (accepts?.(word) ?? true));
        const words = list(preferences.language);
        this.words = words.length >= MIN_WORDS ? words : list("mix");
        this.usefulWords = wordsContaining(this.words, lettersToPractice());
    }

    /** Returns a word at random. */
    next() {
        const isUseful = this.usefulWords.length >= MIN_USEFUL_WORDS && Math.random() < USEFUL_WORD_SHARE;
        return pick(isUseful ? this.usefulWords : this.words);
    }
}
