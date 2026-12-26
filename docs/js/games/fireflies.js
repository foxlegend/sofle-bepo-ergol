// SPDX-License-Identifier: GPL-2.0-or-later
// Fireflies: a light lands on a nameless key. Press it from memory.
import { KEYS } from "../data/keyboard.js";
import { clamp, pick, randomBetween, unique } from "../helpers.js";
import { translate } from "../i18n.js";
import { BUMPED_KEYS, isSameCharacter, LEVEL, strokesOf, THUMB_KEYS } from "../keymap.js";
import { addMessage, addRing, burst } from "./effects.js";
import { chosenLetterSet, lettersToPractice } from "./letter-sets.js";
import { startMusic } from "./music.js";
import { preferences } from "./preferences.js";
import { sounds } from "./sounds.js";
import { drawGlow, drawText, KEY_FONT, stage, traceRoundedRectangle } from "./stage.js";

const GAME_TIME = 60; // seconds
const MUSIC_TEMPO = 76;
const LANDING_TIMES = [5.5, 3.8, 2.6]; // seconds a firefly stays, by pace
const QUICK_SHARE = 0.45; // a firefly caught before this share of its time gives more; then its letter shows
const MOST_AT_ONCE = 3;
const STREAK_PER_EXTRA_FIREFLY = 8;
const PRACTICE_SHARE = 0.5;
const CODE_SIGNS = "()[]{}<>=+-*/&|!?;:_\"'#@$%`~^\\";
const LIGHT = "255,226,122";

// The keyboard is drawn with its halves side by side, in key widths.
const KEYBOARD_WIDTH = 15.6;
const RIGHT_HALF_X = 8.1;

/**
 * A light on a key.
 *
 * @typedef {object} Firefly
 * @property {string} character what to type
 * @property {number} key       where it lands
 * @property {number} level     Shift or AltGr, see LEVEL
 * @property {number} age       seconds since it appeared
 * @property {number} lifetime  seconds before it leaves
 * @property {number[]} from    where it comes from, in pixels from the key
 */

/** Lists the characters of the game that take a single key press. */
function availableCharacters() {
    const { letters, isCode } = chosenLetterSet();
    return unique([...(isCode ? CODE_SIGNS : letters)]).filter((character) => strokesOf(preferences.layout, character)?.length === 1);
}

export class Fireflies {
    static isForest = true;
    static hasCabin = false;

    /** @param {import("./score.js").Score} score */
    constructor(score) {
        this.score = score;
        this.timeLeft = GAME_TIME;
        this.characters = availableCharacters();
        this.toPractice = lettersToPractice().filter((character) => this.characters.includes(character));
        /** @type {Firefly[]} */
        this.fireflies = [];
        this.freed = []; // fireflies flying away
        this.markedKeys = new Map(); // key -> {character, timeLeft, isRight}
        this.reactionTimes = []; // seconds
        this.nextIn = 1.4;
        startMusic(MUSIC_TEMPO);
    }

    /** Tells whether the game is over. */
    get isOver() {
        return this.timeLeft <= 0;
    }

    // --- Fireflies --------------------------------------------------------------------------------

    /** Chooses what to ask next, different from what is asked now. */
    chooseCharacter() {
        const asked = [this.lastCharacter, ...this.fireflies.map(({ character }) => character)];
        let character;
        for (let i = 0; i < 20; i++) {
            const isPractice = this.toPractice.length && Math.random() < PRACTICE_SHARE;
            character = pick(isPractice ? this.toPractice : this.characters);
            if (!asked.includes(character)) break;
        }
        this.lastCharacter = character;
        return character;
    }

    /** Sends a firefly to a key. They stay for less and less time. */
    addFirefly() {
        const character = this.chooseCharacter();
        const [[key, level]] = strokesOf(preferences.layout, character);
        const timePlayed = 1 - this.timeLeft / GAME_TIME;
        const lifetime = LANDING_TIMES[preferences.pace] * (1 - 0.25 * timePlayed);
        const from = [randomBetween(-80, 80), randomBetween(-240, -120)];
        this.fireflies.push({ character, key, level, age: 0, lifetime, from });
        this.nextIn = 0.28;
    }

