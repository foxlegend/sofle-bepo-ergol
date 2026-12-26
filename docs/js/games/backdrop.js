// SPDX-License-Identifier: GPL-2.0-or-later
// The landscape behind the games: night sky, aurora, mountains, and a cabin or a forest.
import { clamp } from "../helpers.js";
import { drawGlow, prefersCalm, stage, tracePolygon } from "./stage.js";

const STAR_COUNT = 150;
const AURORA_WIDTH = 128; // the aurora is drawn small, then enlarged: that makes it soft
const AURORA_HEIGHT = 72;

const SKY_COLORS = {
    mountains: ["#04141f", "#0c3a49", "#0a2a30"],
    forest: ["#062020", "#0f4037", "#0a2a30"],
};

const stars = Array.from({ length: STAR_COUNT }, () => ({
    x: Math.random(), // share of the width
    y: Math.random() ** 1.3 * 0.75, // more stars at the top
    size: 0.4 + Math.random() * 1.3,
    phase: Math.random() * 6,
}));

const landscape = document.createElement("canvas"); // drawn once per size
const aurora = document.createElement("canvas");
let auroraStrength = 0; // 0 to 1, follows the streak of the player

/** Makes a vertical gradient, one pixel wide: the light of a curtain of the aurora. */
function makeCurtain(color, opacity) {
    const image = document.createElement("canvas");
    image.width = 1;
    image.height = 64;
    const context = image.getContext("2d");
    const gradient = context.createLinearGradient(0, 0, 0, 64);
    gradient.addColorStop(0, `rgba(${color},0)`);
    gradient.addColorStop(0.72, `rgba(${color},${opacity})`);
    gradient.addColorStop(0.9, `rgba(${color},${opacity * 0.8})`);
    gradient.addColorStop(1, `rgba(${color},0)`);
    context.fillStyle = gradient;
    context.fillRect(0, 0, 1, 64);
    return image;
}

const curtains = [makeCurtain("230,91,184", 0.5), makeCurtain("60,120,230", 0.45), makeCurtain("47,226,166", 0.8)];

// ------------------------------------------------------------------------------------------------
// The landscape
// ------------------------------------------------------------------------------------------------

/** Draws a fir tree standing at (x, ground). */
function drawFirTree(context, x, ground, height, color) {
    context.fillStyle = color;
    for (let floor = 0; floor < 3; floor++) {
        const y = ground - height * (0.28 + floor * 0.24);
        const halfWidth = height * (0.27 - floor * 0.065);
        tracePolygon([[x, y - height * 0.28], [x + halfWidth, y + height * 0.1], [x - halfWidth, y + height * 0.1]], context);
        context.fill();
    }
    context.fillRect(x - height * 0.025, ground - height * 0.2, height * 0.05, height * 0.2);
}

/** Draws a range of mountains. Heights are shares of the stage, above a base also given as a share. */
function drawMountains(context, color, base, peaks) {
    const { width, height } = stage;
    const ridge = peaks.map((peak, rank) => [(width * rank) / (peaks.length - 1), height * (base - peak)]);
    context.fillStyle = color;
    tracePolygon([[0, height], ...ridge, [width, height]], context);
    context.fill();
}

/** Draws a deep forest with a clearing in the middle. */
function drawForest(context) {
    const { width, height } = stage;
    drawMountains(context, "#0d3a33", 0.74, [0.02, 0.1, 0.05, 0.13, 0.06, 0.14, 0.04, 0.09, 0.03]);
    for (let i = 0; i < 26; i++) {
        const x = (width * (i + 0.5)) / 26 + ((i * 37) % 17) - 8; // irregular, but always the same
        drawFirTree(context, x, height * 0.82, height * (0.2 + ((i * 53) % 10) / 70), "#0b2f29");
    }
    drawMountains(context, "#08241f", 0.84, [0.02, 0.03, 0.01, 0.02, 0.03, 0.01]);
    const nearTrees = [[0.03, 0.62], [0.1, 0.44], [0.9, 0.48], [0.975, 0.66]];
    for (const [x, size] of nearTrees) drawFirTree(context, width * x, height * 1.02, height * size, "#051915");
}

/** Draws mountains above a lake. */
function drawMountainsAndLake(context) {
    const { width, height } = stage;
    drawMountains(context, "#11434d", 0.8, [0.06, 0.2, 0.1, 0.27, 0.15, 0.3, 0.12, 0.22, 0.08, 0.24, 0.1]);
    drawMountains(context, "#0b3038", 0.86, [0.12, 0.05, 0.16, 0.08, 0.12, 0.04, 0.1, 0.17, 0.06, 0.13, 0.05]);
    for (let i = 0; i < 18; i++) {
        drawFirTree(context, width * (((i * 61) % 97) / 97), height * 0.88, height * (0.07 + ((i * 29) % 7) / 160), "#082329");
    }
    const lake = context.createLinearGradient(0, height * 0.86, 0, height);
    lake.addColorStop(0, "#0d3d44");
    lake.addColorStop(1, "#051a1f");
    context.fillStyle = lake;
    context.fillRect(0, height * 0.87, width, height * 0.13);
}

/** Returns where the cabin stands: its center, its ground, and its unit of length. */
export function cabinPlace() {
    return { x: stage.width / 2, ground: stage.height * 0.885, unit: Math.min(stage.width, stage.height * 1.6) / 40 };
}

