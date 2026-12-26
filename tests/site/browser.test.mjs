// SPDX-License-Identifier: GPL-2.0-or-later
// Tests of the site in a real browser: pages, exercises and games, in both languages.
//
// Needs playwright-core and Google Chrome:
//   npm install --no-save playwright-core && node --test tests/site/browser.test.mjs
// PLAYWRIGHT gives another place for the package, SCREENSHOTS a folder that receives pictures.
import assert from "node:assert/strict";
import { existsSync, readFileSync } from "node:fs";
import { createServer } from "node:http";
import { extname, join } from "node:path";
import { after, before, describe, test } from "node:test";
import { fileURLToPath } from "node:url";

const { chromium } = (await import(process.env.PLAYWRIGHT ?? "playwright-core")).default;

const SITE = fileURLToPath(new URL("../../docs", import.meta.url));
const CONTENT_TYPES = { ".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".svg": "image/svg+xml", ".png": "image/png", ".gif": "image/gif", ".pdf": "application/pdf", ".woff2": "font/woff2" };

// Gives the tests a view on the game in progress, which the site keeps to itself.
const TEST_WINDOW = "\nglobalThis.gameUnderTest = { get game() { return game; }, get state() { return state; }, get score() { return score; } };\n";

let server, browser, address;
const errors = [];

/** Serves the site. games.js gets TEST_WINDOW in addition. */
function serve(request, response) {
    const path = new URL(request.url, "http://localhost").pathname;
    const file = join(SITE, path === "/" ? "index.html" : path);
    if (!existsSync(file)) {
        errors.push(`missing file: ${path}`);
        response.writeHead(404).end();
        return;
    }
    const content = readFileSync(file);
    response.writeHead(200, { "content-type": `${CONTENT_TYPES[extname(file)] ?? "text/plain"}; charset=utf-8` });
    response.end(path.endsWith("/games/games.js") ? content + TEST_WINDOW : content);
}

/** Opens a page of the site, in a fresh browser profile. */
async function open(hash, { language = "en", width = 1180, colorScheme = "light" } = {}) {
    const context = await browser.newContext({ viewport: { width, height: 1000 }, colorScheme });
    const page = await context.newPage();
    // The site tells nobody else about its visitors.
    page.on("request", (request) => {
        if (!request.url().startsWith(address)) errors.push(`request to another site: ${request.url()}`);
    });
    page.on("pageerror", (error) => errors.push(`${error.message} ${error.stack?.split("\n")[1]}`));
    await page.goto(`${address}/?lang=${language}#${hash}`);
    await page.waitForTimeout(200);
    return page;
}

/** Keeps a picture, if the person who runs the tests wants some. */
async function photograph(target, name, options = {}) {
    if (process.env.SCREENSHOTS) await target.screenshot({ path: join(process.env.SCREENSHOTS, `${name}.png`), ...options });
}

/** Types the whole text of the current exercise. */
async function typeTarget(page, { wrongEvery = 0 } = {}) {
    const text = await page.textContent("#target-text");
    let typed = "";
    [...text].forEach((character, rank) => {
        typed += wrongEvery && rank % wrongEvery === 1 ? "§" : character;
    });
    await page.focus("#typing-field");
    for (const character of typed) await page.keyboard.insertText(character);
    return text;
}

before(async () => {
    server = createServer(serve).listen(0);
    address = `http://localhost:${server.address().port}`;
    browser = await chromium.launch({ channel: "chrome", args: ["--no-sandbox", "--autoplay-policy=no-user-gesture-required"] });
});

after(async () => {
    await browser?.close();
    server?.close();
    assert.deepEqual(errors, []);
});

describe("pages", () => {
    for (const language of ["en", "fr"]) {
        for (const hash of ["home", "bepo", "ergol", "layers", "games", "analysis"]) {
            test(`${hash} in ${language}`, async () => {
                const page = await open(hash, { language });
                const state = await page.evaluate(() => ({
                    language: document.documentElement.lang,
                    empty: [...document.querySelectorAll("[data-text], [data-columns], [data-plan], [data-list]")].filter((element) => !element.innerHTML).length,
                    visiblePages: [...document.querySelectorAll("[data-page]")].filter((element) => !element.hidden).map((element) => element.dataset.page),
                    width: document.documentElement.scrollWidth,
                }));
                assert.equal(state.language, language);
                assert.equal(state.empty, 0);
                assert.ok(state.visiblePages.length && state.visiblePages.every((pages) => pages.split(" ").includes(hash)));
                assert.ok(state.width <= 1180, "the page is too wide");
                await photograph(page, `${hash}-${language}`, { fullPage: true });
                await page.close();
            });
        }
    }

    test("the pages fit a phone", async () => {
        for (const hash of ["home", "bepo", "layers", "games", "analysis"]) {
            const page = await open(hash, { width: 375, colorScheme: "dark" });
            assert.ok((await page.evaluate(() => document.documentElement.scrollWidth)) <= 375, hash);
            await photograph(page, `${hash}-phone`, { fullPage: true });
            await page.close();
        }
    });

    test("the language button translates everything at once", async () => {
        const page = await open("ergol");
        const before = await page.textContent("#target-text");
        await page.click("#language-switch");
        assert.equal(await page.evaluate(() => document.documentElement.lang), "fr");
        assert.match(await page.textContent("#lesson-list"), /Repos/);
        assert.equal(await page.textContent("#target-text"), before, "the exercise in progress is kept");
        await page.reload();
        assert.equal(await page.evaluate(() => document.documentElement.lang), "fr");
        await page.close();
    });
});

describe("exercises", () => {
    test("typing: accuracy, mistakes, mastered lesson", async () => {
        const page = await open("ergol");
        await typeTarget(page, { wrongEvery: 4 });
        assert.match(await page.textContent("#typing-status"), /Slow down/);
        for (let i = 0; i < 2; i++) {
            await page.keyboard.press("Enter");
            await typeTarget(page);
            assert.match(await page.textContent("#typing-status"), /100%.*(Passed|Accurate)/);
        }
        await page.close();
    });

    test("typing: the speed no longer changes once the text is finished", async () => {
        const page = await open("bepo");
        await typeTarget(page);
        await page.waitForTimeout(1300);
        const before = await page.textContent("#typing-status");
        await page.waitForTimeout(1300);
        await page.click("#show-key");
        assert.equal(await page.textContent("#typing-status"), before);
    });

    test("the next key is shown for every lesson", async () => {
        for (const course of ["bepo", "ergol", "layers"]) {
            const page = await open(course);
            const count = await page.locator("#lesson-list button").count();
            for (let rank = 0; rank < count; rank++) {
                await page.locator("#lesson-list button").nth(rank).click();
                await photograph(page, `lesson-${course}-${rank}`);
                const isTyping = await page.isVisible("#typing-exercise");
                if (!isTyping) continue;
                assert.ok((await page.locator("#keyboard .key.wanted").count()) > 0, `${course} ${rank}`);
                assert.ok((await page.textContent("#typing-status .hint")).length > 3);
            }
            await page.close();
        }
    });

    test("Ergo-L can be emulated on a plain keyboard", async () => {
        const page = await open("ergol");
        await page.check("#emulate");
        await page.keyboard.press("KeyS");
        await page.keyboard.press("KeyO");
        await page.keyboard.press("KeyS");
        assert.equal(await page.inputValue("#typing-field"), "sé");
        await page.close();
    });

    test("gestures on the keyboard", async () => {
        const page = await open("layers");
        const gestures = { Left: "ArrowLeft", Right: "ArrowRight", Up: "ArrowUp", Down: "ArrowDown" };
        await page.focus("#gesture-zone");
        await page.keyboard.press("q");
        assert.match(await page.textContent("#gesture-message"), /not the Navigation layer/);
        for (let i = 0; i < 16; i++) await page.keyboard.press(gestures[await page.textContent("#gesture-name")]);
        assert.match(await page.textContent("#gesture-message"), /94% right/);
        await page.close();
    });

    test("quiz: the right key is shown after a mistake", async () => {
        const page = await open("layers");
        await page.selectOption("#gesture-mode", "quiz");
        await page.click('#keyboard [data-key="0"]');
        assert.equal(await page.locator("#keyboard .key.wanted").count(), 1);
        const right = await page.locator("#keyboard .key.wanted").getAttribute("data-key");
        await page.waitForTimeout(1200);
        await page.click(`#keyboard [data-key="${right}"]`);
        assert.match(await page.textContent("#gesture-message"), /Right/);
        await page.close();
    });

    test("editing without the mouse", async () => {
        const page = await open("layers");
        await page.locator("#lesson-list button").nth(5).click();
        const goal = await page.textContent("#editing-goal");
        await page.focus("#editing-field");
        await page.keyboard.press("Control+a");
        await page.keyboard.insertText(goal);
        assert.match(await page.textContent("#editing-status"), /Done in .* without the mouse/);
        await page.close();
    });
});

/** A robot that plays each game, by looking at its state. It types nothing for `Escape` and co. */
const ROBOT = `(() => {
    const field = document.getElementById("game-field");
    const type = (character) => {
        field.value = character;
        field.dispatchEvent(new InputEvent("input"));
    };
    let tick = 0;
    globalThis.robot = setInterval(() => {
        const { game, state } = globalThis.gameUnderTest;
        if (state !== "playing" || game.isWaiting) return;
        tick++;
        if (game.meteors && tick % 5 === 0) {
            const meteor = game.target ?? [...game.meteors].filter(({ y }) => y > 0).sort((a, b) => b.y - a.y)[0];
            if (meteor) type(meteor.word[meteor.typed]);
        }
        if (game.notes) {
            const note = game.notes.find((candidate) => candidate.state === "waiting" && Math.abs(game.delayOf(candidate)) < 0.05);
            if (note) type(note.letter);
        }
        if (game.fireflies && tick % 20 === 0 && game.fireflies[0]) type(game.fireflies[0].character);
    }, 16);
})()`;

describe("games", () => {
    for (const [name, layout, letters] of [["meteors", "ergol", "0"], ["meteors", "bepo", "1"], ["rhythm", "ergol", "2"], ["rhythm", "bepo", "0"], ["fireflies", "bepo", "1"], ["fireflies", "ergol", "0"]]) {
        test(`${name} in ${layout}, letters ${letters}`, async () => {
            const page = await open("games");
            await page.click(`#game-choice [data-game=${name}]`);
            await page.selectOption("#game-layout", layout);
            await page.selectOption("#game-letters", letters);
            await page.click("[data-action=play]");
            await page.evaluate(ROBOT);
            await page.waitForTimeout(name === "rhythm" ? 14000 : 7000);
            await photograph(page.locator("#stage"), `game-${name}-${layout}`);
            const result = await page.evaluate(() => {
                const { points, keystrokes, rightKeystrokes, accuracy } = globalThis.gameUnderTest.score;
                return { state: globalThis.gameUnderTest.state, points, keystrokes, rightKeystrokes, accuracy };
            });
            assert.equal(result.state, "playing");
            assert.ok(result.points > 0 && result.accuracy > 90, JSON.stringify(result));
            await page.close();
        });
    }

    test("pause, resume, end and record", async () => {
        const page = await open("games", { language: "fr" });
        await page.click("[data-action=play]");
        await page.keyboard.press("Escape");
        assert.match(await page.textContent("#game-panel"), /Reprendre/);
        await page.click("[data-action=resume]");
        assert.equal(await page.evaluate(() => globalThis.gameUnderTest.state), "playing");
        await page.evaluate(ROBOT);
        await page.waitForFunction(() => globalThis.gameUnderTest.score.points > 100, null, { timeout: 20000 });
        await page.evaluate(() => {
            clearInterval(globalThis.robot);
            globalThis.gameUnderTest.game.lives = 0;
        });
        await page.waitForSelector("#game-panel dl");
        assert.match(await page.textContent("#game-panel"), /Nouveau record/);
        await photograph(page.locator("#stage"), "game-end");
        await page.goto(`${address}/?lang=fr#bepo`);
        await page.goto(`${address}/?lang=fr#games`);
        assert.match(await page.textContent("#game-panel"), /Votre record/);
        await page.close();
    });

    test("a whole tune", { timeout: 120000 }, async () => {
        const page = await open("games");
        await page.click("#game-choice [data-game=rhythm]");
        await page.selectOption("#game-pace", "2");
        await page.click("[data-action=play]");
        await page.evaluate(ROBOT);
        await page.waitForSelector("#game-panel dl", { timeout: 100000 });
        assert.match(await page.textContent("#game-panel"), /Perfect/);
        await page.close();
    });
});
