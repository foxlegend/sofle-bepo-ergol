// SPDX-License-Identifier: GPL-2.0-or-later
// Les décors animés des écrans. Fichier inclus par visuel.c, qui fournit
// pixel(), bloc(), glyphe(), onde(), hasard(), trame() et allume().
//
// Règles communes : dessiner entre y = 0 et RIVE, sur 32 pixels de large.
// eclat[x] = touche récente au-dessus de la colonne x ; elan = vitesse de frappe.
#pragma once

#    define HORIZON 88 // bord du lac
#    define RIVE 114   // sous cette ligne : l'état du clavier

static uint8_t  eclat[LARG]; // lumière ajoutée par les touches, par colonne
static uint8_t  elan    = 255; // énergie de frappe ; pleine au démarrage
static uint16_t frappes = 0;
static uint32_t filante = 0; // départ de la dernière étoile filante

static void etoile_filante(uint32_t t) {
    const uint32_t vol = t - filante;
    if (vol < 800) {
        const int16_t px = 34 - (int16_t)(vol / 14), py = 3 + vol / 28;
        for (uint8_t i = 0; i < 16; i++) {
            if (i < 7 || i & 1) pixel(px + i, py - i / 2, true);
        }
    }
}

// ============================================================================
// Aurore boréale
// ============================================================================

// Un voile d'aurore, préparé une fois par colonne : les divisions sont lentes
// sur le RP2040, il n'en reste aucune dans la boucle des pixels.
typedef struct {
    int16_t  bas;   // bord inférieur
    int16_t  haut;  // longueur du rayon
    uint32_t gain;  // force du rayon / haut², en 1/65536
    uint8_t  bord;  // force du rayon à son bord
} voile_t;

static void preparer_voile(voile_t *o, uint8_t v, uint8_t x, int16_t xm, uint32_t t) {
    // Le bord bas ondule lentement, avec un pli plus court
    o->bas  = (v ? 34 : 59) + onde(xm * (v ? 4 : 3) + t / (v ? 26 : 34) + v * 90) / 12 + onde(xm * 11 - t / 21) / 36;
    o->haut = (v ? 18 : 24) + elan / 8 + onde(xm * 6 + t / 23 + v * 60) / 14;
    // Rayons verticaux qui glissent le long du voile
    const int16_t pli = onde(xm * 5 + t / 40) / 3;
    int16_t       ray = 118 + onde(xm * 27 + pli + t / 8 + v * 40) * 3 / 4 + onde(xm * 45 - t / 11) / 3;
    ray += eclat[x] * 2 / 3 + elan / 5 - (v ? 50 : 0);
    ray     = MAX(0, MIN(ray, 400));
    o->gain = (uint32_t)ray * 65536 / (o->haut * o->haut);
    o->bord = MIN(255, ray / 2);
}

// Luminosité (0-235) : bord bas vif, puis la lumière s'épuise en montant
static uint8_t aurore(const voile_t *voiles, int16_t y) {
    uint16_t total = 0;
    for (uint8_t v = 0; v < 2; v++) {
        const int16_t d = voiles[v].bas - y;
        if (d < -2 || d >= voiles[v].haut) continue;
        if (d < 0) {
            total += voiles[v].bord >> (-d - 1);
        } else {
            const uint32_t reste = voiles[v].haut - d;
            total += (reste * reste * voiles[v].gain) >> 16;
        }
    }
    return MIN(total, 235);
}

static uint8_t crete(int16_t xm) { // montagnes proches, moitié gauche surtout
    const int16_t m = xm - 11, n = xm - 29;
    const int16_t h = 23 - (m < 0 ? -m * 5 / 4 : m), k = 16 - (n < 0 ? -n : n * 5 / 4);
    return HORIZON - MAX(2, MAX(h, k));
}

static uint8_t crete_loin(int16_t xm) {
    return HORIZON - 14 - onde(xm * 5 + 10) / 22 - onde(xm * 13) / 40;
}

// Dessins du premier plan : '#' blanc, '.' noir, ' ' transparent
static const char PROGMEM SAPIN[][12] = {
    "     #     ", "    ###    ", "    .##    ", "   #.##    ", "   ..###   ", "  #..####  ", "    .##    ", "   #.###   ",
    "  #..####  ", " #...##### ", "   #.###   ", "  #..####  ", " #...##### ", "#....######", "    .#     ", "    .#     ",
};
static const char PROGMEM CHALET[][16] = {
    "       #       ", "      ###      ", "     ##.##     ", "    ##...##    ", "   ##.....##   ", "  ##.......##  ",
    " ##.........## ", "  #.........#  ", "  #..###.##.#  ", "  #..#.#.##.#  ", "  #..###.##.#  ", "  #......##.#  ",
};

