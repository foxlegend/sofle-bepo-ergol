// SPDX-License-Identifier: GPL-2.0-or-later
// The music: four chords, and layers of instruments that join as the player does well.
import { audioTime, frequencyOf, playNoise, playTone, synth } from "./synth.js";

const STEPS_PER_BEAT = 4;
const STEPS_PER_BAR = 16;
const LOOK_AHEAD = 0.14; // seconds scheduled in advance: timers are not accurate enough for music
const TIMER_PERIOD = 25; // ms
const MAX_LEVEL = 3;

/** MIDI notes of the chords, bass first: Am9, Fmaj9, Cmaj9, G9. */
const CHORDS = [
    [45, 52, 59, 60, 64],
    [41, 48, 55, 57, 64],
    [48, 55, 59, 62, 64],
    [43, 50, 57, 59, 62],
];

let timer = 0;
let level = 0; // 0: pads and bass, 1: drums, 2: snare and arpeggio, 3: high notes

/** Adds or removes instruments. The level stays between 0 and 3. */
export function setMusicLevel(next) {
    level = Math.max(0, Math.min(MAX_LEVEL, next));
}

/** Removes one instrument, after a mistake. */
export function lowerMusicLevel() {
    setMusicLevel(level - 1);
}

/** Plays the chord, held for a whole bar by two detuned voices. */
function playPad(start, chord, stepTime, current) {
    for (const note of chord.slice(1)) {
        for (const detune of [-6, 7]) {
            playTone(start, {
                wave: "sawtooth",
                frequency: frequencyOf(note),
                detune,
                attack: 0.35,
                duration: stepTime * 17,
                volume: 0.024,
                cutoff: 500 + current * 260,
                endCutoff: 420,
                destination: synth.pulse,
                reverb: detune < 0 ? 0.7 : 0,
            });
        }
    }
}

/** Plays the bass drum, and lowers the other instruments for an instant. */
function playKick(start, stepTime) {
    const { music, pulse } = synth;
    playTone(start, { wave: "sine", frequency: 128, endFrequency: 43, slideTime: 0.09, duration: 0.24, volume: 0.5, destination: music });
    playNoise(start, { filter: "highpass", cutoff: 3000, duration: 0.012, volume: 0.12, destination: music });
    pulse.gain.cancelScheduledValues(start);
    pulse.gain.setValueAtTime(0.45, start);
    pulse.gain.linearRampToValueAtTime(1, start + stepTime * 3.2);
}

/** Plays the hi-hat. The off-beats are longer, and a little late: that is the swing. */
function playHiHat(start, isOffBeat, stepTime) {
    const delay = isOffBeat ? stepTime * 0.16 : 0;
    const [duration, volume] = isOffBeat ? [0.05, 0.07] : [0.025, 0.035];
    playNoise(start + delay, { filter: "highpass", cutoff: 7800, duration, volume, destination: synth.music });
}

/** Plays one step, a quarter of a beat. */
function playStep(step, start, stepTime, current) {
    const position = step % STEPS_PER_BAR;
    const bar = Math.floor(step / STEPS_PER_BAR);
    const chord = CHORDS[bar % CHORDS.length];
    const upperNote = (rank) => chord[1 + (rank % 4)];

    if (position === 0) playPad(start, chord, stepTime, current);
    if ([0, 6, 10].includes(position)) {
        const bass = chord[0] > 46 ? chord[0] - 12 : chord[0];
        const duration = stepTime * (position ? 3.4 : 5.5);
        playTone(start, { wave: "sine", frequency: frequencyOf(bass), attack: 0.012, duration, volume: 0.26, destination: synth.pulse });
    }
    if (current >= 1) {
        const isKick = position === 0 || position === 8 || (current >= 3 && position === 11);
        if (isKick) playKick(start, stepTime);
        if (position % 2 === 0) playHiHat(start, position % 4 === 2, stepTime);
    }
    if (current >= 2) {
        const isSnare = position === 4 || position === 12;
        const snare = { filter: "bandpass", resonance: 0.9, cutoff: 1900, duration: 0.16, volume: 0.16, reverb: 0.5 };
        if (isSnare) playNoise(start, { ...snare, destination: synth.music });
        if ([0, 3, 6, 9, 12, 14].includes(position)) {
            const frequency = frequencyOf(upperNote(position * 5 + bar) + 12);
            playTone(start, { wave: "triangle", frequency, duration: 0.26, volume: 0.06, destination: synth.pulse, reverb: 0.8 });
        }
    }
    if (current >= 3 && position % 4 === 2) {
        const frequency = frequencyOf(upperNote(Math.floor(step / 4)) + 24);
        playTone(start, { wave: "sine", frequency, duration: 0.4, volume: 0.035, destination: synth.pulse, reverb: 1 });
    }
}

/**
 * Starts the music.
 *
 * @param {number} tempo               beats per minute
 * @param {object} [options]
 * @param {number} [options.start]     when to start, see audioTime()
 * @param {(beat: number) => number} [options.levelAt] decides the instruments beat by beat, instead
 *        of setMusicLevel()
 */
export function startMusic(tempo, { start = audioTime() + 0.08, levelAt } = {}) {
    stopMusic();
    if (!synth.isReady) return;
    const stepTime = 60 / tempo / STEPS_PER_BEAT;
    let step = 0;
    let nextStart = start;
    timer = setInterval(() => {
        if (synth.context.state !== "running") return;
        const isLate = nextStart < audioTime() - 0.5; // the page was asleep: do not play everything at once
        if (isLate) nextStart = audioTime();
        while (nextStart < audioTime() + LOOK_AHEAD) {
            playStep(step, nextStart, stepTime, levelAt ? levelAt(step / STEPS_PER_BEAT) : level);
            step++;
            nextStart += stepTime;
        }
    }, TIMER_PERIOD);
}

/** Stops the music. The last notes fade by themselves. */
export function stopMusic() {
    clearInterval(timer);
}
