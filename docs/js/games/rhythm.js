// SPDX-License-Identifier: GPL-2.0-or-later
// Rhythm: letters slide towards a line, one lane per finger. Typing them in time plays the tune.
import { LAYOUTS, KEYS } from "../data/keyboard.js";
import { clamp, pick } from "../helpers.js";
import { translate } from "../i18n.js";
import { isSameCharacter, laneOf, LEVEL } from "../keymap.js";
import { addMessage, addRing, burst } from "./effects.js";
import { WordSource } from "./letter-sets.js";
import { startMusic } from "./music.js";
import { preferences } from "./preferences.js";
import { sounds } from "./sounds.js";
import { characterWidth, drawGlow, drawText, KEY_FONT, prefersCalm, stage, traceRoundedRectangle } from "./stage.js";
import { audioTime, synth } from "./synth.js";

const LANE_COUNT = 8;
const LANE_COLORS = ["255,134,203", "255,200,97", "93,240,187", "124,196,255"]; // little finger to index
const TEMPOS = [72, 90, 108]; // beats per minute, by pace
const APPROACH_TIMES = [2.6, 2.1, 1.7]; // seconds a note stays visible, by pace

// Structure of the tune, in beats.
const COUNT_IN_START = 4;
const FIRST_NOTE = 8;
const LAST_BEAT = FIRST_NOTE + 96;
const BREAK_BEAT = FIRST_NOTE + 64; // a breath before the last part
const BREAK_LENGTH = 4;
const BEATS_PER_PART = 32;

/** Share of letters typed twice as fast, by pace, then by part of the tune. */
const FAST_LETTER_SHARES = [
    [0, 0, 0.2],
    [0, 0.3, 0.5],
    [0.35, 0.6, 0.8],
];

// How far from the right moment a letter may be typed, in seconds.
const PERFECT_MARGIN = 0.075;
const GOOD_MARGIN = 0.19;
const NEARBY_MARGIN = 0.24; // a wrong letter counts against a note this close

const NOTE_STATE = { WAITING: "waiting", PERFECT: "perfect", GOOD: "good", MISSED: "missed" };

/** Returns the color of a lane. Both hands mirror each other. */
function laneColor(lane) {
    return LANE_COLORS[lane < 4 ? lane : 7 - lane];
}

/** Chooses the instruments of the music along the tune. */
function musicLevelAt(beat) {
    if (beat < FIRST_NOTE) return 0;
    if (beat < FIRST_NOTE + 16) return 1;
    if (beat < BREAK_BEAT) return 2;
    if (beat < BREAK_BEAT + BREAK_LENGTH) return 0;
    return beat < LAST_BEAT - 2 ? 3 : 0;
}

/**
 * Writes the tune.
 *
 * @returns {{notes: object[], words: object[]}} `notes` lists {beat, letter, lane, word, degree,
 * state}; `words` lists {text, end}, where `end` is a beat
 */
function composeTune() {
    const source = new WordSource({
        maxLength: 7,
        accepts: (word) => [...word].every((letter) => laneOf(preferences.layout, letter) >= 0),
    });
    const notes = [];
    const words = [];
    let beat = FIRST_NOTE;
    let degree = 7; // of the scale
    let hasBreathed = false;
    while (beat < LAST_BEAT - 4) {
        if (!hasBreathed && beat >= BREAK_BEAT) {
            hasBreathed = true;
            beat = Math.max(beat, BREAK_BEAT + BREAK_LENGTH);
        }
        const part = Math.min(2, Math.floor((beat - FIRST_NOTE) / BEATS_PER_PART));
        const fastShare = FAST_LETTER_SHARES[preferences.pace][part];
        const previous = words.at(-1)?.text;
        let text = source.next();
        for (let i = 0; i < 5 && text === previous; i++) text = source.next();

        for (const letter of text) {
            degree = clamp(degree + pick([-2, -1, 1, 2]), 4, 13);
            notes.push({ beat, letter, lane: laneOf(preferences.layout, letter), word: words.length, degree, state: NOTE_STATE.WAITING });
            const isOffBeat = !Number.isInteger(beat);
            const isFast = isOffBeat || Math.random() < fastShare; // an off-beat letter always comes back on the beat
            beat += isFast ? 0.5 : 1;
        }
        words.push({ text, end: beat });
        const hasLongRest = preferences.pace === 0 && Math.random() < 0.5;
        beat = Math.ceil(beat) + (hasLongRest ? 2 : 1);
    }
    return { notes, words };
}

