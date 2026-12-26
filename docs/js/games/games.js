// SPDX-License-Identifier: GPL-2.0-or-later
// Runs the games: choice, options, start, pause, end, and the drawing loop.
//
// A game is a class with this shape:
//   new Game(score)      starts a game
//   update(elapsed)      moves everything forward by some seconds
//   type(character)      handles a typed character
//   cancel()             handles Backspace
//   draw(time)           draws the game above the landscape
//   isOver               true when the game has ended
//   isWaiting            true while typing must be ignored (optional)
//   ownResult()          the [label, value] this game adds to the results
//   static isForest, hasCabin: which landscape it needs
import { byId, escapeHtml, topCharacters } from "../helpers.js";
import { formatNumber, formatPercent, translate, translateCount } from "../i18n.js";
import { ErgolEmulator } from "../keymap.js";
import { addSession, bestScore, submitScore } from "../progress.js";
import { nextLessonRank } from "../trainer.js";
import { drawBackdrop, prepareLandscape, updateBackdrop } from "./backdrop.js";
import { applyShake, clearEffects, drawEffects, updateEffects } from "./effects.js";
import { Fireflies } from "./fireflies.js";
import { chosenLetterSet, letterSets } from "./letter-sets.js";
import { Meteors } from "./meteors.js";
import { setMusicLevel, stopMusic } from "./music.js";
import { addPlayingTime, preferences, savePreferences } from "./preferences.js";
import { Rhythm } from "./rhythm.js";
import { Score } from "./score.js";
import { sounds } from "./sounds.js";
import { drawText, resizeStage, stage } from "./stage.js";
import { applyVolumes, resumeAudio, startAudio, suspendAudio } from "./synth.js";

const GAMES = { meteors: Meteors, rhythm: Rhythm, fireflies: Fireflies };
const STATE = { MENU: "menu", PLAYING: "playing", PAUSED: "paused", ENDED: "ended" };
const LONGEST_STEP = 0.05; // seconds: after a freeze, the game goes on without a jump
const ADVISED_TIME = 20 * 60; // seconds of play before a break is advised
const RESTART_DELAY = 900; // ms: an Enter typed in haste must not skip the results

const emulator = new ErgolEmulator();

let state = STATE.MENU;
let game = null;
let score = new Score();
let playedTime = 0; // seconds
let endTime = 0; // ms
let isVisible = false;
let animation = 0; // identifier given by requestAnimationFrame, 0 when stopped
let previousFrame = 0; // ms

// ------------------------------------------------------------------------------------------------
// Panels above the game
// ------------------------------------------------------------------------------------------------

/** Shows a panel, or hides it when the content is empty. */
function showPanel(content) {
    byId("game-panel").innerHTML = content;
    byId("game-panel").hidden = !content;
    byId("game-pause").disabled = ![STATE.PLAYING, STATE.PAUSED].includes(state);
    byId("game-pause").textContent = translate(state === STATE.PAUSED ? "games.resume" : "games.pause");
}

/** Returns the main button of a panel. */
function actionButton(action, label) {
    return `<button data-action="${action}">${translate(label)}</button>`;
}

/** Returns the name under which the best score is kept: one per set of options. */
function recordName() {
    const { game: name, layout, letterSets: sets, pace } = preferences;
    return [name, layout, sets[layout] ?? 0, pace].join(":");
}

/** Shows the rules and the best score. */
function showMenu() {
    stopMusic();
    clearEffects();
    state = STATE.MENU;
    game = null;
    score = new Score();
    const best = bestScore(recordName());
    const record = best ? `<p>${translate("games.record", { score: `<b>${formatNumber(best)}</b>` })}</p>` : "";
    showPanel(`
        <h2>${translate(`games.${preferences.game}.name`)}</h2>
        <p>${translate(`games.${preferences.game}.rules`)}</p>
        ${record}
        ${actionButton("play", "games.play")}
        <p class="small">${translate("games.soundAdvice")}</p>`);
}

