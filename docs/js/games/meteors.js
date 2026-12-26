// SPDX-License-Identifier: GPL-2.0-or-later
// Meteors: words fall on a cabin, typing them destroys them. The pace follows the player.
import { clamp, isLetter, randomBetween } from "../helpers.js";
import { translate } from "../i18n.js";
import { isSameCharacter } from "../keymap.js";
import { cabinPlace } from "./backdrop.js";
import { addMessage, addRing, addTrailSpark, burst, shakeStage } from "./effects.js";
import { WordSource } from "./letter-sets.js";
import { startMusic } from "./music.js";
import { preferences } from "./preferences.js";
import { sounds } from "./sounds.js";
import { characterWidth, drawGlow, drawText, KEY_FONT, stage, traceRoundedRectangle } from "./stage.js";

const LIVES = 5;
const MUSIC_TEMPO = 84;
const STARTING_SPEEDS = [11, 21, 36]; // words per minute, by pace
const MAX_SPEED = 110;
const MAX_METEORS = 7;
const WAVES_PER_BOSS = 3;
const SLOW_TIME = 5; // seconds given by an ice meteor
const CHARACTERS_PER_WORD = 5; // usual convention, to convert speeds
const ACCENT = "#ff86cb";

/** Kinds of meteors: light around it ("red,green,blue"), then dark and light sides of the rock. */
const KINDS = {
    rock: { light: "255,157,92", dark: "#5a3b46", bright: "#93666a" },
    ice: { light: "95,230,255", dark: "#2b6f8c", bright: "#a6ecff" }, // slows time down
    gold: { light: "255,214,90", dark: "#a86b12", bright: "#ffd75e" }, // destroys everything
    boss: { light: "255,110,190", dark: "#5b1f4c", bright: "#c04c97" }, // three words at once
};
const CRATERS = [[-0.3, -0.15, 0.17], [0.28, 0.2, 0.12], [0.05, -0.42, 0.1]]; // x, y, radius

/**
 * A word that falls.
 *
 * @typedef {object} Meteor
 * @property {string} word
 * @property {number} typed     number of letters already typed
 * @property {string} kind      key of KINDS
 * @property {number} x         center, in pixels
 * @property {number} y
 * @property {number} fallSpeed pixels per second
 * @property {number} drift     sideways speed
 * @property {number} radius
 * @property {number} width     room taken by the word
 * @property {number} angle     radians
 * @property {number} spin      radians per second
 * @property {number[]} outline radius of each corner, as a share of `radius`
 * @property {number} jolt      1 right after a wrong letter, then fades
 */

export class Meteors {
    static isForest = false;
    static hasCabin = true;

    /** @param {import("./score.js").Score} score */
    constructor(score) {
        this.score = score;
        this.words = new WordSource();
        /** @type {Meteor[]} */
        this.meteors = [];
        /** @type {Meteor | null} */
        this.target = null;
        this.shots = [];
        this.lives = LIVES;
        this.speed = STARTING_SPEEDS[preferences.pace]; // words per minute asked from the player
        this.slowTime = 0; // seconds left
        this.shieldFlash = 0; // 1 right after an impact, then fades
        this.wave = 0;
        startMusic(MUSIC_TEMPO);
        this.startNextWave();
    }

    /** Tells whether the game is over. */
    get isOver() {
        return this.lives <= 0;
    }

    /** Tells whether typing is ignored: a wave is being announced. */
    get isWaiting() {
        return this.breakTime > 0.4;
    }

    /** Returns the height at which meteors hit the ground. */
    get groundY() {
        return stage.height * 0.84;
    }

    // --- Waves and meteors ------------------------------------------------------------------------

    /** Announces the next wave. */
    startNextWave() {
        this.wave++;
        const isFirst = this.wave === 1;
        if (!isFirst) {
            sounds.nextWave();
            this.speed *= 1.08;
        }
        this.meteorsToCome = 8 + this.wave * 2;
        this.breakTime = isFirst ? 1.8 : 3.4;
        this.announcement = isFirst ? translate("games.firstWave") : translate("games.nextWave", { wave: this.wave });
        this.nextMeteorIn = 0;
    }

