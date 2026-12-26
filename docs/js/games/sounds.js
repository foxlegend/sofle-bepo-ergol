// SPDX-License-Identifier: GPL-2.0-or-later
// The sound effects.
import { audioTime, frequencyOf, pentatonic, playNoise, playTone } from "./synth.js";

/** Plays degrees of the scale one after the other. */
function playRun(degrees, gap, options) {
    const start = audioTime();
    degrees.forEach((degree, rank) => playTone(start + rank * gap, { frequency: frequencyOf(pentatonic(degree)), ...options }));
}

export const sounds = {
    /** A right letter. Each one climbs the scale: a word plays a small arpeggio. */
    shot(rank) {
        const start = audioTime();
        const note = pentatonic(5 + rank);
        playTone(start, { wave: "triangle", frequency: frequencyOf(note), duration: 0.22, volume: 0.2, reverb: 0.5 });
        playTone(start, { wave: "sine", frequency: frequencyOf(note + 12), duration: 0.1, volume: 0.06 });
        playTone(start, {
            wave: "sawtooth",
            frequency: frequencyOf(note + 24),
            endFrequency: frequencyOf(note),
            duration: 0.09,
            volume: 0.035,
            cutoff: 5200,
        });
        playNoise(start, { filter: "highpass", cutoff: 4200, duration: 0.05, volume: 0.09 });
    },

    /** Something explodes. `size` is 1 for an ordinary meteor. */
    explosion(size) {
        const start = audioTime();
        const volume = 0.5 * Math.min(1.2, size);
        playNoise(start, { cutoff: 2600, endCutoff: 90, duration: 0.75 * size, volume, reverb: 0.7 });
        playNoise(start + 0.02, { filter: "highpass", cutoff: 5200, duration: 0.5, volume: 0.1, reverb: 1 });
        playTone(start, { wave: "sine", frequency: 150, endFrequency: 34, slideTime: 0.3, duration: 0.55 * size, volume: 0.6 });
        playRun([7, 9, 11], 0.045, { wave: "triangle", duration: 0.5, volume: 0.07, reverb: 1 });
    },

    /** A wrong letter. */
    mistake() {
        const start = audioTime();
        playTone(start, { wave: "sine", frequency: 130, endFrequency: 78, duration: 0.16, volume: 0.22 });
        playNoise(start, { cutoff: 420, duration: 0.07, volume: 0.1 });
    },

    /** A meteor hits the cabin. */
    impact() {
        const start = audioTime();
        playTone(start, {
            wave: "sawtooth",
            frequency: 210,
            endFrequency: 42,
            duration: 0.9,
            volume: 0.22,
            cutoff: 900,
            endCutoff: 90,
            reverb: 0.6,
        });
        playNoise(start, { cutoff: 900, endCutoff: 60, duration: 1.1, volume: 0.42, reverb: 0.5 });
    },

    /** Time slows down. */
    ice() {
        playRun([12, 14, 16, 19, 21], 0.05, { wave: "sine", duration: 1.1, volume: 0.08, reverb: 1.2 });
        playNoise(audioTime(), {
            filter: "bandpass",
            resonance: 3,
            cutoff: 7000,
            endCutoff: 2500,
            duration: 0.9,
            volume: 0.07,
            reverb: 1,
        });
    },

    /** A golden meteor, or a new record. */
    gold() {
        playRun([5, 7, 9, 10, 12, 14, 17], 0.055, { wave: "triangle", duration: 0.8, volume: 0.12, reverb: 0.9 });
    },

    /** The next wave comes. */
    nextWave() {
        playRun([5, 7, 10, 12], 0.09, { wave: "triangle", duration: 0.7, volume: 0.14, reverb: 0.8 });
        playRun([10, 12, 15, 17], 0.09, { wave: "sine", duration: 0.4, volume: 0.05, reverb: 0.8 });
    },

    /** A firefly is caught. The bell climbs with the streak. */
    bell(streak) {
        const start = audioTime();
        const note = pentatonic(5 + (streak % 13));
        playTone(start, { wave: "sine", frequency: frequencyOf(note), duration: 1.3, volume: 0.2, reverb: 1 });
        playTone(start, { wave: "sine", frequency: frequencyOf(note) * 2.76, duration: 0.35, volume: 0.045, reverb: 1 });
        playTone(start, { wave: "triangle", frequency: frequencyOf(note + 12), duration: 0.4, volume: 0.05, reverb: 1 });
    },

    /** The end of a game: a chord that opens slowly. */
    ending() {
        const start = audioTime();
        [45, 52, 60, 64, 71].forEach((note, rank) =>
            playTone(start + rank * 0.06, {
                wave: "sawtooth",
                frequency: frequencyOf(note),
                attack: 0.3,
                duration: 3.2,
                volume: 0.055,
                cutoff: 1300,
                endCutoff: 260,
                reverb: 1,
            }),
        );
    },

    /** A note of the tune in the rhythm game. */
    melody(degree, loudness) {
        const start = audioTime();
        const note = pentatonic(degree);
        playTone(start, { wave: "triangle", frequency: frequencyOf(note), duration: 0.5, volume: 0.24 * loudness, reverb: 0.7 });
        playTone(start, {
            wave: "sawtooth",
            frequency: frequencyOf(note),
            duration: 0.28,
            volume: 0.07 * loudness,
            cutoff: 3800,
            endCutoff: 600,
            reverb: 0.5,
        });
        playTone(start, { wave: "sine", frequency: frequencyOf(note + 12), duration: 0.2, volume: 0.06 * loudness, reverb: 0.7 });
    },

    /** The four beats before the tune. The first one is higher. */
    countIn(isFirst) {
        playTone(audioTime(), { wave: "sine", frequency: frequencyOf(isFirst ? 84 : 72), duration: 0.14, volume: 0.16, reverb: 0.5 });
    },
};
