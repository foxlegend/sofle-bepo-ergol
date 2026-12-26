// SPDX-License-Identifier: GPL-2.0-or-later
// The canvas every game draws on, and a few drawing tools.
import { byId } from "../helpers.js";

export const KEY_FONT = '"Red Hat Mono", ui-monospace, monospace';
export const TITLE_FONT = '"Red Hat Display", system-ui, sans-serif';

const MAX_PIXEL_RATIO = 2; // beyond, nobody sees the difference and slow machines suffer
const GLOW_SIZE = 64; // pixels of the images that serve as glows

const canvas = byId("game-canvas");

/** The surface of the game. Sizes are in CSS pixels. */
export const stage = {
    context: canvas.getContext("2d"),
    width: 800,
    height: 500,
    pixelRatio: 1,
};

/** Tells whether the user asked for less movement. */
export const prefersCalm = matchMedia("(prefers-reduced-motion: reduce)");

/** Follows the size of the page. Returns true if it changed. */
export function resizeStage() {
    const { width, height } = byId("stage").getBoundingClientRect();
    if (!width) return false; // the games are hidden
    const pixelRatio = Math.min(MAX_PIXEL_RATIO, devicePixelRatio || 1);
    const pixelWidth = Math.round(width * pixelRatio);
    const pixelHeight = Math.round(height * pixelRatio);
    if (canvas.width === pixelWidth && canvas.height === pixelHeight && stage.width === width) return false;
    Object.assign(canvas, { width: pixelWidth, height: pixelHeight });
    Object.assign(stage, { width, height, pixelRatio });
    return true;
}

const glows = new Map();

/** Returns the image of a round glow. Drawing an image is much faster than drawing a gradient. */
function glowImage(color) {
    if (glows.has(color)) return glows.get(color);
    const image = document.createElement("canvas");
    image.width = image.height = GLOW_SIZE;
    const context = image.getContext("2d");
    const center = GLOW_SIZE / 2;
    const gradient = context.createRadialGradient(center, center, 0, center, center, center);
    gradient.addColorStop(0, `rgba(${color},1)`);
    gradient.addColorStop(0.25, `rgba(${color},.5)`);
    gradient.addColorStop(1, `rgba(${color},0)`);
    context.fillStyle = gradient;
    context.fillRect(0, 0, GLOW_SIZE, GLOW_SIZE);
    glows.set(color, image);
    return image;
}

/** Draws light: colors add up. `color` is "red,green,blue". */
export function drawGlow(x, y, radius, color, opacity = 1) {
    const { context } = stage;
    context.save();
    context.globalAlpha = opacity;
    context.globalCompositeOperation = "lighter";
    context.drawImage(glowImage(color), x - radius, y - radius, 2 * radius, 2 * radius);
    context.restore();
}

/** Traces a rectangle with round corners, to be filled or stroked. */
export function traceRoundedRectangle(x, y, width, height, radius = height / 2) {
    stage.context.beginPath();
    stage.context.roundRect(x, y, width, height, radius);
}

/** Traces a line through points given as [x, y], to be filled or stroked. */
export function tracePolygon(points, context = stage.context) {
    context.beginPath();
    for (const [x, y] of points) context.lineTo(x, y);
    context.closePath();
}

/**
 * Writes a text.
 *
 * @param {object} [options]
 * @param {number} [options.size]     in pixels
 * @param {number} [options.weight]
 * @param {string} [options.font]     KEY_FONT or TITLE_FONT
 * @param {string} [options.color]
 * @param {string} [options.align]    "left", "center" or "right"
 * @param {number} [options.opacity]
 */
export function drawText(text, x, y, options = {}) {
    const { size = 20, weight = 900, font = TITLE_FONT, color = "#fff", align = "center", opacity = 1 } = options;
    const { context } = stage;
    context.save();
    context.font = `${weight} ${size}px ${font}`;
    context.textAlign = align;
    context.textBaseline = "middle";
    context.fillStyle = color;
    context.globalAlpha *= opacity;
    context.fillText(text, x, y);
    context.restore();
}

/** Returns the width of a character of the key font, at a given size. */
export function characterWidth(size, weight = 600) {
    const { context } = stage;
    context.save();
    context.font = `${weight} ${size}px ${KEY_FONT}`;
    const { width } = context.measureText("m");
    context.restore();
    return width;
}
