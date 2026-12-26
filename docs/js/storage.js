// SPDX-License-Identifier: GPL-2.0-or-later
// Remembers small things in the browser. Nothing is ever sent anywhere.

/** Reads a value, or returns the fallback when there is none or when storage is blocked. */
export function readStored(key, fallback) {
    try {
        return JSON.parse(localStorage.getItem(key)) ?? fallback;
    } catch {
        return fallback;
    }
}

/** Saves a value. Private windows may refuse: the page then works without memory. */
export function writeStored(key, value) {
    try {
        localStorage.setItem(key, JSON.stringify(value));
    } catch {
        // Nothing to do: the value simply will not survive the visit.
    }
}
