// SPDX-License-Identifier: GPL-2.0-or-later
// Starts the site: language, navigation between the pages, and what each page needs.
import { hideGames, redrawGames, setUpGames, showGames } from "./games/games.js";
import { byId } from "./helpers.js";
import { language, onLanguageChange, setLanguage, translatePage } from "./i18n.js";
import { drawPages } from "./pages.js";
import { openCourse, redrawTrainer, setUpTrainer } from "./trainer.js";
import { COURSES } from "./data/lessons.js";

const PAGES = ["home", "bepo", "ergol", "layers", "games", "analysis"];

let currentPage = "";

/** Shows the page named after the # of the address. */
function openPage() {
    const wanted = location.hash.slice(1);
    currentPage = PAGES.includes(wanted) ? wanted : "home";
    for (const element of document.querySelectorAll("[data-page]")) {
        element.hidden = !element.dataset.page.split(" ").includes(currentPage);
    }
    for (const link of document.querySelectorAll("nav a")) {
        if (link.hash === `#${currentPage}`) link.setAttribute("aria-current", "page");
        else link.removeAttribute("aria-current");
    }
    if (currentPage in COURSES) openCourse(currentPage);
    if (currentPage === "games") showGames();
    else hideGames();
    scrollTo(0, 0);
}

/** Redraws what the translation of the page does not cover. */
function redraw() {
    drawPages();
    redrawGames();
    if (currentPage in COURSES) redrawTrainer();
}

translatePage();
drawPages();
setUpTrainer();
setUpGames();
openPage();

onLanguageChange(redraw);
addEventListener("hashchange", openPage);
byId("language-switch").addEventListener("click", () => setLanguage(language() === "en" ? "fr" : "en"));
