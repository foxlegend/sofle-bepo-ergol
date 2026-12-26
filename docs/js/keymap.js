// SPDX-License-Identifier: GPL-2.0-or-later
// Questions about the keymap: where characters are, and what typing mistakes mean.
//
// A key is its rank in QMK's LAYOUT macro. A layout is "bepo" or "ergol".
import { BROWSER_CODES, KEYS, LAYOUTS, NAMED_KEYS } from "./data/keyboard.js";

/** Levels of a key. Same values as `enum key_level` in the firmware. */
export const LEVEL = { PLAIN: 0, SHIFT: 1, ALTGR: 2, STAR: 4 };

/** The thumb keys that change what the others do. */
export const THUMB_KEYS = {
    SHIFT: NAMED_KEYS.bepo.THUMB_SHIFT,
    NAVIGATION: NAMED_KEYS.bepo.THUMB_BACKSPACE,
    SPACE: NAMED_KEYS.bepo.KC_SPC,
    ALTGR: NAMED_KEYS.bepo.KC_RALT,
    NUMBERS: NAMED_KEYS.bepo.THUMB_ENTER,
};

/** The two keys that carry a small bar, for the indexes to find their place. */
export const BUMPED_KEYS = [NAMED_KEYS.bepo.LEFT_INDEX, NAMED_KEYS.bepo.RIGHT_INDEX];

/** The number pad as a layout of its own: character -> stroke. */
export const NUMBER_PAD_STROKES = Object.fromEntries(
    Object.entries(NAMED_KEYS.numbers)
        .map(([name, key]) => [name === "FIX_EURO" ? "€" : name.match(/^FIXED\('(.)'\)$/)?.[1], [[key, LEVEL.PLAIN]]])
        .filter(([character]) => character),
);

/** Returns the strokes that type a character, as a list of [key, level], or undefined. */
export function strokesOf(layout, character) {
    const strokes = LAYOUTS[layout].strokes;
    return strokes[character] ?? (character === "’" ? strokes["'"] : undefined);
}

/** Returns the finger that types a character alone, from 0 (left little finger) to 7, or -1. */
export function laneOf(layout, character) {
    const strokes = strokesOf(layout, character);
    if (strokes?.length !== 1 || strokes[0][1] !== LEVEL.PLAIN) return -1;
    const { finger, isRight } = KEYS[strokes[0][0]];
    if (finger > 3) return -1;
    return isRight ? 7 - finger : finger;
}

/** Tells whether what was typed counts as the expected character. */
export function isSameCharacter(typed, expected) {
    return typed === expected || (typed === "’" && expected === "'") || (/\s/.test(typed) && expected === " ");
}

/**
 * Tells whether a mistake made in Ergo-L comes from bépo: the finger went where bépo has the
 * expected character.
 */
export function isBepoReflex(typed, expected) {
    const strokes = strokesOf("bepo", expected);
    if (strokes?.length !== 1) return false;
    const [key, level] = strokes[0];
    return LAYOUTS.ergol.levels[key]?.[level] === typed;
}

/** Tells whether the page is open on a Mac, where shortcuts are different. */
export const IS_MAC = /Mac/.test(globalThis.navigator?.platform ?? "");

/** What Command + an arrow means on a Mac. */
const COMMAND_JUMPS = { ArrowLeft: "Home", ArrowRight: "End" };

/** Names what the browser received in the same way as GESTURES, that is, like a PC. */
export function identifyGesture(event, onMac = IS_MAC) {
    const jump = onMac && event.metaKey ? COMMAND_JUMPS[event.key] : undefined;
    const key = jump ?? (event.key.length === 1 ? event.key.toLowerCase() : event.key);
    const actsAsCtrl = event.ctrlKey || (onMac && (event.metaKey || event.altKey));
    return (actsAsCtrl && !jump ? "Ctrl+" : "") + (event.shiftKey ? "Shift+" : "") + key;
}

/**
 * Turns any plain keyboard into an Ergo-L one, for people who train without the Sofle. It
 * remembers ★ between two keys.
 */
export class ErgolEmulator {
    #starPending = false;

    /**
     * Converts a keydown event.
     *
     * @returns the character to type, "" when there is nothing to type yet, or undefined when the
     * event should be left to the browser
     */
    convert(event, onMac = IS_MAC) {
        const isOption = onMac && event.altKey && !event.metaKey && !event.ctrlKey;
        const altgr = event.getModifierState("AltGraph") || (event.ctrlKey && event.altKey) || isOption;
        const isShortcut = (event.ctrlKey || event.metaKey || event.altKey) && !altgr;
        const key = BROWSER_CODES[event.code];
        if (isShortcut || key === undefined) return undefined;

        const afterStar = this.#starPending && !altgr;
        this.#starPending = false;
        if (event.code === "Space") return afterStar ? "'" : " ";

        const level = (afterStar ? LEVEL.STAR : altgr ? LEVEL.ALTGR : LEVEL.PLAIN) + (event.shiftKey ? LEVEL.SHIFT : 0);
        const character = LAYOUTS.ergol.levels[key][level];
        if (character === "★") this.#starPending = true;
        return LAYOUTS.ergol.deadLevels[key].includes(level) ? "" : character;
    }

    /** Forgets a pending ★. */
    reset() {
        this.#starPending = false;
    }
}
