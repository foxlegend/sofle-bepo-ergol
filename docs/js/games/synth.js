// SPDX-License-Identifier: GPL-2.0-or-later
// A small synthesizer. Every sound of the games is computed, there are no audio files.
import { preferences } from "./preferences.js";

const REVERB_TIME = 2.6; // seconds
const SILENCE = 0.0001; // exponential ramps can't reach zero

/** The audio graph. It is created at the first click, as browsers require. */
export const synth = {
    context: null,
    isReady: false,
    music: null, // volume of the music
    pulse: null, // the same, lowered by each beat of the bass drum
    effects: null, // volume of the sound effects
    musicReverb: null,
    effectsReverb: null,
    noise: null, // a buffer of white noise
};

/** Returns the time of the synthesizer, in seconds. */
export function audioTime() {
    return synth.context?.currentTime ?? 0;
}

/** Returns the frequency of a MIDI note. */
export function frequencyOf(note) {
    return 440 * 2 ** ((note - 69) / 12);
}

const PENTATONIC = [0, 2, 4, 7, 9];

/** Returns the MIDI note of a degree of the C pentatonic scale, where everything sounds in tune. */
export function pentatonic(degree) {
    return 60 + 12 * Math.floor(degree / 5) + PENTATONIC[((degree % 5) + 5) % 5];
}

/** Fills a buffer with white noise, shaped by a function of the position (0 to 1). */
function makeNoise(context, seconds, channels, shape) {
    const length = Math.floor(context.sampleRate * seconds);
    const buffer = context.createBuffer(channels, length, context.sampleRate);
    for (let channel = 0; channel < channels; channel++) {
        const samples = buffer.getChannelData(channel);
        for (let i = 0; i < length; i++) samples[i] = (Math.random() * 2 - 1) * shape(i / length);
    }
    return buffer;
}

/** Creates a gain connected to a destination. */
function makeGain(context, destination, value = 1) {
    const gain = context.createGain();
    gain.gain.value = value;
    gain.connect(destination);
    return gain;
}

/** Creates a reverberation connected to a destination, and returns its input. */
function makeReverb(context, room, destination) {
    const convolver = context.createConvolver();
    convolver.buffer = room;
    convolver.connect(destination);
    return makeGain(context, convolver, 0.5);
}

/** Builds the audio graph. */
function build() {
    const context = new AudioContext({ latencyHint: "interactive" });
    const limiter = context.createDynamicsCompressor(); // keeps loud moments from saturating
    limiter.threshold.value = -14;
    limiter.ratio.value = 6;
    limiter.connect(context.destination);

    const room = makeNoise(context, REVERB_TIME, 2, (position) => (1 - position) ** 3.2);
    const music = makeGain(context, limiter);
    const effects = makeGain(context, limiter);
    Object.assign(synth, {
        context,
        music,
        effects,
        pulse: makeGain(context, music),
        musicReverb: makeReverb(context, room, music),
        effectsReverb: makeReverb(context, room, effects),
        noise: makeNoise(context, 1.5, 1, () => 1),
    });
    applyVolumes();
}

/** Turns the sound on. Must be called from a click or a key press. */
export async function startAudio() {
    try {
        if (!synth.context) build();
        const giveUp = new Promise((resolve) => setTimeout(resolve, 500));
        await Promise.race([synth.context.resume(), giveUp]);
        synth.isReady = synth.context.state === "running";
    } catch {
        synth.isReady = false; // no sound here: the games work without it
    }
}

/** Freezes the sound during a pause. */
export function suspendAudio() {
    synth.context?.suspend().catch(() => {});
}

/** Starts the sound again after a pause. */
export function resumeAudio() {
    synth.context?.resume().catch(() => {});
}

/** Applies the volumes chosen by the player. */
export function applyVolumes() {
    if (!synth.context) return;
    const loudness = (percent) => (percent / 100) ** 1.6; // the ear is not linear
    synth.music.gain.setTargetAtTime(loudness(preferences.musicVolume) * 0.8, audioTime(), 0.03);
    synth.effects.gain.setTargetAtTime(loudness(preferences.effectsVolume), audioTime(), 0.03);
}

/** Creates the volume curve of a sound: a fast rise, then a slow decay. */
function makeEnvelope(start, { attack, duration, volume, destination, reverb }) {
    const envelope = synth.context.createGain();
    envelope.gain.setValueAtTime(0, start);
    envelope.gain.linearRampToValueAtTime(volume, start + attack);
    envelope.gain.exponentialRampToValueAtTime(SILENCE, start + duration);
    envelope.connect(destination);
    if (reverb) {
        const send = makeGain(synth.context, destination === synth.effects ? synth.effectsReverb : synth.musicReverb, reverb);
        envelope.connect(send);
    }
    return envelope;
}

/** Creates a filter whose frequency may slide during the sound. */
function makeFilter(start, { filter = "lowpass", resonance = 0.7, cutoff, endCutoff, duration }) {
    const node = synth.context.createBiquadFilter();
    node.type = filter;
    node.Q.value = resonance;
    node.frequency.setValueAtTime(cutoff, start);
    if (endCutoff) node.frequency.exponentialRampToValueAtTime(endCutoff, start + duration);
    return node;
}

/** Plays a source through its filter and envelope. */
function play(source, start, options) {
    const { duration } = options;
    const filter = makeFilter(start, options);
    source.connect(filter);
    filter.connect(makeEnvelope(start, options));
    source.start(start);
    source.stop(start + duration + 0.05);
}

/**
 * Plays a tone.
 *
 * @param {number} start          time, see audioTime()
 * @param {object} options
 * @param {string} options.wave         "sine", "triangle", "sawtooth"
 * @param {number} options.frequency    in Hz
 * @param {number} [options.endFrequency] slides to this frequency...
 * @param {number} [options.slideTime]    ...in this time, or for the whole duration
 * @param {number} options.duration     in seconds
 * @param {number} options.volume       0 to 1
 * @param {number} [options.attack]     time to reach the full volume
 * @param {number} [options.detune]     in cents
 * @param {number} [options.cutoff]     frequency of the low-pass filter
 * @param {number} [options.endCutoff]  the filter slides to this frequency
 * @param {number} [options.reverb]     amount of reverberation
 * @param {AudioNode} [options.destination] sound effects by default
 */
export function playTone(start, options) {
    if (!synth.isReady) return;
    const { wave, frequency, endFrequency, slideTime, detune = 0, duration } = options;
    const oscillator = synth.context.createOscillator();
    oscillator.type = wave;
    oscillator.detune.value = detune;
    oscillator.frequency.setValueAtTime(frequency, start);
    if (endFrequency) oscillator.frequency.exponentialRampToValueAtTime(endFrequency, start + (slideTime ?? duration));
    play(oscillator, start, { attack: 0.004, cutoff: 9000, destination: synth.effects, ...options });
}

/** Plays filtered noise: breath, explosion, cymbal. Same options as playTone, plus `filter`. */
export function playNoise(start, options) {
    if (!synth.isReady) return;
    const source = synth.context.createBufferSource();
    source.buffer = synth.noise;
    source.loop = true;
    source.loopStart = Math.random();
    play(source, start, { attack: 0.002, cutoff: 2000, destination: synth.effects, ...options });
}