    /** Chooses a word that starts with another letter than those on the screen, if possible. */
    chooseWord() {
        const initials = new Set(this.meteors.map(({ word }) => word[0]));
        let word = this.words.next();
        for (let i = 0; i < 25 && initials.has(word[0]); i++) word = this.words.next();
        return word;
    }

    /** Chooses the kind of the next meteor. The last one of some waves is a boss. */
    chooseKind() {
        const isBoss = this.wave % WAVES_PER_BOSS === 0 && this.meteorsToCome === 1;
        if (isBoss) return "boss";
        const isWarmingUp = this.wave === 1 && this.score.rightKeystrokes <= 40;
        const chance = Math.random();
        if (isWarmingUp || chance >= 0.12) return "rock";
        return chance < 0.05 ? "gold" : "ice";
    }

    /** Finds the place where the word has the most room. */
    choosePlace(width) {
        const recent = this.meteors.filter(({ y }) => y < stage.height * 0.45);
        const roomAt = (x) => Math.min(999, ...recent.map((other) => Math.abs(other.x - x) - (other.width + width) / 2));
        const candidates = Array.from({ length: 12 }, () => randomBetween(width / 2 + 10, stage.width - width / 2 - 10));
        return candidates.reduce((best, x) => (roomAt(x) > roomAt(best) ? x : best));
    }

    /** Sends a meteor. */
    addMeteor() {
        const kind = this.chooseKind();
        const isBoss = kind === "boss";
        const word = isBoss ? [this.chooseWord(), this.words.next(), this.words.next()].join(" ") : this.chooseWord();
        const charactersPerSecond = (this.speed * CHARACTERS_PER_WORD) / 60;
        const fallTime = clamp((word.length / charactersPerSecond) * (isBoss ? 2.4 : 4.6) + 4, 7, 30);
        const width = Math.max(60, word.length * 13 + 30);
        this.meteors.push({
            word,
            typed: 0,
            kind,
            x: this.choosePlace(width),
            y: -40,
            fallSpeed: (this.groundY + 40) / fallTime,
            drift: randomBetween(-14, 14),
            radius: isBoss ? 44 : 15 + word.length * 1.6,
            width,
            angle: randomBetween(0, 6),
            spin: randomBetween(-1, 1),
            outline: Array.from({ length: 9 }, () => randomBetween(0.8, 1.12)),
            jolt: 0,
        });
        this.meteorsToCome--;
        this.nextMeteorIn = ((word.length + 1.6) / charactersPerSecond) * 0.92;
    }

    /** Sends the meteors of the wave, then goes on to the next one. */
    updateWave(elapsed) {
        if (this.breakTime > 0) {
            this.breakTime -= elapsed;
            return;
        }
        const isSkyEmpty = this.meteors.length === 0;
        if (this.meteorsToCome === 0) {
            if (isSkyEmpty) this.startNextWave();
            return;
        }
        this.nextMeteorIn -= elapsed;
        if (isSkyEmpty) this.nextMeteorIn = Math.min(this.nextMeteorIn, 0.5); // a fast player does not wait
        if (this.nextMeteorIn <= 0 && this.meteors.length < MAX_METEORS) this.addMeteor();
    }

    /** Moves a meteor. */
    moveMeteor(meteor, elapsed) {
        const pace = this.slowTime > 0 ? 0.3 : 1;
        meteor.y += meteor.fallSpeed * elapsed * pace;
        meteor.x = clamp(meteor.x + meteor.drift * elapsed * pace * 0.4, meteor.width / 2, stage.width - meteor.width / 2);
        meteor.angle += meteor.spin * elapsed;
        meteor.jolt = Math.max(0, meteor.jolt - elapsed * 6);
        const { light } = KINDS[meteor.kind];
        const leavesSpark = Math.random() < elapsed * 22;
        if (leavesSpark) addTrailSpark(meteor.x + randomBetween(-0.5, 0.5) * meteor.radius, meteor.y - meteor.radius * 0.6, light);
    }

    /** Removes a meteor from the sky. */
    remove(meteor) {
        this.meteors = this.meteors.filter((other) => other !== meteor);
        if (this.target === meteor) this.target = null;
    }