/** Draws the cabin to protect, on its island. */
function drawCabin(context) {
    const { x, ground, unit } = cabinPlace();
    const at = (dx, dy) => [x + unit * dx, ground + unit * dy];
    const fillBox = (color, dx, dy, width, height) => {
        context.fillStyle = color;
        context.fillRect(...at(dx, dy), unit * width, unit * height);
    };

    context.fillStyle = "#061b20"; // island
    context.beginPath();
    context.ellipse(...at(0, 0.7), unit * 7, unit * 1.3, 0, 0, 2 * Math.PI);
    context.fill();

    fillBox("#3a2528", -2, -2, 4, 2.3); // walls, the right one in the shade
    fillBox("#2a1a1f", 0.4, -2, 1.6, 2.3);
    context.fillStyle = "#d5f3ee"; // snow on the roof
    tracePolygon([at(-2.7, -1.8), at(0, -3.9), at(2.7, -1.8), at(2.2, -1.65), at(0, -3.3), at(-2.2, -1.65)], context);
    context.fill();
    fillBox("#ffd27a", -1.3, -1.35, 0.95, 0.85); // windows
    fillBox("#ffd27a", 0.75, -1.35, 0.8, 0.85);
    fillBox("#3a2528", -0.87, -1.35, 0.1, 0.85);
    drawFirTree(context, x - unit * 4.6, ground + unit * 0.4, unit * 4.6, "#06191d");
    drawFirTree(context, x + unit * 4.4, ground + unit * 0.4, unit * 3.8, "#06191d");
}

/**
 * Prepares the landscape. Call it when the size or the game changes.
 *
 * @param {object} options
 * @param {boolean} options.isForest forest, or mountains above a lake
 * @param {boolean} options.hasCabin
 */
export function prepareLandscape({ isForest, hasCabin }) {
    landscape.width = stage.width * stage.pixelRatio;
    landscape.height = stage.height * stage.pixelRatio;
    const context = landscape.getContext("2d");
    context.scale(stage.pixelRatio, stage.pixelRatio);
    if (isForest) drawForest(context);
    else drawMountainsAndLake(context);
    if (hasCabin) drawCabin(context);
}

// ------------------------------------------------------------------------------------------------
// The sky
// ------------------------------------------------------------------------------------------------

/** Draws the background and the stars. */
function drawStarrySky(time, isForest) {
    const { context, width, height } = stage;
    const [top, middle, bottom] = SKY_COLORS[isForest ? "forest" : "mountains"];
    const sky = context.createLinearGradient(0, 0, 0, height);
    sky.addColorStop(0, top);
    sky.addColorStop(0.65, middle);
    sky.addColorStop(1, bottom);
    context.fillStyle = sky;
    context.fillRect(0, 0, width, height);

    context.save();
    context.fillStyle = "#e8fff8";
    for (const star of stars) {
        context.globalAlpha = 0.35 + 0.4 * Math.abs(Math.sin(time * 0.6 + star.phase));
        context.fillRect(star.x * width, star.y * height, star.size, star.size);
    }
    context.restore();
}

/** Draws the aurora, stronger when the player does well. */
function drawAurora(time, isForest) {
    aurora.width = AURORA_WIDTH; // also erases the previous picture
    aurora.height = AURORA_HEIGHT;
    const context = aurora.getContext("2d");
    const phase = prefersCalm.matches ? 3 : time;
    const brightness = isForest ? 0.22 : 0.42 + auroraStrength * 0.4;
    context.globalCompositeOperation = "lighter";
    curtains.forEach((curtain, rank) => {
        for (let x = 0; x < AURORA_WIDTH; x++) {
            const wave = Math.sin(x * 0.045 + phase * (0.22 + rank * 0.07) + rank * 2) + 0.5 * Math.sin(x * 0.11 - phase * 0.31 + rank);
            const fold = 0.55 + 0.45 * Math.sin(x * 0.33 + phase * 0.9 + rank * 3 + wave * 2);
            const bottom = AURORA_HEIGHT * (0.42 + rank * 0.05) + wave * 8;
            const length = 26 + 13 * Math.sin(x * 0.07 + phase * 0.27 + rank) + auroraStrength * 12;
            context.globalAlpha = clamp(fold * brightness, 0, 1);
            context.drawImage(curtain, x, bottom - length, 1, length);
        }
    });
    stage.context.save();
    stage.context.globalCompositeOperation = "lighter";
    stage.context.drawImage(aurora, 0, 0, stage.width, stage.height);
    stage.context.restore();
}

/** Draws the moon. */
function drawMoon() {
    const { context, width, height } = stage;
    const [x, y, radius] = [width * 0.86, height * 0.16, Math.min(width, height) * 0.038];
    drawGlow(x, y, radius * 4, "210,255,240", 0.35);
    context.fillStyle = "#f4fff6";
    context.beginPath();
    context.arc(x, y, radius, 0, 2 * Math.PI);
    context.fill();
}

/** Makes the aurora follow the streak of the player, smoothly. */
export function updateBackdrop(elapsed, streak) {
    auroraStrength += (clamp(streak / 30, 0, 1) - auroraStrength) * elapsed * 1.5;
}

/** Draws the sky and the landscape. */
export function drawBackdrop(time, isForest) {
    drawStarrySky(time, isForest);
    drawAurora(time, isForest);
    drawMoon();
    stage.context.drawImage(landscape, 0, 0, stage.width, stage.height);
}
