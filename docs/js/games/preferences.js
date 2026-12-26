// SPDX-License-Identifier: GPL-2.0-or-later
// What the player chose, kept from one visit to the next.
import { readStored, writeStored } from "../storage.js";

const STORAGE_KEY = "sofle-games";

/** The choices of the player. Change them, then call savePreferences(). */
export const preferences = {
    game: "meteors", // "meteors", "rhythm" or "fireflies"
    layout: "bepo", // "bepo" or "ergol"
    letterSets: {}, // {layout: rank of the chosen set in letter-sets.js}
    language: "mix", // language of the words
    pace: 0, // 0 calm, 1 normal, 2 fast
    musicVolume: 60, // percent
    effectsVolume: 80, // percent
    soundOffset: 0, // ms: delay of the headphones, for the rhythm game
    emulatesErgol: false, // the player trains without the Sofle
    day: "", // last day of play, to advise a break
    secondsPlayed: 0, // during that day
    ...readStored(STORAGE_KEY, {}),
};

/** Writes the choices to the browser's storage. */
export function savePreferences() {
    writeStored(STORAGE_KEY, preferences);
}

/** Adds time to the count of the day, and returns the total in seconds. */
export function addPlayingTime(seconds) {
    const today = new Date().toISOString().slice(0, 10);
    if (preferences.day !== today) Object.assign(preferences, { day: today, secondsPlayed: 0 });
    preferences.secondsPlayed += seconds;
    savePreferences();
    return preferences.secondsPlayed;
}