    /** Moves everything forward by `elapsed` seconds. */
    update(elapsed) {
        this.timeLeft -= elapsed;
        this.nextIn -= elapsed;
        const wanted = Math.min(MOST_AT_ONCE, 1 + Math.floor(this.score.streak / STREAK_PER_EXTRA_FIREFLY));
        if (this.fireflies.length < wanted && this.nextIn <= 0) this.addFirefly();
        for (const firefly of this.fireflies) firefly.age += elapsed;
        for (const firefly of this.fireflies.filter(({ age, lifetime }) => age > lifetime)) this.lose(firefly);
        this.updateMarkedKeys(elapsed);
        this.updateFreed(elapsed);
    }

    /** Lets the marks left on the keys fade. */
    updateMarkedKeys(elapsed) {
        for (const [key, mark] of this.markedKeys) {
            mark.timeLeft -= elapsed;
            if (mark.timeLeft <= 0) this.markedKeys.delete(key);
        }
    }

    /** Moves the fireflies that left the keys. The caught ones stay in the sky. */
    updateFreed(elapsed) {
        for (const firefly of this.freed) {
            firefly.age += elapsed;
            const isRising = firefly.y > stage.height * 0.1;
            if (isRising) firefly.y -= elapsed * (firefly.isLost ? 26 : 95);
            firefly.x += Math.sin(firefly.age * 2.4 + firefly.phase) * 34 * elapsed;
        }
        this.freed = this.freed.filter(({ isLost, age }) => !isLost || age < 2.4).slice(-90);
    }

    /** Removes a firefly from its key, and lets it fly away. */
    free(firefly, isLost) {
        const { centerX: x, centerY: y } = this.keyPlace(firefly.key);
        this.fireflies = this.fireflies.filter((other) => other !== firefly);
        this.freed.push({ x, y, age: 0, isLost, phase: randomBetween(0, 6) });
    }

    /** The player was too slow. */
    lose(firefly) {
        this.score.countWrong(firefly.character, "");
        this.free(firefly, true);
    }

    // --- Typing -----------------------------------------------------------------------------------

    /** Handles a typed character. */
    type(character) {
        if (character === " ") return;
        const caught = this.fireflies.find((firefly) => isSameCharacter(character, firefly.character));
        if (caught) this.catch(caught);
        else if (this.fireflies.length) this.miss(this.fireflies[0], character);
    }

    /** The right key. */
    catch(firefly) {
        const isQuick = firefly.age < firefly.lifetime * QUICK_SHARE;
        this.score.countRight();
        this.score.extendStreak();
        this.reactionTimes.push(firefly.age);
        const points = this.score.addPoints(isQuick ? 100 : 50);
        const { centerX, centerY, unit } = this.keyPlace(firefly.key);
        this.markedKeys.set(firefly.key, { character: firefly.character, timeLeft: 0.5, isRight: true });
        sounds.bell(this.score.streak);
        burst(centerX, centerY, 18, LIGHT, 150, 0.8);
        addRing(centerX, centerY, unit * 1.5, LIGHT);
        addMessage(`+${points}${isQuick ? ` ${translate("games.quick")}` : ""}`, centerX, centerY - unit, "#ffeeb0", 20);
        this.free(firefly, false);
    }

    /** The wrong key: shows its letter, and helps to find the right one. */
    miss(expected, character) {
        const isReflex = this.score.countWrong(expected.character, character);
        expected.age = Math.max(expected.age, expected.lifetime * QUICK_SHARE);
        const strokes = strokesOf(preferences.layout, character);
        if (strokes?.length === 1) this.markedKeys.set(strokes[0][0], { character, timeLeft: 1.1, isRight: false });
        sounds.mistake();
        if (isReflex) {
            const { centerX, y, unit } = this.keyPlace(expected.key);
            addMessage(translate("games.bepoReflex"), centerX, y - unit * 0.6, "#ffc6e6", 18);
        }
    }

    /** Nothing to cancel in this game. */
    cancel() {}

    // --- Drawing ----------------------------------------------------------------------------------

    /** Returns the place of a key on the stage, in pixels. */
    keyPlace(key) {
        const unit = Math.min((stage.width * 0.97) / KEYBOARD_WIDTH, (stage.height * 0.64) / 5.9, 62);
        const { x: column, y: row, height, isRight } = KEYS[key];
        const x = stage.width / 2 + unit * (column + (isRight ? RIGHT_HALF_X : 0) - 7.55);
        const y = stage.height * 0.97 + unit * (row - 5.75);
        return { x, y, unit, height: height * unit, centerX: x + unit / 2, centerY: y + (height * unit) / 2 };
    }