/** Shows the pause panel. */
function showPausePanel() {
    showPanel(`<h2>${translate("games.paused")}</h2><p>${translate("games.pauseAdvice")}</p>${actionButton("resume", "games.resume")}`);
}

/** Shows the results. */
function showResults(isRecord, secondsToday) {
    const results = [
        [translate("games.points"), formatNumber(score.points)],
        [translate("games.accuracy"), formatPercent(score.accuracy / 100)],
        game.ownResult(),
        [translate("games.bestStreak"), score.bestStreak],
    ];
    if (preferences.layout === "ergol") results.push([translate("games.bepoReflexes"), score.bepoReflexes]);

    const usualTitle = preferences.game === "meteors" ? translateCount("games.cabinHeld", game.wave) : translate("games.wellDone");
    const missed = topCharacters(score.roundedMistakes(), 4).filter((character) => character.trim());
    const letters = `<b>${escapeHtml(missed.join("  "))}</b>`;
    showPanel(`
        <h2>${isRecord ? translate("games.newRecord") : usualTitle}</h2>
        <dl>${results.map(([label, value]) => `<div><dt>${label}</dt><dd>${value}</dd></div>`).join("")}</dl>
        ${missed.length ? `<p>${translate("games.toReview", { letters })}</p>` : ""}
        ${secondsToday > ADVISED_TIME ? `<p>${translate("games.restAdvice")}</p>` : ""}
        ${actionButton("play", "games.playAgain")}`);
}

// ------------------------------------------------------------------------------------------------
// Course of a game
// ------------------------------------------------------------------------------------------------

/** Puts the cursor in the invisible field that receives the typing. */
function focusField() {
    byId("game-field").focus({ preventScroll: true });
}

/** Starts a game. */
async function play() {
    await startAudio(); // browsers only allow sound after a click or a key press
    clearEffects();
    setMusicLevel(0);
    emulator.reset();
    byId("game-field").value = "";
    playedTime = 0;
    score = new Score();
    game = new GAMES[preferences.game](score);
    state = STATE.PLAYING;
    showPanel("");
    focusField();
}

/** Stops everything for a moment. */
function pause() {
    if (state !== STATE.PLAYING) return;
    state = STATE.PAUSED;
    suspendAudio();
    showPausePanel();
}

/** Goes on after a pause. */
function resume() {
    if (state !== STATE.PAUSED) return;
    state = STATE.PLAYING;
    resumeAudio();
    showPanel("");
    focusField();
}

/** Pauses or resumes. */
function togglePause() {
    if (state === STATE.PLAYING) pause();
    else resume();
}

/** Ends the game: saves the result and shows it. */
function finish() {
    state = STATE.ENDED;
    endTime = performance.now();
    stopMusic();
    sounds.ending();
    const wordsPerMinute = score.rightKeystrokes / 5 / (playedTime / 60);
    const speed = preferences.game === "fireflies" ? 0 : wordsPerMinute; // fireflies do not measure the speed
    const mistakes = score.roundedMistakes();
    addSession({ course: preferences.layout, lesson: `game-${preferences.game}`, accuracy: score.accuracy, speed, mistakes });
    const isRecord = submitScore(recordName(), score.points);
    if (isRecord) sounds.gold();
    showResults(isRecord, addPlayingTime(playedTime));
}

// ------------------------------------------------------------------------------------------------
// Typing
// ------------------------------------------------------------------------------------------------

/** Gives a character to the game. Typographic variants count as the plain character. */
function typeCharacter(character) {
    if (state !== STATE.PLAYING || game.isWaiting) return;
    const variants = { "’": "'", "\u00a0": " ", "\u202f": " " };
    game.type(variants[character] ?? character);
}

/** Reads and empties the field. */
function readField() {
    const field = byId("game-field");
    const characters = [...field.value];
    field.value = "";
    characters.forEach(typeCharacter);
}

