// SPDX-License-Identifier: GPL-2.0-or-later
// The prose of the site: lists, plans and charts, filled from the locales and the analysis.
import { ANALYSIS } from "./data/analysis.js";
import { KEYS, LAYOUTS } from "./data/keyboard.js";
import { byId } from "./helpers.js";
import { formatNumber, formatPercent, language, translate } from "./i18n.js";
import { LEVEL } from "./keymap.js";

/** Measures of the analysis page, with the value that fills the whole width of the chart. */
const GAINS = { same_finger: 0.07, left_index_load: 0.26, right_little_finger_load: 0.26, inward_rolls: 0.26 };
const LOSSES = { alternation: 0.72, redirections: 0.13, lateral_stretches: 0.13, with_modifier: 0.27 };

/** Fills every element that has a data attribute, with what a function makes of the text it names. */
function fill(attribute, makeContent) {
    for (const element of document.querySelectorAll(`[data-${attribute}]`)) {
        element.innerHTML = translate(element.dataset[attribute]).map(makeContent).join("");
    }
}

/** Shows how the eight resting keys change from bépo to Ergo-L. */
function drawHomeRowChanges() {
    const homeKeys = KEYS.map((key, rank) => rank).filter((rank) => KEYS[rank].isHome);
    const letterOf = (layout, key) => LAYOUTS[layout].levels[key][LEVEL.PLAIN].toUpperCase();
    byId("home-row-changes").innerHTML = homeKeys
        .map((key) => {
            const [before, after] = [letterOf("bepo", key), letterOf("ergol", key)];
            return `<div class="${before === after ? "unchanged" : ""}"><span>${before}</span><b>${after}</b></div>`;
        })
        .join("");
}

/** Shows how many times fewer same-finger pairs Ergo-L needs. */
function drawHeadline() {
    byId("analysis-headline").innerHTML = Object.entries(ANALYSIS)
        .map(([corpus, { bepo, ergol }]) => {
            const ratio = bepo.same_finger / ergol.same_finger;
            const percents = { before: formatPercent(bepo.same_finger, 1), after: formatPercent(ergol.same_finger, 1) };
            const rounded = formatNumber(ratio, Math.abs(ratio - Math.round(ratio)) < 0.3 && ratio > 2 ? 0 : 1);
            return `<div><div class="headline-number">÷ ${rounded}</div><p>${translate(`analysis.headline.${corpus}`, percents)}</p></div>`;
        })
        .join("");
}

/** Draws the chart of a measure: two bars per corpus. */
function drawChart([measure, fullWidth]) {
    const [title, explanation] = translate(`analysis.measures.${measure}`);
    const rows = Object.entries(ANALYSIS).map(([corpus, results]) => {
        const bars = Object.entries(results).map(([layout, measures]) => {
            const share = (measures[measure] / fullWidth).toFixed(3);
            return `<div class="bar ${layout}" style="--share:${share}">${formatPercent(measures[measure], 1)}</div>`;
        });
        return `<div class="chart-row"><span>${translate(`analysis.corpora.${corpus}`)}</span><div>${bars.join("")}</div></div>`;
    });
    return `<section><h3>${title}</h3><p>${explanation}</p>${rows.join("")}</section>`;
}

/** Points the links to the cheat sheets of the current language. */
function linkSheets() {
    for (const link of document.querySelectorAll("[data-sheet]")) link.href = `print/${language()}/${link.dataset.sheet}.pdf`;
}

/** Fills everything that is not a plain text. Call it at each change of language. */
export function drawPages() {
    fill("columns", ([title, text]) => `<div><h3>${title}</h3><p>${text}</p></div>`);
    fill("plan", ([when, what, how]) => `<div><b>${when}</b><span>${what}</span><span>${how}</span></div>`);
    fill("list", (item) => `<li>${item}</li>`);
    drawHomeRowChanges();
    drawHeadline();
    byId("analysis-gains").innerHTML = Object.entries(GAINS).map(drawChart).join("");
    byId("analysis-losses").innerHTML = Object.entries(LOSSES).map(drawChart).join("");
    linkSheets();
}