    /** Lists the modifiers to hold for the fireflies on the keyboard. */
    heldModifiers() {
        const levels = this.fireflies.map(({ level }) => level);
        const held = new Map();
        if (levels.some((level) => level & LEVEL.ALTGR)) held.set(THUMB_KEYS.ALTGR, translate("trainer.keys.altgr"));
        if (levels.some((level) => level & LEVEL.SHIFT)) held.set(THUMB_KEYS.SHIFT, translate("trainer.keys.shift"));
        return held;
    }

    /** Draws a key. It only has a name when it was just pressed, or must be held. */
    drawKey(key, modifiers) {
        const { context } = stage;
        const { x, y, unit, height, centerX, centerY } = this.keyPlace(key);
        const mark = this.markedKeys.get(key);
        const modifier = modifiers.get(key);
        const restColor = KEYS[key].isHome ? "#1c5a4aee" : "#0f3a31e6";
        const markColor = mark?.isRight ? "#ffe27a" : "#8c3152";
        context.fillStyle = mark ? markColor : modifier ? "#ff86cb" : restColor;
        context.strokeStyle = "#7fd3c355";
        context.lineWidth = 1.5;
        traceRoundedRectangle(x + 2, y + 2, unit - 4, height - 4, unit * 0.16);
        context.fill();
        context.stroke();
        if (BUMPED_KEYS.includes(key)) {
            context.fillStyle = "#eafff8aa";
            context.fillRect(x + unit * 0.32, y + height - 9, unit * 0.36, 2.5);
        }
        const style = { weight: 600, font: KEY_FONT };
        if (mark) drawText(mark.character.toUpperCase(), centerX, centerY + 1, { ...style, size: unit * 0.46, color: mark.isRight ? "#2b2300" : "#fff" });
        else if (modifier) drawText(modifier, centerX, centerY + 1, { ...style, size: unit * 0.24, color: "#33001f" });
    }

    /** Draws a firefly on its key. Its letter appears when the player hesitates. */
    drawFirefly({ key, character, age, lifetime, from }, time) {
        const { context } = stage;
        const { centerX, centerY, unit } = this.keyPlace(key);
        const landing = clamp(1 - age * 4, 0, 1) ** 2;
        const [x, y] = [centerX + from[0] * landing, centerY + from[1] * landing];
        const remaining = 1 - age / lifetime;
        const hint = clamp((age / lifetime - QUICK_SHARE) * 6, 0, 1);
        drawGlow(x, y, unit * 1.35 * (0.8 + 0.2 * Math.sin(time * 9)), LIGHT, 0.35 + 0.65 * Math.min(1, remaining * 2));
        context.fillStyle = "#fff6cf";
        context.beginPath();
        context.arc(x, y, unit * (0.14 + hint * 0.2), 0, 2 * Math.PI);
        context.fill();
        const style = { size: unit * 0.42, weight: 600, font: KEY_FONT, color: "#2b2300", opacity: hint };
        if (hint > 0) drawText(character.toUpperCase(), x, y + 1, style);
    }

    /** Draws the fireflies that left the keys. */
    drawFreed(time) {
        for (const { x, y, age, isLost, phase } of this.freed) {
            const opacity = isLost ? Math.max(0, 0.5 - age * 0.2) : 0.55 + 0.35 * Math.sin(time * 2.2 + phase * 3);
            drawGlow(x, y, 13 + 5 * Math.sin(time * 3 + phase), LIGHT, opacity);
        }
    }

    /** Draws the game. */
    draw(time) {
        this.drawFreed(time);
        const modifiers = this.heldModifiers();
        KEYS.forEach(({ isEncoder }, key) => {
            if (!isEncoder) this.drawKey(key, modifiers);
        });
        for (const firefly of this.fireflies) this.drawFirefly(firefly, time);
        const seconds = translate("games.seconds", { count: Math.max(0, Math.ceil(this.timeLeft)) });
        drawText(seconds, stage.width - 18, 28, { size: 26, align: "right" });
        const isStarting = this.timeLeft > GAME_TIME - 2;
        if (isStarting) drawText(translate("games.firefliesHint"), stage.width / 2, stage.height * 0.2, { size: Math.min(30, stage.width / 24) });
    }

    /** Returns the result of its own that this game shows at the end, as [label, value]. */
    ownResult() {
        const total = this.reactionTimes.reduce((sum, time) => sum + time, 0);
        const average = this.reactionTimes.length ? total / this.reactionTimes.length : 0;
        return [translate("games.averageTime"), translate("games.seconds", { count: average.toFixed(1) })];
    }
}