static void poser_dessin(const char *d, uint8_t larg, uint8_t pas, uint8_t haut, int8_t x, int16_t y) {
    for (uint8_t j = 0; j < haut; j++) {
        for (uint8_t i = 0; i < larg; i++) {
            const char c = pgm_read_byte(d + j * pas + i);
            if (c != ' ' && c) pixel(x + i, y + j, c == '#');
        }
    }
}

static void decor_aurore(bool gauche, uint32_t t) {
    const int16_t decal = gauche ? 0 : 40; // l'espace entre les deux moitiés compte aussi

    // Étoiles, qui scintillent
    for (uint8_t i = 0; i < 20; i++) {
        const uint8_t n = i + (gauche ? 0 : 50);
        const uint8_t x = hasard(n * 7) & 31, y = hasard(n * 13 + 5) % 62;
        if (((t >> 7) + hasard(n * 3)) % 29 < 2) continue;
        pixel(x, y, true);
        if (i < 2) { // deux grosses étoiles, qui brillent par moments
            const bool vive = ((t >> 8) + i * 9) % 18 < 3;
            if (vive) {
                bloc(x - 1, y, 3, 1, true);
                bloc(x, y - 1, 1, 3, true);
            }
        }
    }

    // Aurore, brume lointaine et montagnes
    for (uint8_t x = 0; x < LARG; x++) {
        const int16_t xm   = x + decal;
        const uint8_t loin = crete_loin(xm), pres = crete(xm);
        voile_t       voiles[2];
        preparer_voile(&voiles[0], 0, x, xm, t);
        preparer_voile(&voiles[1], 1, x, xm, t);
        for (uint8_t y = 0; y < HORIZON; y++) {
            if (y >= pres) {
                const uint8_t d = y - pres;
                // Arête, puis neige qui coule sur le versant éclairé
                const bool versant = xm > 11 && xm < 22 ? true : xm > 29;
                const bool neige   = d == 0 || (versant && pres < HORIZON - 7 && d < 8 && (x + d * 2) % 5 == 0) || (!versant && d < 2);
                pixel(x, y, neige);
            } else if (y >= loin) {
                pixel(x, y, y == loin && (x & 1));
            } else if (aurore(voiles, y) > trame(x, y)) {
                pixel(x, y, true);
            }
        }
    }

    if (!gauche) {
        // Croissant de lune, avec un halo noir pour le détacher de l'aurore
        for (int8_t dx = -7; dx <= 7; dx++) {
            for (int8_t dy = -7; dy <= 7; dy++) {
                const int16_t r = dx * dx + dy * dy;
                if (r > 50) continue;
                const bool ombre = (dx + 3) * (dx + 3) + (dy + 2) * (dy + 2) <= 21;
                pixel(23 + dx, 10 + dy, r <= 27 && !ombre);
            }
        }
        // Fumée, chalet et sapins
        for (uint8_t i = 0; i < 12; i++) {
            const int8_t  x = 22 + onde(t / 10 + i * 22) * (i + 2) / 420 + i / 5;
            const uint8_t y = HORIZON - 12 - i * 2 - (t >> 6 & 1);
            pixel(x, y, true);
            if (i < 8) pixel(x + (i & 1), y - 1, true);
        }
        poser_dessin(CHALET[0], 15, 16, 12, 12, HORIZON - 12);
        bloc(21, HORIZON - 12, 2, 3, true); // cheminée
        if ((t >> 6) % 47 == 0) bloc(17, HORIZON - 4, 3, 3, false); // la lumière vacille
        poser_dessin(SAPIN[0], 11, 12, 16, -1, HORIZON - 16);
        poser_dessin(SAPIN[0], 11, 12, 16, 25, HORIZON - 14);
    }

    etoile_filante(t);

    // Lac : une ligne sur deux reflète le ciel, étirée par les rides
    bloc(0, HORIZON, LARG, 1, true);
    for (uint8_t y = HORIZON + 1; y < RIVE; y++) {
        const uint8_t prof   = y - HORIZON;
        const int8_t  ride   = onde(prof * 30 - t / 7) * (prof + 4) / 900;
        const int16_t miroir = HORIZON - 2 - prof * 3;
        for (uint8_t x = 0; x < LARG; x++) {
            bool p = false;
            if (prof & 1) {
                uint8_t n = 0; // moyenne horizontale : le reflet devient un trait
                for (int8_t k = -2; k <= 2; k++) {
                    const int16_t xr = x + ride + k;
                    if (xr >= 0 && xr < LARG && miroir >= 0 && allume(xr, miroir)) n++;
                }
                p = n * 50 > 70 + prof * 3 + (hasard(x / 3 + y * 5 + (t >> 9)) >> 1);
            }
            // Chemin de lune
            if (!gauche && prof > 1 && !(prof % 3)) {
                const int8_t demi = 1 + (hasard(prof + (t >> 7)) & 3), cx = 23 + onde(prof * 40 + t / 5) / 80;
                if (x >= cx - demi && x <= cx + demi) p = true;
            }
            pixel(x, y, p);
        }
    }
}

