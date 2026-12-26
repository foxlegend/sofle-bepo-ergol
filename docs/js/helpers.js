// SPDX-License-Identifier: GPL-2.0-or-later
// Small functions used everywhere.

/** Returns the element with this id. */
export const byId = (id) => document.getElementById(id);

/** Makes a text safe to insert in HTML. */
export const escapeHtml = (text) => String(text).replace(/[&<>"']/g, (character) => `&#${character.charCodeAt(0)};`);

/** Keeps a number between two bounds. */
export const clamp = (value, low, high) => Math.max(low, Math.min(high, value));

/** Picks an item at random. */
export const pick = (items) => items[Math.floor(Math.random() * items.length)];

/** Picks a number at random between two bounds. */
export const randomBetween = (low, high) => low + Math.random() * (high - low);

/** Returns the items without the duplicates, in the same order. */
export const unique = (items) => [...new Set(items)];

/** Returns the items in a random order (Fisher-Yates). */
export function shuffle(items) {
    const shuffled = [...items];
    for (let last = shuffled.length - 1; last > 0; last--) {
        const other = Math.floor(Math.random() * (last + 1));
        [shuffled[last], shuffled[other]] = [shuffled[other], shuffled[last]];
    }
    return shuffled;
}

/** Tells whether a character is a letter, in any alphabet. */
export const isLetter = (character) => /\p{L}/u.test(character);

/** Returns the `count` characters with the highest numbers in a {character: number} object. */
export function topCharacters(counts, count) {
    const sorted = Object.entries(counts).sort(([, a], [, b]) => b - a);
    return sorted.slice(0, count).map(([character]) => character);
}