export class Rhythm {
    static isForest = false;
    static hasCabin = false;

    /** @param {import("./score.js").Score} score */
    constructor(score) {
        const tempo = TEMPOS[preferences.pace];
        this.score = score;
        this.beatTime = 60 / tempo;
        this.approachTime = APPROACH_TIMES[preferences.pace];
        this.elapsed = 0; // clock used when there is no sound
        this.pads = Array(LANE_COUNT).fill(0); // light of each lane, from 0 to 1
        this.perfectCount = 0;
        this.lastBeat = -1;
        Object.assign(this, composeTune());
        this.startTime = audioTime() + 0.15;
        startMusic(tempo, { start: this.startTime, levelAt: musicLevelAt });
    }

    /** Returns the time since the start of the tune, as the player hears it. */
    get time() {
        if (!synth.isReady) return this.elapsed;
        return audioTime() - this.startTime - (synth.context.outputLatency || 0) - preferences.soundOffset / 1000;
    }

    /** Returns the length of the tune, in seconds. */
    get duration() {
        return (LAST_BEAT + 2) * this.beatTime;
    }

    /** Tells whether the game is over. */
    get isOver() {
        return this.time > this.duration;
    }

    /** Moves everything forward by `elapsed` seconds. */
    update(elapsed) {
        this.elapsed += elapsed;
        this.pads = this.pads.map((light) => Math.max(0, light - elapsed * 4));
        const beat = Math.floor(this.time / this.beatTime);
        const isCountIn = beat !== this.lastBeat && beat >= COUNT_IN_START && beat < FIRST_NOTE;
        if (isCountIn) sounds.countIn(beat === COUNT_IN_START);
        this.lastBeat = beat;
        for (const note of this.notes) {
            const isLate = note.state === NOTE_STATE.WAITING && this.delayOf(note) > GOOD_MARGIN;
            if (isLate) this.miss(note);
        }
    }

    /** Returns by how much a note is late, in seconds. Negative when it is still to come. */
    delayOf(note) {
        return this.time - note.beat * this.beatTime;
    }

    /** A note went by without its letter. */
    miss(note) {
        note.state = NOTE_STATE.MISSED;
        this.score.countWrong(note.letter, "");
    }

    /** Handles a typed character. */
    type(character) {
        if (character === " ") return;
        const lane = laneOf(preferences.layout, character);
        if (lane >= 0) this.pads[lane] = 1;
        const near = this.notes.filter((note) => note.state === NOTE_STATE.WAITING && Math.abs(this.delayOf(note)) < NEARBY_MARGIN);
        const hit = near.find((note) => isSameCharacter(character, note.letter) && Math.abs(this.delayOf(note)) < GOOD_MARGIN);
        if (hit) this.hit(hit);
        else this.playWrong(near[0], character);
    }

    /** A letter that no note was waiting for. */
    playWrong(expected, character) {
        sounds.mistake();
        this.score.breakStreak();
        if (!expected) return;
        this.score.addMistake(expected.letter, 0.5); // the note can still be caught
        if (this.score.countReflex(expected.letter, character)) {
            const { lineY } = this.geometry();
            addMessage(translate("games.bepoReflex"), this.laneX(expected.lane, 1), lineY - 60, "#ffc6e6", 18);
        }
    }

