// SPDX-License-Identifier: GPL-2.0-or-later
// Draws the keyboard, as two SVG images.
import { KEYS } from "./data/keyboard.js";
import { byId, escapeHtml } from "./helpers.js";
import { translate } from "./i18n.js";
import { BUMPED_KEYS } from "./keymap.js";

const UNIT = 50; // size of a key, in the units of the drawing
const GAP = 4;
const VIEW_BOX = `-4 -4 ${7 * UNIT + 8} ${5.8 * UNIT + 8}`;

/**
 * What to draw on a key.
 *
 * @typedef {object} KeyFace
 * @property {string} role     class of the key in trainer.css: "plain", "letter", "home", "wanted"...
 * @property {string} [label]  text at the center; "\n" separates two lines
 * @property {string} [corner] small text in the top right corner
 */

/** Draws a label of one or two lines, centered on the key. */
function drawLabel(label, x, y) {
    const lines = label.split("\n");
    const longest = Math.max(...lines.map((line) => [...line].length));
    const size = longest === 1 ? 23 : longest <= 6 ? 12.5 : 10.5;
    const firstLine = y - ((lines.length - 1) * size * 1.1) / 2 + size * 0.35;
    return lines
        .map((line, rank) => `<text x="${x}" y="${firstLine + rank * size * 1.1}" font-size="${size}">${escapeHtml(line)}</text>`)
        .join("");
}

/** Draws a key. */
function drawKey(key, { role, label = "", corner = "" }) {
    const { x: column, y: row, height } = KEYS[key];
    const x = column * UNIT + GAP / 2;
    const y = row * UNIT + GAP / 2;
    const width = UNIT - GAP;
    const drawnHeight = height * UNIT - GAP;
    const cornerText = corner ? `<text x="${x + 36}" y="${y + 14}" font-size="13" opacity=".75">${escapeHtml(corner)}</text>` : "";
    const bump = BUMPED_KEYS.includes(key) ? `<path d="M${x + 15} ${y + 41}h16"/>` : "";
    const labelText = label ? drawLabel(label, x + width / 2, y + drawnHeight / 2 + (corner ? 4 : 0)) : "";
    return `<g class="key ${role}" data-key="${key}"><rect x="${x}" y="${y}" width="${width}" height="${drawnHeight}" rx="8"/>${labelText}${cornerText}${bump}</g>`;
}

/**
 * Draws the keyboard on the page.
 *
 * @param {(key: number) => KeyFace} faceOf what to draw on each key
 * @param {boolean} [isPointable]          tells that the user must point at a key
 */
export function drawKeyboard(faceOf, isPointable = false) {
    const container = byId("keyboard");
    container.classList.toggle("pointable", isPointable);
    container.innerHTML = translate("trainer.half")
        .map((name, half) => {
            const keys = KEYS.map((key, rank) => ({ ...key, rank })).filter((key) => key.isRight === Boolean(half) && !key.isEncoder);
            const drawing = keys.map(({ rank }) => drawKey(rank, faceOf(rank))).join("");
            return `<svg viewBox="${VIEW_BOX}" role="img" aria-label="${escapeHtml(name)}">${drawing}</svg>`;
        })
        .join("");
}

/** Calls a function with the key the user points at. */
export function onKeyPointed(listener) {
    byId("keyboard").addEventListener("click", (event) => {
        const key = event.target.closest("[data-key]");
        if (key) listener(Number(key.dataset.key));
    });
}
