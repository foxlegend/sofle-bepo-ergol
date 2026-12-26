// SPDX-License-Identifier: GPL-2.0-or-later
// The score of a game in progress, and the mistakes made during it.
import { isBepoReflex } from "../keymap.js";
import { lowerMusicLevel, setMusicLevel } from "./music.js";
import { preferences } from "./preferences.js";

const STREAK_STEP = 5; // the music and the multiplier grow every five successes
const MAX_MULTIPLIER = 8;

/** Counts points, streaks and mistakes. */
export class Score {
    points = 0;
    streak = 0;
    bestStreak = 0;
    keystrokes = 0;
    rightKeystrokes = 0;
    bepoReflexes = 0;
    /** {expected character: number of mistakes}. Halves count a character that was only delayed. */
    mistakes = {};

    /** Returns by how much the points are multiplied. */
    get multiplier() {
        return Math.min(MAX_MULTIPLIER, 1 + Math.floor(this.streak / STREAK_STEP));
    }

    /** Returns the share of right keystrokes, in percent. */
    get accuracy() {
        return this.keystrokes ? (100 * this.rightKeystrokes) / this.keystrokes : 0;
    }

    /** Counts a right character. */
    countRight() {
        this.keystrokes++;
        this.rightKeystrokes++;
    }

    /**
     * Counts a wrong character, and ends the streak.
     *
     * @returns {boolean} true if the mistake is a reflex from bépo
     */
    countWrong(expected, typed) {
        this.keystrokes++;
        this.addMistake(expected, 1);
        this.breakStreak();
        return this.countReflex(expected, typed);
    }

    /** Counts a mistake if it is a reflex from bépo, and tells whether it is one. */
    countReflex(expected, typed) {
        const isReflex = preferences.layout === "ergol" && isBepoReflex(typed, expected);
        if (isReflex) this.bepoReflexes++;
        return isReflex;
    }

    /** Remembers a character to review. */
    addMistake(character, weight) {
        this.mistakes[character] = (this.mistakes[character] ?? 0) + weight;
    }

    /** Extends the streak. More instruments join the music. */
    extendStreak(by = 1) {
        this.streak += by;
        this.bestStreak = Math.max(this.bestStreak, this.streak);
        if (this.streak % STREAK_STEP === 0) setMusicLevel(this.streak / STREAK_STEP);
    }

    /** Ends the streak. An instrument leaves the music. */
    breakStreak() {
        this.streak = 0;
        lowerMusicLevel();
    }

    /** Adds points, multiplied by the streak, and returns them. */
    addPoints(points) {
        const earned = Math.round(points * this.multiplier);
        this.points += earned;
        return earned;
    }

    /** Returns the characters missed at least once, with whole numbers. */
    roundedMistakes() {
        const real = Object.entries(this.mistakes).filter(([, count]) => count >= 1);
        return Object.fromEntries(real.map(([character, count]) => [character, Math.round(count)]));
    }
}
