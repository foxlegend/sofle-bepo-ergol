// SPDX-License-Identifier: GPL-2.0-or-later
// The two languages of the site. Every text lives in js/locales.
import { ENGLISH } from "./locales/en.js";
import { FRENCH } from "./locales/fr.js";
import { readStored, writeStored } from "./storage.js";

const LOCALES = { en: ENGLISH, fr: FRENCH };
const STORAGE_KEY = "sofle-language";

/** Functions to call when the language changes. */
const listeners = [];

let current = chooseLanguage();

/** Picks the language: the one in the address (?lang=fr), the last one used, or the browser's. */
function chooseLanguage() {
    const wished = [new URLSearchParams(location.search).get("lang"), readStored(STORAGE_KEY, null), navigator.language.slice(0, 2)];
    return wished.find((language) => language in LOCALES) ?? "en";
}

/** Returns the current language, "en" or "fr". */
export function language() {
    return current;
}

/** Switches to a language and redraws the page. */
export function setLanguage(next) {
    current = next;
    writeStored(STORAGE_KEY, next);
    const address = new URL(location.href);
    address.searchParams.set("lang", next);
    history.replaceState(null, "", address);
    translatePage();
    for (const listener of listeners) listener();
}

/** Registers a function to call after each change of language. */
export function onLanguageChange(listener) {
    listeners.push(listener);
}

/**
 * Returns a text, or whatever the locales store under a key such as "trainer.accuracy".
 * `{name}` in the text is replaced with `values.name`.
 */
export function translate(key, values = {}) {
    const found = key.split(".").reduce((node, part) => node?.[part], LOCALES[current]);
    if (found === undefined) throw new Error(`Missing translation: ${key}`);
    return typeof found === "string" ? found.replace(/\{(\w+)\}/g, (_, name) => values[name]) : found;
}

/** Returns the singular or the plural of a text stored as [singular, plural]. */
export function translateCount(key, count) {
    const [singular, plural] = translate(key);
    return (count > 1 ? plural : singular).replace("{count}", formatNumber(count));
}

/** Writes a number the way the language does. */
export function formatNumber(value, decimals = 0) {
    return value.toLocaleString(current, { minimumFractionDigits: decimals, maximumFractionDigits: decimals });
}

/** Writes a percentage the way the language does. */
export function formatPercent(share, decimals = 0) {
    return share.toLocaleString(current, { style: "percent", minimumFractionDigits: decimals, maximumFractionDigits: decimals });
}

/**
 * Fills the elements of the page that carry a text key:
 * data-text for the content, data-label for screen readers, data-hint for empty fields.
 */
export function translatePage() {
    document.documentElement.lang = current;
    document.title = translate("site.title");
    for (const element of document.querySelectorAll("[data-text]")) element.innerHTML = translate(element.dataset.text);
    for (const element of document.querySelectorAll("[data-label]")) element.setAttribute("aria-label", translate(element.dataset.label));
    for (const element of document.querySelectorAll("[data-hint]")) element.placeholder = translate(element.dataset.hint);
    for (const image of document.querySelectorAll("[data-image]")) {
        image.src = `images/${current}/${image.dataset.image}`;
        image.alt = translate(image.dataset.alt);
    }
}
