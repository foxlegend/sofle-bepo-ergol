// SPDX-License-Identifier: GPL-2.0-or-later
// What makes the games lively: sparks, rings, short messages and shakes.
import { clamp, randomBetween } from "../helpers.js";
import { drawGlow, drawText, prefersCalm, stage } from "./stage.js";

const MAX_SPARKS = 480;
const SPARK_GRAVITY = 120; // pixels per second squared
const AIR_RESISTANCE = 1.6;

let sparks = [];
let rings = [];
let messages = [];
let shake = 0; // 0 to 1

/** Forgets everything, before a new game. */
export function clearEffects() {
    sparks = [];
    rings = [];
    messages = [];
    shake = 0;
}

/** Throws sparks in every direction. `color` is "red,green,blue". */
export function burst(x, y, count, color, speed = 240, lifetime = 0.8) {
    const wanted = prefersCalm.matches ? count / 4 : count;
    for (let i = 0; i < wanted && sparks.length < MAX_SPARKS; i++) {
        const direction = randomBetween(0, 2 * Math.PI);
        const velocity = speed * randomBetween(0.2, 1.2);
        sparks.push({
            x,
            y,
            speedX: Math.cos(direction) * velocity,
            speedY: Math.sin(direction) * velocity,
            life: lifetime * randomBetween(0.5, 1.2),
            lifetime,
            color,
            radius: randomBetween(2, 6),
            gravity: SPARK_GRAVITY,
        });
    }
}

/** Leaves a spark behind something that falls. */
export function addTrailSpark(x, y, color) {
    if (sparks.length > 300) return; // keep some for the explosions
    const spark = { x, y, speedX: randomBetween(-12, 12), speedY: randomBetween(-60, -20), life: 0.5, lifetime: 0.5, color };
    sparks.push({ ...spark, radius: randomBetween(1, 3), gravity: -30 });
}

/** Draws a ring that widens. */
export function addRing(x, y, radius, color) {
    rings.push({ x, y, radius, color, life: 1 });
}

/** Shows a message that rises and fades. */
export function addMessage(text, x, y, color = "#fff", size = 22) {
    messages.push({ text, x, y, color, size, life: 1 });
}

/** Shakes the picture. Strength goes from 0 to 1. */
export function shakeStage(strength) {
    shake = Math.max(shake, strength);
}

/** Moves everything forward by `elapsed` seconds. */
export function updateEffects(elapsed) {
    for (const spark of sparks) {
        const slowdown = 1 - AIR_RESISTANCE * elapsed;
        spark.life -= elapsed;
        spark.x += spark.speedX * elapsed;
        spark.y += spark.speedY * elapsed;
        spark.speedX *= slowdown;
        spark.speedY = spark.speedY * slowdown + spark.gravity * elapsed;
    }
    for (const ring of rings) ring.life -= elapsed * 1.8;
    for (const message of messages) {
        message.life -= elapsed * 1.1;
        message.y -= 34 * elapsed;
    }
    const isAlive = ({ life }) => life > 0;
    sparks = sparks.filter(isAlive);
    rings = rings.filter(isAlive);
    messages = messages.filter(isAlive);
    shake = Math.max(0, shake - elapsed * 2.4);
}

/** Moves the picture before it is drawn, if something shakes it. */
export function applyShake(time) {
    const amplitude = prefersCalm.matches ? 0 : shake * shake * 9;
    stage.context.translate(Math.sin(time * 61) * amplitude, Math.cos(time * 47) * amplitude);
}

/** Draws a ring: thinner and fainter as it widens. */
function drawRing({ x, y, radius, color, life }) {
    const { context } = stage;
    context.save();
    context.globalCompositeOperation = "lighter";
    context.globalAlpha = life * 0.8;
    context.strokeStyle = `rgb(${color})`;
    context.lineWidth = 1 + 7 * life;
    context.beginPath();
    context.arc(x, y, radius * (1 - life ** 2.4), 0, 2 * Math.PI);
    context.stroke();
    context.restore();
}

/** Draws everything, above the game. */
export function drawEffects() {
    for (const { x, y, radius, color, life, lifetime } of sparks) {
        const strength = clamp(life / lifetime, 0, 1);
        drawGlow(x, y, radius * (1 + strength) * 1.6, color, strength);
    }
    rings.forEach(drawRing);
    for (const { text, x, y, color, size, life } of messages) drawText(text, x, y, { size, color, opacity: Math.min(1, life * 1.8) });
}