    /** A meteor touches the ground: a life is lost, and the pace slows down. */
    hitGround(meteor) {
        this.remove(meteor);
        this.lives--;
        this.shieldFlash = 1;
        this.speed *= 0.93;
        this.score.breakStreak();
        for (const letter of meteor.word.slice(meteor.typed)) {
            if (isLetter(letter)) this.score.addMistake(letter, 0.25);
        }
        sounds.impact();
        burst(meteor.x, meteor.y, 40, "255,140,80", 260);
        addRing(meteor.x, meteor.y, 150, "255,140,80");
        shakeStage(1);
    }

    /** Moves everything forward by `elapsed` seconds. */
    update(elapsed) {
        this.updateWave(elapsed);
        this.slowTime = Math.max(0, this.slowTime - elapsed);
        this.shieldFlash = Math.max(0, this.shieldFlash - elapsed);
        for (const meteor of this.meteors) this.moveMeteor(meteor, elapsed);
        for (const meteor of this.meteors.filter(({ y }) => y >= this.groundY)) this.hitGround(meteor);
        for (const shot of this.shots) shot.life -= elapsed * 7;
        this.shots = this.shots.filter(({ life }) => life > 0);
    }

    // --- Typing -----------------------------------------------------------------------------------

    /** Aims at the lowest meteor whose word starts with a letter. */
    findTarget(character) {
        const visible = this.meteors.filter(({ word, y }) => y > -20 && isSameCharacter(character, word[0]));
        return visible.sort((a, b) => b.y - a.y)[0] ?? null;
    }

    /** Handles a typed character. */
    type(character) {
        if (!this.target) {
            if (character === " ") return; // many people type a space after a word
            this.target = this.findTarget(character);
            if (!this.target) {
                this.missEverything(character);
                return;
            }
        }
        const { target } = this;
        if (isSameCharacter(character, target.word[target.typed])) {
            this.shoot(target);
        } else {
            this.miss(target, character);
        }
    }

    /** No word starts with this letter: the lowest one counts as the expected one. */
    missEverything(character) {
        if (!this.meteors.length) return;
        const lowest = this.meteors.reduce((a, b) => (a.y > b.y ? a : b));
        this.score.countWrong(lowest.word[0], character);
        sounds.mistake();
    }

    /** A wrong letter in the word being typed. */
    miss(meteor, character) {
        const isReflex = this.score.countWrong(meteor.word[meteor.typed], character);
        if (isReflex) addMessage(translate("games.bepoReflex"), meteor.x, meteor.y - meteor.radius - 14, "#ffc6e6", 18);
        meteor.jolt = 1;
        sounds.mistake();
    }

    /** A right letter: the telescope shoots, and the meteor steps back. */
    shoot(meteor) {
        const { light } = KINDS[meteor.kind];
        this.score.countRight();
        meteor.typed++;
        meteor.y -= meteor.kind === "boss" ? 1.5 : 3;
        sounds.shot(meteor.typed);
        this.shots.push({ from: this.telescopePlace(), to: [meteor.x, meteor.y], life: 1, color: light });
        burst(meteor.x, meteor.y + meteor.radius * 0.5, 5, light, 130, 0.4);
        if (meteor.typed >= meteor.word.length) this.completeWord(meteor);
    }

    /** The whole word is typed. The game speeds up when meteors are destroyed far from the ground. */
    completeWord(meteor) {
        const isBoss = meteor.kind === "boss";
        const height = meteor.y / stage.height;
        this.score.extendStreak(isBoss ? 3 : 1);
        if (height < 0.4) this.speed = Math.min(MAX_SPEED, this.speed * (height < 0.2 ? 1.05 : 1.025));
        sounds.explosion(isBoss ? 1.8 : 0.8 + meteor.word.length * 0.04);
        this.destroy(meteor);
        if (meteor.kind === "ice") {
            this.slowTime = SLOW_TIME;
            sounds.ice();
            addMessage(translate("games.slowTime"), stage.width / 2, stage.height * 0.3, "#9ff0ff", 32);
        }
        if (meteor.kind === "gold") {
            sounds.gold();
            addMessage(translate("games.starRain"), stage.width / 2, stage.height * 0.3, "#ffe28a", 32);
            for (const other of this.meteors.filter(({ kind }) => kind !== "boss")) this.destroy(other);
        }
    }