#ifndef ABS
#    define ABS(a) ((a) < 0 ? -(a) : (a))
#endif

static void ligne(int16_t x0, int16_t y0, int16_t x1, int16_t y1, bool allume_) {
    const int16_t dx = ABS(x1 - x0), dy = -ABS(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int16_t       e = dx + dy;
    for (uint8_t garde = 0; garde < 200; garde++) {
        if (y0 < RIVE && x0 > -100 && x0 < 100) pixel(x0, y0, allume_);
        if (x0 == x1 && y0 == y1) return;
        const int16_t e2 = 2 * e;
        if (e2 >= dy) e += dy, x0 += sx;
        if (e2 <= dx) e += dx, y0 += sy;
    }
}

static void ciel_etoile(uint8_t graine, uint8_t nombre, uint8_t bas, uint32_t t) {
    for (uint8_t i = 0; i < nombre; i++) {
        const uint8_t n = graine + i;
        if (((t >> 7) + hasard(n * 3)) % 31 > 1) pixel(hasard(n * 7) & 31, hasard(n * 13 + 5) % bas, true);
    }
}

// Dessins : '#' blanc, '.' noir, ' ' transparent
static const char PROGMEM LANTERNE[][10] = {
    "    #    ",
    "   ###   ",
    " ####### ",
    "#########",
    " #.....# ",
    " #.....# ",
    " #.....# ",
    "  #####  ",
    "    #    ",
    "    #    ",
    "   ###   ",
    "  #####  ",
};
static const char PROGMEM CERF_HAUT[][24] = {
    "#  #  # #              ",
    "## #  ###              ",
    " ###  ##               ",
    "  ## ##                ",
    " ######                ",
    "##.####                ",
    "########               ",
    "  #######              ",
    "    #####              ",
    "    ######             ",
    "    ###########        ",
    "    #################  ",
    "     ################# ",
    "     ################ #",
    "     ################  ",
    "     ###############   ",
    "     ######  #######   ",
    "     ## ##    ### ##   ",
    "     ## #      ## ##   ",
    "     #  #      #  #    ",
    "     #  #      #  #    ",
    "     #  #      #  #    ",
    "     ## ##     ## ##   ",
};
static const char PROGMEM CERF_BAS[][24] = {
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "                       ",
    "          ##########   ",
    "       ##############  ",
    "     ################# ",
    "    ################ # ",
    "   #################   ",
    "  ##### ############   ",
    "  ####  #####  ####### ",
    " ####    ## ##  ### ## ",
    " ###     ## #    ## ## ",
    "#####    #  #    #  #  ",
    "######   #  #    #  #  ",
    "##.###   #  #    #  #  ",
    " ####   ## ##   ## ##  ",
};
static const char PROGMEM HIBOU[][10] = {
    "#.......#",
    "##.....##",
    "#########",
    "#...#...#",
    "#...#...#",
    "####.####",
    "#.##.##.#",
    "##.#.#.##",
    "#.##.##.#",
    ".#######.",
    " ..#.#.. ",
};
static const char PROGMEM ASTRONOME[][14] = {
    "           ##",
    "  ##     ### ",
    " ####  ####  ",
    " ####.###    ",
    "  ## ###     ",
    " ####..#     ",
    "######.##    ",
    "#####..# #   ",
    " ###  #  #   ",
    " # #  #   #  ",
    " # # #    #  ",
    " ## ##     # ",
};

// ============================================================================
// Jardin japonais : le cerisier à gauche, le torii à droite, un seul étang
// ============================================================================

#    define EAU 92

typedef struct {
    int16_t x, y;    // en 1/16 de pixel
    uint8_t etat;    // 0 = libre, 1 = vole, au-delà : onde sur l'eau
} petale_t;
static petale_t petales[18];

static void detacher_petale(int16_t x, int16_t y) {
    static uint8_t prochain = 0;
    petales[prochain]       = (petale_t){x * 16, y * 16, 1};
    prochain                = (prochain + 1) % ARRAY_SIZE(petales);
}

static void petale(int16_t x, int16_t y, uint8_t pose) { // il tournoie : quatre poses
    pixel(x, y, true);
    if (pose == 0) pixel(x + 1, y, true);
    if (pose == 1) pixel(x + 1, y + 1, true);
    if (pose == 3) pixel(x + 1, y - 1, true);
}

static void fleurs(int8_t cx, int8_t cy, uint8_t r) { // un nuage de fleurs
    for (int8_t dx = -r; dx <= r; dx++) {
        for (int8_t dy = -r; dy <= r; dy++) {
            const int16_t d = dx * dx + dy * dy * 3 / 2;
            const int16_t x = cx + dx, y = cy + dy;
            if (d > r * r + (hasard(x * 5 + y * 37) & 7) - 3) continue;
            // Lumière venue du haut, texture figée
            pixel(x, y, hasard(x * 13 + y * 71) < 190 - dy * 90 / r);
        }
    }
}

static void trait_epais(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t e) {
    for (uint8_t i = 0; i < e; i++) ligne(x0 + i, y0, x1 + i, y1, true);
}

static const uint8_t PROGMEM TOUFFES[][3] = {{4, 28, 7}, {14, 18, 8}, {25, 25, 7}, {13, 33, 7}, {28, 39, 6}, {20, 43, 6}, {3, 44, 6}, {7, 38, 4}};

static void decor_jardin(bool gauche, uint32_t t) {
    const int16_t decal = gauche ? 0 : 40;
    const int8_t  vent  = onde(t / 30) > 60 ? 1 : 0;

    ciel_etoile(gauche ? 10 : 130, gauche ? 12 : 16, 74, t);

    if (gauche) {
        // Cerisier
        trait_epais(1, EAU + 1, 5, 76, 5);
        trait_epais(5, 76, 4, 62, 4);
        trait_epais(4, 62, 10, 48, 3);
        trait_epais(10, 48, 13, 34, 2);
        trait_epais(6, 58, 20, 46, 2);
        trait_epais(20, 46, 28, 41, 1);
        trait_epais(11, 44, 23, 29, 1);
        trait_epais(5, 64, 3, 45, 1);
        for (uint8_t y = 66; y < EAU; y += 3) pixel(5 + (y & 1) * 2, y, false); // écorce
        for (uint8_t i = 0; i < ARRAY_SIZE(TOUFFES); i++) {
            const uint8_t cx = pgm_read_byte(&TOUFFES[i][0]), cy = pgm_read_byte(&TOUFFES[i][1]);
            fleurs(cx + (i & 1 ? vent : 0), cy, pgm_read_byte(&TOUFFES[i][2]));
        }
        // Lanterne de pierre, sa flamme vacille
        poser_dessin(LANTERNE[0], 9, 10, 12, 20, EAU - 12);
        const uint8_t f = hasard(t >> 7) & 3;
        bloc(23, EAU - 7 - (f == 0), 3, 2 + (f == 0), true);
        // La berge
        for (uint8_t x = 0; x < LARG; x++) {
            const uint8_t h = 2 + (hasard(x * 3) & 1);
            bloc(x, EAU - (x < 12), 1, h, true);
        }
    } else {
        // Pleine lune derrière le torii
        for (int8_t dx = -13; dx <= 13; dx++) {
            for (int8_t dy = -13; dy <= 13; dy++) {
                const int16_t d = dx * dx + dy * dy;
                if (d > 174) continue;
                const int16_t mer = (dx + 4) * (dx + 4) + (dy + 3) * (dy + 3), mer2 = (dx - 5) * (dx - 5) + (dy - 4) * (dy - 4);
                const uint8_t lum = mer < 17 ? 130 : mer2 < 11 ? 150 : 250;
                pixel(16 + dx, 43 + dy, lum > trame(16 + dx, 43 + dy));
            }
        }
        // Un nuage passe devant
        const int16_t nx = (int16_t)((t / 190) % 80) - 30;
        for (uint8_t i = 0; i < 3; i++) {
            bloc(nx + i * 4, 40 + i * 2, 20 - i * 3, 1, false);
            bloc(nx + i * 4 + 1, 41 + i * 2, 18 - i * 3, 1, true);
        }
        // Collines, au loin
        for (uint8_t x = 0; x < LARG; x++) {
            const uint8_t y = EAU - 8 - onde(x * 5 + 20) / 22;
            for (uint8_t k = y; k < EAU; k++) pixel(x, k, k == y ? (x & 1) : trame(x, k) < 26);
        }
        // Torii : détouré de noir pour ressortir sur la lune
        for (int8_t c = 0; c < 2; c++) {
            for (uint8_t y = 56; y < EAU; y++) {
                const int8_t x = c ? 22 + (y - 56) / 18 : 7 - (y - 56) / 18;
                bloc(x - 1, y, 5, 1, false);
                bloc(x, y, 3, 1, true);
            }
        }
        bloc(3, 63, 26, 5, false);
        bloc(4, 64, 24, 3, true);
        bloc(15, 58, 3, 6, true);
        for (int8_t x = 0; x < LARG; x++) { // le linteau se relève aux bouts
            const int8_t leve = ABS(x * 2 - 31) / 9;
            const uint8_t y   = 54 - (leve > 1 ? leve - 1 : 0);
            bloc(x, y - 1, 1, 7, false);
            bloc(x, y, 1, 3, true);
            if (x > 2 && x < 29) bloc(x, y + 4, 1, 1, true);
        }
    }

    // Pétales portés par la brise : ils passent d'un écran à l'autre
    for (uint8_t n = 0; n < 11; n++) {
        const int16_t x = (int16_t)((t / (34 + n) + n * 31) % 100) - 14 - decal;
        const int16_t y = 14 + (int16_t)((t / (58 + n * 3) + n * 23) % 78) + onde(t / 9 + n * 60) / 40;
        if (y < EAU) petale(x, y, (t / 160 + n) & 3);
    }

    // L'étang : reflets couchés, ondes, et une carpe qui traverse
    for (uint8_t y = EAU + (gauche ? 3 : 1); y < RIVE; y++) {
        const uint8_t prof   = y - EAU;
        const int8_t  ride   = onde(prof * 38 - t / 8) / 100;
        const int16_t miroir = EAU - 1 - prof * 5 / 2;
        for (uint8_t x = 0; x < LARG; x++) {
            const int16_t xr = x + ride;
            bool          p  = (prof & 1) && xr >= 0 && xr < LARG && allume(xr, miroir) && trame(x, y) < 210 - prof * 6;
            if (!gauche && prof > 3 && !(prof % 3) && ABS(x - 16 + ride * 2) < 2 + (hasard(prof + (t >> 8)) & 5)) p = true; // la lune
            pixel(x, y, p);
        }
    }
    const int16_t kx = (int16_t)((t / 85) % 130) - 28 - decal, ky = 104 + onde(t / 40) / 45;
    for (int8_t i = -7; i <= 5; i++) {
        const int8_t dy = onde(i * 14 - t / 5) * (6 - i) / 900; // le corps ondule
        const int8_t e  = i > 3 ? 1 : i > -3 ? 2 : i > -6 ? 1 : 2;
        bloc(kx + i, ky + dy - e, 1, e * 2 + 1, false);
        bloc(kx + i, ky + dy - e / 2, 1, e, true);
        if (i == 0 || i == -1) pixel(kx + i, ky + dy + ((t >> 9) & 1 ? 2 : -2), true); // nageoire
    }

    // Les pétales de tes touches ; une frappe rapide lève le vent
    for (uint8_t i = 0; i < ARRAY_SIZE(petales); i++) {
        petale_t *p = &petales[i];
        if (!p->etat) continue;
        if (p->etat == 1) {
            p->y += 9 + (i & 3) * 2;
            p->x += 3 + elan / 14 + onde(t / 7 + i * 50) / 11;
            const int16_t fin = (EAU + 4 + (i * 5) % 16) * 16;
            if (p->x > LARG * 16) p->etat = 0;
            else if (p->y >= fin) p->etat = 2;
            else petale(p->x / 16, p->y / 16, (t / 120 + i) & 3);
        } else {
            const uint8_t r = p->etat / 3; // l'onde s'élargit
            for (int8_t d = -r; d <= r; d++) {
                const int8_t h = (r * r - d * d) * 2 / (r * 5 + 1);
                if (r < 6 || (d + i) & 1) pixel(p->x / 16 + d, p->y / 16 + h, true), pixel(p->x / 16 + d, p->y / 16 - h, true);
            }
            if (p->etat < 4) petale(p->x / 16, p->y / 16, 0);
            if (++p->etat > 26) p->etat = 0;
        }
    }
}

// ============================================================================
// Lucioles : une par touche ; elles s'éteignent une à une quand tu t'arrêtes
// ============================================================================

#    define PRE 110

typedef struct {
    int16_t  x, y;  // en 1/16 de pixel
    uint16_t vie;   // images restantes
} luciole_t;
static luciole_t lucioles[22];

static void lacher_luciole(int16_t x) {
    static uint8_t prochaine = 0;
    lucioles[prochaine]      = (luciole_t){x * 16, (88 + (frappes * 5) % 14) * 16, 170 + (hasard(frappes) >> 1)};
    prochaine                = (prochaine + 1) % ARRAY_SIZE(lucioles);
}

static void lueur(int16_t x, int16_t y, uint8_t force) { // 0-255
    if (force < 40) return;
    pixel(x, y, true);
    if (force < 90) return;
    for (int8_t d = -1; d <= 1; d += 2) {
        pixel(x + d, y, true);
        pixel(x, y + d, true);
        if (force > 215) { // halo, au plus fort
            pixel(x + 3 * d, y, true);
            pixel(x, y + 3 * d, true);
            pixel(x + 2 * d, y + 2 * d, true);
            pixel(x + 2 * d, y - 2 * d, true);
        }
    }
}

static void decor_lucioles(bool gauche, uint32_t t) {
    const int16_t decal = gauche ? 0 : 40;

    ciel_etoile(gauche ? 30 : 160, 16, 40, t);

    // Lisière du fond : des sapins dans la brume
    for (uint8_t x = 0; x < LARG; x++) {
        const int16_t xm   = x + decal;
        const uint8_t dent = ABS((xm + 3) % 9 - 4);
        const uint8_t cime = 50 + dent * 3 + (hasard((xm + 3) / 9 + 5) & 15) - (dent & 1);
        for (uint8_t y = cime; y < PRE; y++) {
            // La brume s'épaissit vers le sol et glisse lentement
            const int16_t brume = MIN(46, (y - 72) * 3) + onde(xm * 6 + t / 60 + y * 5) / 5 + onde(xm * 11 - t / 90) / 7;
            pixel(x, y, y == cime ? true : brume > trame(x, y));
        }
    }

    if (gauche) {
        // Grand arbre et hibou
        for (uint8_t y = 0; y < PRE; y++) {
            const uint8_t l = 9 + (y > 92 ? (y - 92) / 3 : 0) - (y < 40 ? 1 : 0) + (hasard(y / 5) & 1);
            bloc(0, y, l, 1, false);
            pixel(l, y, true);
            if (hasard(y * 3 + 1) < 70) bloc(hasard(y * 7) % 6, y, 2, 1, true); // écorce
        }
        for (uint8_t i = 0; i < 20; i++) { // la branche
            const uint8_t y = 41 - i / 7;
            bloc(9 + i, y, 1, i < 12 ? 3 : 2, true);
        }
        ligne(22, 38, 28, 32, true);
        ligne(16, 42, 21, 47, true);
        poser_dessin(HIBOU[0], 9, 10, 11, 14, 29);
        // Il cligne, et suit ta frappe du regard
        const bool  ferme  = (t % 4300) < 170 || (t % 4300 > 340 && t % 4300 < 480);
        const int8_t regard = elan > 60 ? ((t >> 9) & 1) : (t % 9000 > 6000);
        for (uint8_t o = 0; o < 2; o++) {
            bloc(15 + o * 4, 32, 3, 2, !ferme);
            if (!ferme) pixel(15 + o * 4 + regard * 2, 33 - (elan > 60), false);
            else bloc(15 + o * 4, 33, 3, 1, true);
        }
    } else {
        // Croissant, et le cerf : il broute, et lève la tête quand tu tapes
        for (int8_t dx = -6; dx <= 6; dx++) {
            for (int8_t dy = -6; dy <= 6; dy++) {
                const bool ombre = (dx - 3) * (dx - 3) + (dy + 2) * (dy + 2) <= 27;
                if (dx * dx + dy * dy <= 37 && !ombre) pixel(9 + dx, 14 + dy, true);
            }
        }
        const bool haut = elan > 50 || (t % 11000) > 7000;
        const char *cerf = haut ? CERF_HAUT[0] : CERF_BAS[0];
        for (uint8_t j = 0; j < 23; j++) { // détouré, pour se détacher de la brume
            for (uint8_t i = 0; i < 23; i++) {
                if (pgm_read_byte(cerf + j * 24 + i) == '#') bloc(6 + i - 1, PRE - 23 + j - 1, 3, 3, false);
            }
        }
        poser_dessin(cerf, 23, 24, 23, 6, PRE - 23);
        if (haut && (t % 2600) < 160) pixel(6 + 7, PRE - 23 + 4, false); // une oreille
    }

    // Lucioles de passage, communes aux deux écrans
    for (uint8_t n = 0; n < 3; n++) {
        const int16_t x = 36 + onde(t / (70 + n * 13) + n * 80) * 44 / 127 + onde(t / 31 + n * 50) / 18 - decal;
        const int16_t y = 74 + onde(t / (55 + n * 9) + n * 110) / 7;
        lueur(x, y, 90 + (onde(t / 9 + n * 85) + 127) / 2);
    }
    // Celles de tes touches
    for (uint8_t i = 0; i < ARRAY_SIZE(lucioles); i++) {
        luciole_t *l = &lucioles[i];
        if (!l->vie) continue;
        l->vie--;
        l->x += onde(t / 13 + i * 47) / 16;
        l->y += onde(t / 17 + i * 91) / 20 - (l->y > 30 * 16 ? 4 : 0);
        l->x = MAX(16, MIN(l->x, 30 * 16));
        const uint8_t pouls = 150 + onde(t / 7 + i * 60) * 100 / 127;
        lueur(l->x / 16, l->y / 16, l->vie < 60 ? pouls * l->vie / 60 : pouls);
    }

    // Herbes : elles ploient sous la brise ; plus courtes devant le cerf
    for (uint8_t i = 0; i < 13; i++) {
        const uint8_t pied = (i * 5 + (hasard(i * 7) & 3)) & 31, h = gauche ? 8 + hasard(i * 11) % 12 : 3 + hasard(i * 11) % 5;
        const int8_t  sens = i & 1 ? 1 : -1, brise = onde(t / 20 + pied * 5) / 32 + 2;
        for (uint8_t k = 0; k < h; k++) {
            const int8_t dx = (brise * k * k / h + sens * k * k / 6) / 8;
            pixel(pied + dx, PRE - k, true);
            pixel(pied + dx + 1, PRE - k, false);
        }
    }
    bloc(0, PRE, LARG, RIVE - PRE, false);
    for (uint8_t x = 0; x < LARG; x++) {
        for (uint8_t y = PRE; y < RIVE; y++) pixel(x, y, y == PRE || hasard(x * 3 + y * 29) < 50);
    }
}

// ============================================================================
// Voie lactée : l'observatoire, une galaxie, et les constellations de tes touches
// ============================================================================

#    define COLLINE 96

typedef struct { uint8_t x, y; } etoile_t;
#    define CONST_MAX 10
static etoile_t constellation[CONST_MAX];
static uint8_t  const_n   = 0;
static uint16_t const_vie = 0; // images avant disparition

static void allumer_etoile(uint8_t x, uint8_t rangee, bool gauche) {
    if (const_n && const_vie > 152) return; // pas plus de trois étoiles par seconde
    if (const_n >= CONST_MAX || const_vie < 40) const_n = 0; // on commence une autre figure
    // La place de la touche sur le clavier donne la place de l'étoile
    const uint8_t haut = gauche ? 8 : 56, pas = gauche ? 13 : 7;
    constellation[const_n++] = (etoile_t){MIN(29, x + 1), haut + rangee * pas + hasard(frappes * 3) % (gauche ? 9 : 5)};
    const_vie                = 160;
}

// Angle (0-255) d'un point, par approximation du premier octant
static uint8_t angle(int16_t dx, int16_t dy) {
    const int16_t ax = ABS(dx), ay = ABS(dy);
    if (!ax && !ay) return 0;
    uint8_t a = ax > ay ? ay * 32 / ax : 64 - ax * 32 / ay;
    if (dx < 0) a = 128 - a;
    return dy < 0 ? -a : a;
}

static void decor_galaxie(bool gauche, uint32_t t) {
    const int16_t decal = gauche ? 0 : 40;

    ciel_etoile(gauche ? 60 : 190, 30, COLLINE - 14, t);

    if (gauche) {
        // La Voie lactée monte en diagonale, avec sa veine sombre
        for (uint8_t x = 0; x < LARG; x++) {
            for (uint8_t y = 0; y < COLLINE - 6; y++) {
                const int16_t axe   = 74 - x * 2 + onde(y * 3 + 40) / 16; // centre de la bande
                const int16_t d     = ABS(y - axe);
                const int16_t veine = ABS(y - axe - 3 - onde(x * 9) / 30);
                int16_t       l     = 120 - d * 7 + onde(x * 17 + y * 5 + t / 90) / 5 + (hasard(x * 7 + y * 43) >> 3);
                if (veine < 4) l -= 90 - veine * 18;
                if (l > trame(x, y)) pixel(x, y, true);
            }
        }
    } else {
        // Galaxie spirale : le rayon et l'angle de chaque point sont calculés une fois
        enum { GX = 32, GY = 46 };
        static uint8_t rayon[GX][GY], cap[GX][GY];
        static bool    pret = false;
        if (!pret) {
            for (int16_t x = 0; x < GX; x++) {
                for (int16_t y = 0; y < GY; y++) {
                    // Vue inclinée : on redresse avant de mesurer
                    const int16_t dx = (x - 16) * 4, dy = (y - 23) * 4;
                    const int16_t u = (dx * 7 + dy * 5) / 8, v = (dy * 7 - dx * 5) * 3 / 16;
                    uint16_t      r = 0;
                    while ((uint32_t)(r + 1) * (r + 1) <= (uint32_t)((int32_t)u * u + (int32_t)v * v * 4)) r++;
                    rayon[x][y] = MIN(255, r);
                    cap[x][y]   = angle(u, v * 2);
                }
            }
            pret = true;
        }
        const uint16_t tour = t / 60;
        for (uint8_t x = 0; x < GX; x++) {
            for (uint8_t y = 0; y < GY; y++) {
                const uint8_t r = rayon[x][y];
                if (r > 96) continue;
                // Deux bras, enroulés ; un bulbe brillant au centre
                const int16_t bras = onde(cap[x][y] * 2 + r * 4 - tour);
                int16_t       l    = 150 - r * 3 / 2 + bras * (r < 14 ? r : 14) / 13 + elan / 7;
                if (r < 22) l += (22 - r) * 12;
                if (l > trame(x, y)) pixel(x, y + 4, true);
            }
        }
    }

    etoile_filante(t);

    // Constellation : les étoiles se relient à mesure que tu tapes
    if (const_vie) const_vie--;
    if (const_vie && const_n) {
        const uint8_t force = const_vie < 60 ? const_vie * 4 : 240;
        for (uint8_t i = 0; i < const_n; i++) {
            const etoile_t e = constellation[i];
            if (i) {
                const etoile_t a = constellation[i - 1];
                // Le dernier trait se trace sous tes yeux
                const uint8_t n = MAX(ABS(e.x - a.x), ABS(e.y - a.y)), fin = i == const_n - 1 ? MIN(n, (160 - const_vie) * 5) : n;
                for (uint8_t passe = 0; passe < 2; passe++) { // un sillon noir, puis le trait
                    for (uint8_t k = 0; k < fin; k++) {
                        const int16_t x = a.x + (e.x - a.x) * k / n, y = a.y + (e.y - a.y) * k / n;
                        if (!passe) bloc(x - 1, y - 1, 3, 3, false);
                        else if (k % 4 != 3 && force > trame(x, y)) pixel(x, y, true);
                    }
                }
            }
        }
        for (uint8_t i = 0; i < const_n; i++) {
            const etoile_t e    = constellation[i];
            const bool     vive = i == const_n - 1 && const_vie > 148;
            if (force < 60 && (i & 1)) continue;
            bloc(e.x - 2, e.y - 2, 5, 5, false);
            bloc(e.x - 1 - vive, e.y, 3 + vive * 2, 1, true);
            bloc(e.x, e.y - 1 - vive, 1, 3 + vive * 2, true);
        }
    }

    // Colline
    for (uint8_t x = 0; x < LARG; x++) {
        const int16_t xm = x + decal;
        const uint8_t y0 = COLLINE - onde(xm * 3 + 10) / 24;
        for (uint8_t y = y0; y < RIVE; y++) {
            pixel(x, y, y == y0 || (hasard(xm * 5 + y * 31) < 26 && y > y0 + 2));
        }
    }
    if (gauche) {
        // Observatoire : la coupole pivote et la lunette suit
        const uint8_t bas = COLLINE - 3;
        bloc(5, bas - 9, 19, 10, false);
        bloc(5, bas - 9, 1, 10, true);
        bloc(23, bas - 9, 1, 10, true);
        bloc(4, bas - 10, 21, 2, true);
        bloc(12, bas - 5, 4, 6, true); // porte
        bloc(8, bas - 5, 2, 2, true);
        bloc(18, bas - 5, 2, 2, true);
        for (int8_t dx = -9; dx <= 9; dx++) {
            int8_t h = 0;
            while ((h + 1) * (h + 1) + dx * dx <= 86) h++;
            for (int8_t k = 0; k <= h; k++) pixel(14 + dx, bas - 11 - k, k == h || dx == -9 || dx == 9 || trame(14 + dx, bas - 11 - k) < 90 + dx * 9);
        }
        const int8_t fente = onde(t / 110) / 42;
        for (int8_t k = 1; k < 10; k++) bloc(13 + fente, bas - 11 - k, 3, 1, false);
        ligne(14 + fente, bas - 13, 14 + fente * 2, bas - 24, true);
        ligne(15 + fente, bas - 13, 15 + fente * 2, bas - 24, true);
    } else {
        poser_dessin(ASTRONOME[0], 13, 14, 12, 9, COLLINE - 10);
    }
}

// ============================================================================

static void dessiner_paysage(bool gauche, uint32_t t) {
    switch (etat.decor) {
        case DECOR_JARDIN: decor_jardin(gauche, t); break;
        case DECOR_LUCIOLES: decor_lucioles(gauche, t); break;
        case DECOR_GALAXIE: decor_galaxie(gauche, t); break;
        default: decor_aurore(gauche, t);
    }
}

// Appelé à chaque touche, pour ce qui ne passe pas par eclat[]
static void decor_touche(uint8_t x, uint8_t rangee, bool gauche) {
    if (etat.decor == DECOR_JARDIN) detacher_petale(gauche ? x : x / 2, gauche ? 18 + hasard(frappes) % 26 : 8 + hasard(frappes) % 30);
    if (etat.decor == DECOR_LUCIOLES) lacher_luciole(x);
    if (etat.decor == DECOR_GALAXIE) allumer_etoile(x, rangee, gauche);
}