/** Handles the keys that type nothing, and the emulation of Ergo-L. */
function handleKey(event) {
    const actions = {
        Escape: togglePause,
        Backspace: () => game?.cancel(),
        Enter: () => {
            const mayRestart = state === STATE.MENU || (state === STATE.ENDED && performance.now() - endTime > RESTART_DELAY);
            if (state === STATE.PAUSED) resume();
            else if (mayRestart) play();
        },
    };
    if (event.key in actions) {
        event.preventDefault();
        actions[event.key]();
        return;
    }
    if (!preferences.emulatesErgol || preferences.layout !== "ergol") return;
    const character = emulator.convert(event);
    if (character === undefined) return;
    event.preventDefault();
    if (character) typeCharacter(character);
}

// ------------------------------------------------------------------------------------------------
// Options
// ------------------------------------------------------------------------------------------------

/** Prepares the landscape of the chosen game. */
function prepareStage() {
    prepareLandscape(GAMES[preferences.game]);
}

/** Chooses a first set of letters: in Ergo-L, the one of the lesson in progress. */
function chooseFirstLetterSet() {
    const { layout, letterSets: chosen } = preferences;
    if (chosen[layout] !== undefined) return;
    const lastWordSet = letterSets(layout).length - 2; // the last one is made of signs
    chosen[layout] = layout === "ergol" ? Math.min(nextLessonRank("ergol"), lastWordSet) : 0;
}

/** Shows the choices of the player, and hides the options a game does not use. */
function showOptions() {
    chooseFirstLetterSet();
    const { game: name, layout } = preferences;
    for (const button of document.querySelectorAll("#game-choice button")) {
        button.setAttribute("aria-pressed", button.dataset.game === name);
    }
    byId("game-letters").innerHTML = letterSets(layout)
        .map((set, rank) => `<option value="${rank}">${escapeHtml(set.name)}</option>`)
        .join("");
    byId("game-layout").value = layout;
    byId("game-letters").value = preferences.letterSets[layout];
    byId("game-language").value = preferences.language;
    byId("game-pace").value = preferences.pace;
    byId("game-emulate").checked = preferences.emulatesErgol;
    byId("music-volume").value = preferences.musicVolume;
    byId("effects-volume").value = preferences.effectsVolume;
    byId("sound-offset").value = preferences.soundOffset;
    byId("sound-offset-value").textContent = `${preferences.soundOffset} ms`;

    const usesWords = name !== "fireflies" && !(name === "meteors" && chosenLetterSet().isCode);
    byId("game-language").hidden = !usesWords;
    byId("game-emulate-option").hidden = layout !== "ergol";
    byId("sound-offset-option").hidden = name !== "rhythm";
}

/** Saves a change of the options and goes back to the menu. */
function applyChoice(change) {
    change();
    savePreferences();
    showOptions();
    prepareStage();
    showMenu();
}

/** Connects the options. */
function setUpOptions() {
    byId("game-choice").addEventListener("click", (event) => {
        const button = event.target.closest("button");
        if (button) applyChoice(() => (preferences.game = button.dataset.game));
    });
    const choices = {
        "game-layout": (value) => (preferences.layout = value),
        "game-letters": (value) => (preferences.letterSets[preferences.layout] = Number(value)),
        "game-language": (value) => (preferences.language = value),
        "game-pace": (value) => (preferences.pace = Number(value)),
    };
    for (const [id, change] of Object.entries(choices)) {
        byId(id).addEventListener("change", (event) => applyChoice(() => change(event.target.value)));
    }
    byId("game-emulate").addEventListener("change", (event) => {
        preferences.emulatesErgol = event.target.checked;
        savePreferences();
    });
    const sliders = { "music-volume": "musicVolume", "effects-volume": "effectsVolume", "sound-offset": "soundOffset" };
    for (const [id, name] of Object.entries(sliders)) {
        byId(id).addEventListener("input", (event) => {
            preferences[name] = Number(event.target.value);
            byId("sound-offset-value").textContent = `${preferences.soundOffset} ms`;
            applyVolumes();
            savePreferences();
        });
    }
}