    /** A right letter at the right time. */
    hit(note) {
        const delay = this.delayOf(note);
        const isPerfect = Math.abs(delay) < PERFECT_MARGIN;
        note.state = isPerfect ? NOTE_STATE.PERFECT : NOTE_STATE.GOOD;
        if (isPerfect) this.perfectCount++;
        this.score.countRight();
        this.score.extendStreak();
        this.score.addPoints(isPerfect ? 100 : 60);
        sounds.melody(note.degree, isPerfect ? 1 : 0.7);

        const [x, { lineY }, color] = [this.laneX(note.lane, 1), this.geometry(), laneColor(note.lane)];
        const verdict = isPerfect ? "perfect" : delay < 0 ? "early" : "late";
        burst(x, lineY, isPerfect ? 22 : 10, color, 230, 0.6);
        addRing(x, lineY, isPerfect ? 90 : 55, color);
        addMessage(translate(`games.${verdict}`), x, lineY - 48, isPerfect ? "#fff" : "#c9ebe3", isPerfect ? 24 : 19);
    }

    /** Nothing to cancel in this game. */
    cancel() {}

    // --- Drawing ----------------------------------------------------------------------------------

    /** Returns the measures of the track, in pixels. */
    geometry() {
        return { laneWidth: Math.min((stage.width * 0.94) / LANE_COUNT, 92), lineY: stage.height * 0.74, topY: stage.height * 0.08 };
    }

    /** Returns the center of a lane. `progress` goes from 0, far away, to 1 on the line. */
    laneX(lane, progress) {
        const { laneWidth } = this.geometry();
        const gapBetweenHands = lane > 3 ? 0.16 : -0.16;
        const perspective = 0.42 + 0.58 * progress;
        return stage.width / 2 + (lane - 3.5 + gapBetweenHands) * laneWidth * perspective;
    }

    /** Returns the light of the current beat, from 1 to 0. */
    beatLight() {
        if (prefersCalm.matches) return 0;
        const beat = this.time / this.beatTime;
        return Math.max(0, 1 - (beat - Math.floor(beat)) * 2.2);
    }

    /** Draws the lanes, as beams that widen towards the player. */
    drawLanes(beatLight) {
        const { context } = stage;
        const { laneWidth, lineY, topY } = this.geometry();
        this.pads.forEach((light, lane) => {
            const beam = context.createLinearGradient(0, topY, 0, lineY + 20);
            beam.addColorStop(0, `rgba(${laneColor(lane)},0)`);
            beam.addColorStop(1, `rgba(${laneColor(lane)},${0.21 + light * 0.4 + beatLight * 0.05})`);
            const [farX, nearX] = [this.laneX(lane, 0), this.laneX(lane, 1)];
            context.fillStyle = beam;
            context.beginPath();
            context.moveTo(farX - laneWidth * 0.2, topY);
            context.lineTo(farX + laneWidth * 0.2, topY);
            context.lineTo(nearX + laneWidth * 0.47, lineY + 26);
            context.lineTo(nearX - laneWidth * 0.47, lineY + 26);
            context.fill();
        });
        context.strokeStyle = `rgba(234,255,248,${0.5 + beatLight * 0.4})`;
        context.lineWidth = 2 + beatLight * 2;
        context.beginPath();
        context.moveTo(this.laneX(0, 1) - laneWidth / 2, lineY);
        context.lineTo(this.laneX(LANE_COUNT - 1, 1) + laneWidth / 2, lineY);
        context.stroke();
    }

    /** Draws the pads on the line, with the letter where each finger rests. */
    drawPads() {
        const { context } = stage;
        const { laneWidth, lineY } = this.geometry();
        const homeKeys = KEYS.map((key, rank) => rank).filter((rank) => KEYS[rank].isHome);
        this.pads.forEach((light, lane) => {
            const x = this.laneX(lane, 1);
            context.save();
            context.globalAlpha = 0.35 + light * 0.65;
            context.strokeStyle = `rgb(${laneColor(lane)})`;
            context.lineWidth = 2.5;
            traceRoundedRectangle(x - laneWidth * 0.4, lineY - laneWidth * 0.27, laneWidth * 0.8, laneWidth * 0.54, laneWidth * 0.2);
            context.stroke();
            context.restore();
            const letter = LAYOUTS[preferences.layout].levels[homeKeys[lane]][LEVEL.PLAIN].toUpperCase();
            drawText(letter, x, lineY + laneWidth * 0.27 + 15, { size: 15, weight: 600, font: KEY_FONT, color: "#eafff8", opacity: 0.55 });
        });
    }