    /** Blows a meteor up, and gives its points. */
    destroy(meteor) {
        const isBoss = meteor.kind === "boss";
        const { light } = KINDS[meteor.kind];
        const points = this.score.addPoints(meteor.word.length * 10 * (isBoss ? 2 : 1));
        this.remove(meteor);
        addMessage(`+${points}`, meteor.x, meteor.y, "#fff", 20 + Math.min(14, this.score.multiplier * 2));
        burst(meteor.x, meteor.y, isBoss ? 110 : 44, light, isBoss ? 420 : 270);
        burst(meteor.x, meteor.y, 14, "255,255,255", 160, 0.5);
        addRing(meteor.x, meteor.y, meteor.radius * 5 + 40, light);
        shakeStage(isBoss ? 0.9 : 0.3);
    }

    /** Backspace gives the word up, to aim at another one. */
    cancel() {
        if (this.target) this.target.typed = 0;
        this.target = null;
    }

    // --- Drawing ----------------------------------------------------------------------------------

    /** Returns the place of the telescope, on the roof of the cabin. */
    telescopePlace() {
        const { x, ground, unit } = cabinPlace();
        return [x + unit * 1.5, ground - unit * 3.6];
    }

    /** Draws the telescope, turned to its target. */
    drawTelescope() {
        const { context } = stage;
        const { x: cabinX, unit } = cabinPlace();
        const [x, y] = this.telescopePlace();
        const aim = this.target ?? { x: cabinX + 60, y: 0 };
        context.save();
        context.translate(x, y);
        context.strokeStyle = "#d5f3ee"; // its foot
        context.lineWidth = unit * 0.16;
        context.beginPath();
        context.moveTo(0, 0);
        context.lineTo(-unit * 0.1, unit * 1.2);
        context.stroke();
        context.rotate(Math.atan2(aim.y - y, aim.x - x));
        context.fillStyle = "#d5f3ee";
        traceRoundedRectangle(-unit * 0.7, -unit * 0.27, unit * 1.7, unit * 0.54, unit * 0.15);
        context.fill();
        context.fillStyle = ACCENT;
        context.fillRect(unit * 0.75, -unit * 0.33, unit * 0.28, unit * 0.66);
        context.restore();
    }

    /** Draws the dome that protects the cabin. It thins as lives are lost. */
    drawShield() {
        if (this.lives <= 0) return;
        const { context } = stage;
        const { x, ground, unit } = cabinPlace();
        context.strokeStyle = `rgba(93,240,187,${0.12 + 0.1 * this.lives + this.shieldFlash * 0.3})`;
        context.lineWidth = 1 + this.lives * 0.7;
        context.beginPath();
        context.arc(x, ground, unit * 7.4, Math.PI, 0);
        context.stroke();
    }

    /** Draws the beams of light between the telescope and the meteors. */
    drawShots() {
        const { context } = stage;
        for (const { from, to, life, color } of this.shots) {
            context.save();
            context.globalCompositeOperation = "lighter";
            context.globalAlpha = life;
            context.lineCap = "round";
            context.beginPath();
            context.moveTo(...from);
            context.lineTo(...to);
            for (const [style, width] of [[`rgb(${color})`, 9 * life], ["#fff", 2.5]]) {
                context.strokeStyle = style;
                context.lineWidth = width;
                context.stroke();
            }
            context.restore();
        }
    }

    /** Draws the trail of fire behind a meteor. */
    drawTrail({ x, y, drift, radius, kind }) {
        const { context } = stage;
        const [endX, endY] = [x - drift, y - radius * 4.2];
        const { light } = KINDS[kind];
        const fire = context.createLinearGradient(x, y, endX, endY);
        fire.addColorStop(0, `rgba(${light},.75)`);
        fire.addColorStop(1, `rgba(${light},0)`);
        context.save();
        context.globalCompositeOperation = "lighter";
        context.fillStyle = fire;
        context.beginPath();
        context.moveTo(x - radius * 0.85, y);
        context.lineTo(endX, endY);
        context.lineTo(x + radius * 0.85, y);
        context.fill();
        context.restore();
        drawGlow(x, y, radius * 2.3, light, 0.7);
    }

