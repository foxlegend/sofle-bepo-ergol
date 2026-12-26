// SPDX-License-Identifier: GPL-2.0-or-later
// Sentences, code and signs for the exercises.

/** Sentences to type, by language. */
export const SENTENCES = {
    fr: [
        "Le vent se lève, la mer change de couleur et les bateaux rentrent au port.",
        "Je préfère relire mon code le matin, quand la tête est encore claire.",
        "Où as-tu rangé les clés ? Elles étaient là hier soir, près de la fenêtre.",
        "Un bon outil se fait oublier : on ne pense plus qu'à ce que l'on écrit.",
        "Il a plu toute la nuit, puis le soleil est revenu derrière les sapins.",
        "Cette réunion aurait pu être un simple message, n'est-ce pas ?",
        "Garçon, un café bien serré et un œuf à la coque, s'il vous plaît !",
        "L'élève a déjà fini : elle a même corrigé la leçon du maître.",
        "Prenez votre temps, respirez, et laissez les poignets flotter.",
        "Quelques minutes par jour valent mieux qu'un long effort le dimanche.",
    ],
    en: [
        "The quick fix worked, but nobody could explain why it did.",
        "We should review this branch before the end of the week.",
        "Have you tried running the tests again with a clean cache?",
        "Good typing feels quiet: the hands move, and the words simply appear.",
        "She wrote the first version in a weekend and kept it for ten years.",
        "What would you change if you had to maintain this for five years?",
        "Keep your wrists light, your eyes on the screen, and slow down.",
        "It was raining, so we stayed in and wrote the documentation.",
        "Every new habit feels wrong before it feels natural.",
        "The build is green, the kettle is on, and the bug can wait.",
    ],
};

/** Real lines of code. */
export const CODE_LINES = [
    "const total = items.reduce((sum, x) => sum + x.price, 0);",
    "if (user !== null && user.age >= 18) { return true; }",
    "for (let i = 0; i < list.length; i++) { list[i] *= 2; }",
    "def load(path: str) -> dict[str, int]:",
    "with open(path) as f: data = json.load(f)",
    "SELECT name, count(*) FROM users WHERE age > 30 GROUP BY name;",
    "git commit -m \"fix: handle empty input\" && git push",
    "export const get = async (id) => await fetch(`/api/${id}`);",
    "names = [n.strip() for n in line.split(\",\") if n]",
    "docker run --rm -p 8080:80 -v $PWD:/app web:latest",
    "return { ...state, items: [...state.items, action.item] };",
    "ls -la | grep \".log\" > out.txt",
    "const re = /^[a-z_]+\\d{2,4}$/;",
    "uint8_t mask = (1 << 3) | 0x0F;",
    "print(f\"{name}: {value:.2f} %\")",
    "assert result == [1, 2, 3], \"wrong order\"",
];

/** Splits a text into tokens. */
const tokens = (text) => text.split(" ");

/** Pairs, arrows and comparisons. */
export const PAIRS = tokens("() {} [] <> => (a) {b} [c] <d> () => {} [()] ({}) x = [1]; f(x) { a[i] } <p></p> if (a >= b) {} [[a], [b]]");

/** Every other sign of code. */
export const OTHER_SIGNS = tokens("\"a\" 'b' `c` a_b #1 @id $x 5% a & b a | b c && d || e ~/bin ../src //ok /* no */ \\n +1 -1 a*b x += 1; key: 2; !ok a != b ^~ snake_case");

/** Numbers as they come in code, dates and addresses. */
export const NUMBERS = tokens("2026 1984 3.14 192.168.1.10 8080 443 25 % 10:30 07/14 1024 65535 0x1F 60 fps 12.5 404 200 500 99 16 32 64 128 256");

/** Numbers and operations that the number pad can type. */
export const NUMBER_PAD_TOKENS = tokens("2026 1024 3.14 192.168.1.10 25% 8/2 12+7=19 640*480 1,5 99-45 7*8=56 10.0.0.1 65535 443 8080 50% 0.5 404 500 19,90€ 100/4=25 31.12 365 1789 3+4=7");

/** Short pieces of code, for the games. */
export const CODE_TOKENS = tokens("() [] {} => !== === && || <= >= += f(x) a[i] ${x} x++ i-- // #id @app a.b \"ok\" 'a' `x` a|b a&b !ok k:1 x; 50% ~/bin <p> </p> [0] {a} (a,b) x=1 a_b 1+1 3*4 8/2 2^3 x?1:0 [...a] \\n <T> -> :: {};");

/** Texts to correct without the mouse, as [with mistakes, corrected], by language. */
export const EDITING_TASKS = {
    en: [
        [
            "const price = 10\nconst totla = price * quantity\nconsole.log(totla)",
            "const price = 10;\nconst total = price * quantity;\nconsole.log(total);",
        ],
        ["three\none\ntwo\nfour", "one\ntwo\nthree\nfour"],
        [
            "def area(width):\n    return width * height\n\nprint(area(3, 4))",
            "def area(width, height):\n    return width * height\n\nprint(area(3, 4))",
        ],
        ["Hello,\nHere are the the minutes.\nRegards", "Hello,\nHere are the minutes of Monday.\nRegards,"],
    ],
    fr: [
        [
            "const prix = 10\nconst totla = prix * quantite\nconsole.log(totla)",
            "const prix = 10;\nconst total = prix * quantite;\nconsole.log(total);",
        ],
        ["trois\nun\ndeux\nquatre", "un\ndeux\ntrois\nquatre"],
        [
            "def aire(largeur):\n    return largeur * hauteur\n\nprint(aire(3, 4))",
            "def aire(largeur, hauteur):\n    return largeur * hauteur\n\nprint(aire(3, 4))",
        ],
        [
            "Bonjour,\nJe vous envoie le le compte rendu.\nCordialement",
            "Bonjour,\nJe vous envoie le compte rendu de lundi.\nCordialement,",
        ],
    ],
};