    /** Draws a note that comes, or that was missed. */
    drawNote(note) {
        const progress = 1 + this.delayOf(note) / this.approachTime;
        const isMissed = note.state === NOTE_STATE.MISSED;
        const isVisible = progress >= 0 && progress <= 1.22 && (isMissed || note.state === NOTE_STATE.WAITING);
        if (!isVisible) return;

        const { context } = stage;
        const { laneWidth, lineY, topY } = this.geometry();
        const depth = progress < 1 ? progress * progress * 0.45 + progress * 0.55 : progress; // speeds up when closer
        const scale = 0.42 + 0.58 * depth;
        const [x, y] = [this.laneX(note.lane, depth), topY + (lineY - topY) * depth];
        const [width, height] = [laneWidth * 0.8 * scale, laneWidth * 0.54 * scale];
        const opacity = isMissed ? 0.25 : Math.min(1, progress * 5);
        if (!isMissed) drawGlow(x, y, width * 0.95, laneColor(note.lane), 0.45 * Math.min(1, progress * 3));
        context.save();
        context.globalAlpha = opacity;
        context.fillStyle = `rgb(${laneColor(note.lane)})`;
        traceRoundedRectangle(x - width / 2, y - height / 2, width, height, height * 0.38);
        context.fill();
        context.restore();
        drawText(note.letter.toUpperCase(), x, y + 1, { size: height * 0.74, weight: 600, font: KEY_FONT, color: "#062128", opacity });
    }

    /** Draws the word being played, and the next one. */
    drawWords() {
        const rank = this.words.findIndex(({ end }) => end + 0.3 > this.time / this.beatTime);
        const word = this.words[rank];
        if (!word) return;
        const size = Math.min(40, stage.width / 14);
        const letterWidth = characterWidth(size);
        const y = stage.height * 0.92;
        const start = stage.width / 2 - (word.text.length * letterWidth) / 2;
        const colors = { perfect: "#5df0bb", good: "#5df0bb", missed: "#ff9b9b", waiting: "#fff" };
        this.notes
            .filter((note) => note.word === rank)
            .forEach((note, i) => {
                drawText(note.letter, start + (i + 0.5) * letterWidth, y, { size, weight: 600, font: KEY_FONT, color: colors[note.state] });
            });
        const next = this.words[rank + 1];
        const style = { size: size * 0.55, weight: 400, font: KEY_FONT, color: "#c9ebe3", align: "left" };
        if (next) drawText(next.text, start + word.text.length * letterWidth + 24, y + 3, style);
    }

    /** Draws the rule, then the count before the first note. */
    drawCountIn() {
        const beat = this.time / this.beatTime;
        const [x, y] = [stage.width / 2, stage.height * 0.4];
        if (beat < COUNT_IN_START) drawText(translate("games.rhythmHint"), x, y, { size: Math.min(34, stage.width / 22) });
        else if (beat < FIRST_NOTE) drawText(String(FIRST_NOTE - Math.floor(beat)), x, y, { size: 90, opacity: 1 - (beat % 1) * 0.8 });
    }

    /** Draws how much of the tune is left. */
    drawProgress() {
        const { context, width, height } = stage;
        context.fillStyle = "#ffffff22";
        context.fillRect(0, height - 4, width, 4);
        context.fillStyle = "#ff86cb";
        context.fillRect(0, height - 4, width * clamp(this.time / this.duration, 0, 1), 4);
    }

    /** Draws the game. */
    draw() {
        this.drawLanes(this.beatLight());
        this.drawPads();
        for (const note of this.notes.toReversed()) this.drawNote(note); // the closest ones on top
        this.drawWords();
        this.drawCountIn();
        this.drawProgress();
    }

    /** Returns the result of its own that this game shows at the end, as [label, value]. */
    ownResult() {
        return [translate("games.perfect"), this.perfectCount];
    }
}