    /** Draws the rock: a dark shape, a lighter one shifted towards the moon, and craters. */
    drawRock({ x, y, angle, jolt, radius, outline, kind }) {
        const { context } = stage;
        const { dark, bright } = KINDS[kind];
        const drawShape = (size, color) => {
            context.fillStyle = color;
            context.beginPath();
            outline.forEach((share, rank) => {
                const direction = (rank * 2 * Math.PI) / outline.length;
                context.lineTo(Math.cos(direction) * size * share, Math.sin(direction) * size * share);
            });
            context.fill();
        };
        context.save();
        context.translate(x + jolt * 5 * Math.sin(jolt * 20), y);
        context.rotate(angle);
        drawShape(radius, dark);
        context.translate(-radius * 0.14, -radius * 0.14);
        drawShape(radius * 0.76, bright);
        context.fillStyle = dark;
        for (const [craterX, craterY, size] of CRATERS) {
            context.beginPath();
            context.arc(craterX * radius, craterY * radius, size * radius, 0, 2 * Math.PI);
            context.fill();
        }
        context.restore();
    }

    /** Draws the word under a meteor. */
    drawWord(meteor) {
        const { context } = stage;
        const { word, typed, radius } = meteor;
        const isTarget = meteor === this.target;
        const size = stage.width < 560 ? 18 : 22;
        const letterWidth = characterWidth(size);
        const width = word.length * letterWidth;
        const x = clamp(meteor.x - width / 2, 14, stage.width - width - 14);
        const y = meteor.y + radius + 20;

        context.fillStyle = isTarget ? "#02161bf2" : "#02161bc4";
        traceRoundedRectangle(x - 11, y - size * 0.8, width + 22, size * 1.6, 10);
        context.fill();
        if (isTarget) {
            context.strokeStyle = ACCENT;
            context.lineWidth = 2.5;
            context.stroke();
        }
        [...word].forEach((letter, rank) => {
            const isNext = isTarget && rank === typed;
            const color = rank < typed ? "#5fae96" : isNext ? "#ff9fd6" : "#f3fffb";
            const letterX = x + rank * letterWidth;
            if (isNext) {
                context.fillStyle = ACCENT;
                context.fillRect(letterX, y + size * 0.52, letterWidth, 3);
            }
            drawText(letter === " " && isNext ? "␣" : letter, letterX, y, { size, weight: 600, font: KEY_FONT, color, align: "left" });
        });
    }

    /** Draws the lives, as small shields in the top right corner. */
    drawLives() {
        const { context } = stage;
        for (let i = 0; i < LIVES; i++) {
            const [x, y] = [stage.width - 26 - i * 24, 26];
            context.fillStyle = i < this.lives ? "#5df0bb" : "#ffffff33";
            context.beginPath();
            context.moveTo(x - 8, y - 8);
            context.lineTo(x, y - 11);
            context.lineTo(x + 8, y - 8);
            context.quadraticCurveTo(x + 8, y + 5, x, y + 10);
            context.quadraticCurveTo(x - 8, y + 5, x - 8, y - 8);
            context.fill();
        }
    }

    /** Announces a wave in the middle of the sky. */
    drawAnnouncement() {
        const opacity = Math.min(1, this.breakTime);
        const [x, y] = [stage.width / 2, stage.height * 0.38];
        drawText(this.announcement, x, y, { size: Math.min(44, stage.width / 17), opacity });
        if (this.wave === 1) drawText(translate("games.aimHint"), x, y + 40, { size: 18, weight: 600, opacity });
    }

    /** Draws the game. */
    draw() {
        const { x, ground, unit } = cabinPlace();
        drawGlow(x - unit * 0.8, ground - unit * 0.9, unit * 2.4, "255,200,110", 0.35); // light of the windows
        this.drawTelescope();
        this.drawShield();
        this.drawShots();
        for (const meteor of this.meteors) {
            this.drawTrail(meteor);
            this.drawRock(meteor);
        }
        const targetLast = [...this.meteors].sort((a, b) => (a === this.target) - (b === this.target));
        for (const meteor of targetLast) this.drawWord(meteor);
        if (this.slowTime > 0) {
            stage.context.fillStyle = `rgba(120,225,255,${Math.min(0.12, this.slowTime * 0.1)})`;
            stage.context.fillRect(0, 0, stage.width, stage.height);
        }
        if (this.isWaiting) this.drawAnnouncement();
        this.drawLives();
    }

    /** Returns the result of its own that this game shows at the end, as [label, value]. */
    ownResult() {
        return [translate("games.wave"), this.wave];
    }
}
