// SPDX-License-Identifier: GPL-2.0-or-later
// Makes the text of the exercises, and chooses words for the games.
import { CODE_LINES, NUMBER_PAD_TOKENS, NUMBERS, OTHER_SIGNS, PAIRS, SENTENCES } from "./data/texts.js";
import { WORDS } from "./data/words.js";
import { pick, unique } from "./helpers.js";

const MIN_WORDS = 10; // below this, words of other languages complete the list
const TEXT_LENGTH = { words: 130, sequences: 110, tokens: 90 }; // characters
const MOST_COMMON_SEQUENCES = 26;
const WEAK_LETTER_SHARE = 0.4; // share of words chosen for the letters the user misses
const MIN_WORDS_TO_CHOOSE = 5;

const TOKENS = { pairs: PAIRS, signs: OTHER_SIGNS, numbers: NUMBERS, numberPad: NUMBER_PAD_TOKENS };

/** Returns the words of a language, or all of them for "mix". */
function wordsOf(language) {
    return language === "mix" ? Object.values(WORDS).flat() : WORDS[language];
}

/**
 * Lists the words that only use some letters.
 *
 * @param {string} letters  letters allowed
 * @param {string} focus    letters being learned: each word has one at least. May be empty.
 * @param {string} language "mix", "fr", "en" or "dev"
 */
export function wordsWith(letters, focus, language) {
    const allowed = new Set(letters);
    const wanted = new Set(focus.replace("'", ""));
    const isUsable = (word) =>
        [...word].every((letter) => allowed.has(letter)) && (!wanted.size || [...word].some((letter) => wanted.has(letter)));
    const words = unique(wordsOf(language).filter(isUsable));
    return words.length >= MIN_WORDS || language === "mix" ? words : unique([...words, ...wordsOf("mix").filter(isUsable)]);
}

/** Lists the words that contain one of the letters. */
export function wordsContaining(words, letters) {
    return words.filter((word) => letters.some((letter) => word.includes(letter)));
}

/** Makes a text of random words, with more of the letters the user misses. */
function makeWords(lesson, language, weakLetters) {
    const words = wordsWith(lesson.letters, lesson.focus ?? "", language);
    const useful = wordsContaining(words, weakLetters);
    const chosen = [];
    while (chosen.join(" ").length < TEXT_LENGTH.words) {
        const list = useful.length >= MIN_WORDS_TO_CHOOSE && Math.random() < WEAK_LETTER_SHARE ? useful : words;
        const word = pick(list);
        if (word !== chosen.at(-1) || words.length < 3) chosen.push(word);
    }
    return chosen.join(" ");
}

/** Makes a text of the letter pairs that come most often in the words of the lesson. */
function makeSequences(lesson) {
    const counts = {};
    for (const word of wordsWith(lesson.letters, lesson.focus, "mix")) {
        for (let start = 0; start < word.length - 1; start++) {
            const pair = word.slice(start, start + 2);
            if ([...pair].some((letter) => lesson.focus.includes(letter))) counts[pair] = (counts[pair] ?? 0) + 1;
        }
    }
    const sorted = Object.keys(counts).sort((a, b) => counts[b] - counts[a]);
    const common = sorted.slice(0, MOST_COMMON_SEQUENCES);
    let text = "";
    while (text.length < TEXT_LENGTH.sequences) {
        const pair = pick(common);
        text += `${pair} ${pair} ${pick(common)} `;
    }
    return text.trim();
}

/** Picks two different lines and puts them together. */
function makeTwoLines(lines) {
    const first = pick(lines);
    return `${first} ${pick(lines.filter((line) => line !== first))}`;
}

/** Returns the sentences of a language. The vocabulary of code has none of its own. */
function sentencesOf(language) {
    return SENTENCES[language] ?? Object.values(SENTENCES).flat();
}

/** Makes a text of random signs or numbers. */
function makeTokens(tokens) {
    const chosen = [];
    while (chosen.join(" ").length < TEXT_LENGTH.tokens) chosen.push(pick(tokens));
    return chosen.join(" ");
}

/**
 * Makes the text of an exercise.
 *
 * @param {string} type          one of the keys of "trainer.exercises" in the locales
 * @param {object} lesson        a lesson of data/lessons.js
 * @param {string} language      language of the words
 * @param {string[]} weakLetters letters to bring back more often
 */
export function makeExerciseText(type, lesson, language, weakLetters) {
    if (type === "words") return makeWords(lesson, language, weakLetters);
    if (type === "sequences") return makeSequences(lesson);
    if (type === "sentences") return makeTwoLines(sentencesOf(language));
    if (type === "code") return makeTwoLines(CODE_LINES);
    return makeTokens(TOKENS[type]);
}