/** Enters or leaves the full screen. */
async function toggleFullScreen() {
    try {
        if (document.fullscreenElement) await document.exitFullscreen();
        else await byId("stage").requestFullscreen();
        if (state === STATE.PLAYING) focusField();
    } catch {
        byId("game-full-screen").textContent = translate("games.noFullScreen"); // some phones do not have it
    }
}

// ------------------------------------------------------------------------------------------------
// Drawing loop
// ------------------------------------------------------------------------------------------------

/** Draws the points and the streak. */
function drawScore() {
    drawText(formatNumber(score.points), 18, 28, { size: 26, align: "left" });
    if (score.streak < 2) return;
    const multiplier = score.multiplier > 1 ? `  ×${score.multiplier}` : "";
    const streak = translate("games.streak", { count: score.streak });
    drawText(`${streak}${multiplier}`, 18, 56, { size: 18, align: "left", color: "#ffc6e6" });
}

/** Draws a picture, and asks for the next one. */
function drawFrame(now) {
    animation = isVisible ? requestAnimationFrame(drawFrame) : 0;
    const elapsed = Math.min(LONGEST_STEP, (now - previousFrame) / 1000);
    const time = now / 1000;
    previousFrame = now;

    if (state === STATE.PLAYING) {
        playedTime += elapsed;
        game.update(elapsed);
        if (game.isOver) finish();
    }
    if (state !== STATE.PAUSED) {
        updateEffects(elapsed);
        updateBackdrop(elapsed, score.streak);
    }
    stage.context.setTransform(stage.pixelRatio, 0, 0, stage.pixelRatio, 0, 0);
    applyShake(time);
    drawBackdrop(time, GAMES[preferences.game].isForest);
    if (!game) return;
    game.draw(time);
    drawEffects();
    drawScore();
}

/** Follows the size of the page. */
function followSize() {
    if (resizeStage()) prepareStage();
}

// ------------------------------------------------------------------------------------------------
// Called by the page
// ------------------------------------------------------------------------------------------------

/** Shows the games and starts drawing. */
export function showGames() {
    isVisible = true;
    showOptions();
    followSize();
    prepareStage();
    showMenu();
    previousFrame = performance.now();
    animation ||= requestAnimationFrame(drawFrame);
}

/** Stops everything when the player goes to another page. */
export function hideGames() {
    if (!isVisible) return;
    isVisible = false;
    stopMusic();
    suspendAudio();
    state = STATE.MENU;
    game = null;
}

/** Redraws the texts after a change of language. A game in progress is paused, then goes on. */
export function redrawGames() {
    if (!isVisible) return;
    showOptions();
    if (state === STATE.PLAYING) pause();
    else if (state === STATE.PAUSED) showPausePanel();
    else showMenu();
}

/** Connects the games. Call it once. */
export function setUpGames() {
    setUpOptions();
    const field = byId("game-field");
    field.addEventListener("input", (event) => {
        if (!event.isComposing) readField();
    });
    field.addEventListener("compositionend", () => setTimeout(readField));
    field.addEventListener("keydown", handleKey);
    field.addEventListener("blur", () => {
        // Wait a little: a click on the stage takes the focus away, then gives it back.
        setTimeout(() => {
            if (document.activeElement !== field) pause();
        }, 120);
    });
    document.addEventListener("visibilitychange", () => {
        if (document.hidden) pause();
    });
    byId("game-panel").addEventListener("click", (event) => {
        const action = event.target.closest("[data-action]")?.dataset.action;
        if (action === "play") play();
        if (action === "resume") resume();
    });
    byId("game-pause").addEventListener("click", togglePause);
    byId("game-full-screen").addEventListener("click", toggleFullScreen);
    new ResizeObserver(followSize).observe(byId("stage"));
}
