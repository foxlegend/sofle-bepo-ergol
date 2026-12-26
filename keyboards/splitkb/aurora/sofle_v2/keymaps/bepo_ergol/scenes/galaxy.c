// SPDX-License-Identifier: GPL-2.0-or-later
// Milky Way and spiral galaxy above an observatory. Keys draw constellations, star after star.
#include QMK_KEYBOARD_H
#include "pixel_math.h"
#include "sky.h"

#define HILL_Y 96
#define GALAXY_WIDTH 32
#define GALAXY_HEIGHT 46
#define GALAXY_TOP 4
#define GALAXY_RADIUS 96 // in quarters of a pixel, like `galaxy_radius`
#define BULGE_RADIUS 22

#define CONSTELLATION_STARS 10
#define CONSTELLATION_LIFE 160 // pictures before it disappears
#define FRESH_LIFE 148         // above this, the last star is still sparkling
#define NEXT_STAR_LIFE 152     // above this, it is too soon for another star
#define FADING_LIFE 60         // below this, the constellation fades
#define EXPIRED_LIFE 40        // below this, a key starts another constellation

/** A star of the constellation. */
typedef struct {
    uint8_t x, y;
} star_t;

/** The constellation drawn by the latest keys. */
static struct {
    star_t   stars[CONSTELLATION_STARS];
    uint8_t  count;
    uint16_t life; // pictures left
} constellation;

static const char *const astronomer[] = {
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

/** Draws the Milky Way: a slanted band of light with a dark lane inside. */
static void draw_milky_way(uint32_t t) {
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        for (uint8_t y = 0; y < HILL_Y - 6; y++) {
            const int16_t axis           = 74 - x * 2 + sine(y * 3 + 40) / 16;
            const int16_t from_axis      = abs(y - axis);
            const int16_t from_dark_lane = abs(y - axis - 3 - sine(x * 9) / 30);
            int16_t       brightness     = 120 - from_axis * 7 + sine(x * 17 + y * 5 + t / 90) / 5 + (noise(x * 7 + y * 43) >> 3);
            if (from_dark_lane < 4) brightness -= 90 - from_dark_lane * 18;
            if (brightness > dither_threshold(x, y)) canvas_set(x, y, true);
        }
    }
}

static uint8_t galaxy_radius[GALAXY_WIDTH][GALAXY_HEIGHT];    // distance of each point to the center
static uint8_t galaxy_direction[GALAXY_WIDTH][GALAXY_HEIGHT]; // its direction, a full turn being 256

/** Measures every point of the galaxy, once: square roots and divisions are too slow to repeat. */
static void measure_galaxy_once(void) {
    static bool is_measured = false;
    if (is_measured) return;
    is_measured = true;

    for (int16_t x = 0; x < GALAXY_WIDTH; x++) {
        for (int16_t y = 0; y < GALAXY_HEIGHT; y++) {
            // The galaxy is seen at an angle: straighten it before measuring.
            const int16_t dx = (x - GALAXY_WIDTH / 2) * 4, dy = (y - GALAXY_HEIGHT / 2) * 4;
            const int16_t u = (dx * 7 + dy * 5) / 8, v = (dy * 7 - dx * 5) * 3 / 16;

            galaxy_radius[x][y]    = MIN(255, square_root((int32_t)u * u + (int32_t)v * v * 4));
            galaxy_direction[x][y] = direction_of(u, v * 2);
        }
    }
}

/** Draws the galaxy: two wound arms that turn slowly around a bright center. */
static void draw_spiral_galaxy(const scene_frame_t *frame) {
    measure_galaxy_once();
    const uint16_t rotation = frame->time / 60;
    for (uint8_t x = 0; x < GALAXY_WIDTH; x++) {
        for (uint8_t y = 0; y < GALAXY_HEIGHT; y++) {
            const uint8_t radius = galaxy_radius[x][y];
            if (radius > GALAXY_RADIUS) continue;
            const int16_t arms       = sine(galaxy_direction[x][y] * 2 + radius * 4 - rotation);
            int16_t       brightness = 150 - radius * 3 / 2 + arms * MIN(radius, 14) / 13 + frame->activity->energy / 7;
            if (radius < BULGE_RADIUS) brightness += (BULGE_RADIUS - radius) * 12;
            if (brightness > dither_threshold(x, y)) canvas_set(x, y + GALAXY_TOP, true);
        }
    }
}

/** Draws a dashed line between two stars, in a dark furrow. Only its first `drawn` steps appear. */
static void draw_link(star_t from, star_t to, uint8_t steps, uint8_t drawn, uint8_t brightness) {
    for (uint8_t pass = 0; pass < 2; pass++) {
        const bool is_furrow = pass == 0;
        for (uint8_t i = 0; i < drawn; i++) {
            const int16_t x = from.x + (to.x - from.x) * i / steps, y = from.y + (to.y - from.y) * i / steps;
            const bool    is_dash = i % 4 != 3 && brightness > dither_threshold(x, y);
            if (is_furrow) canvas_fill(x - 1, y - 1, 3, 3, false);
            if (!is_furrow && is_dash) canvas_set(x, y, true);
        }
    }
}

/** Draws a star of the constellation, bigger when it was just born. */
static void draw_constellation_star(star_t star, bool is_fresh) {
    const uint8_t arm = 1 + is_fresh;
    canvas_fill(star.x - 2, star.y - 2, 5, 5, false);
    canvas_fill(star.x - arm, star.y, 1 + arm * 2, 1, true);
    canvas_fill(star.x, star.y - arm, 1, 1 + arm * 2, true);
}

/** Draws the constellation and makes it one picture older. */
static void draw_constellation(void) {
    if (constellation.life) constellation.life--;
    if (!constellation.life) return;

    const uint8_t brightness = constellation.life < FADING_LIFE ? constellation.life * 4 : 240;
    const uint8_t last       = constellation.count - 1;
    for (uint8_t i = 1; i < constellation.count; i++) {
        const star_t  from = constellation.stars[i - 1], to = constellation.stars[i];
        const uint8_t steps    = MAX(abs(to.x - from.x), abs(to.y - from.y));
        const uint8_t progress = i == last ? MIN(steps, (CONSTELLATION_LIFE - constellation.life) * 5) : steps; // the newest line draws itself
        draw_link(from, to, steps, progress, brightness);
    }
    for (uint8_t i = 0; i < constellation.count; i++) {
        const bool has_gone_out = brightness < 60 && i & 1;
        if (!has_gone_out) draw_constellation_star(constellation.stars[i], i == last && constellation.life > FRESH_LIFE);
    }
}

/** Draws the hill, one line of ground across both screens. */
static void draw_hill(int16_t panorama_x) {
    for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
        const int16_t px    = x + panorama_x;
        const uint8_t ridge = HILL_Y - sine(px * 3 + 10) / 24;
        for (uint8_t y = ridge; y < STATUS_LINE_Y; y++) {
            const bool is_pebble = noise(px * 5 + y * 31) < 26 && y > ridge + 2;
            canvas_set(x, y, y == ridge || is_pebble);
        }
    }
}

/** Draws the walls of the observatory. */
static void draw_observatory_walls(uint8_t base) {
    canvas_fill(5, base - 9, 19, 10, false);
    canvas_fill(5, base - 9, 1, 10, true);
    canvas_fill(23, base - 9, 1, 10, true);
    canvas_fill(4, base - 10, 21, 2, true);
    canvas_fill(12, base - 5, 4, 6, true); // door
    canvas_fill(8, base - 5, 2, 2, true);  // windows
    canvas_fill(18, base - 5, 2, 2, true);
}

/** Draws the dome. Its slit turns slowly, and the telescope follows. */
static void draw_dome(uint8_t base, uint32_t t) {
    const uint8_t bottom = base - 11;
    for (int8_t dx = -9; dx <= 9; dx++) {
        const int8_t height = square_root(86 - dx * dx);
        for (int8_t up = 0; up <= height; up++) {
            const bool is_outline = up == height || dx == -9 || dx == 9;
            canvas_set(14 + dx, bottom - up, is_outline || dither_threshold(14 + dx, bottom - up) < 90 + dx * 9);
        }
    }
    const int8_t slit = sine(t / 110) / 42;
    for (int8_t up = 1; up < 10; up++) canvas_fill(13 + slit, bottom - up, 3, 1, false);
    canvas_line(14 + slit, base - 13, 14 + slit * 2, base - 24);
    canvas_line(15 + slit, base - 13, 15 + slit * 2, base - 24);
}

/** Draws the scene. */
static void draw_galaxy(const scene_frame_t *frame) {
    draw_stars(frame->is_left ? 60 : 190, 30, HILL_Y - 14, frame->time);
    if (frame->is_left) {
        draw_milky_way(frame->time);
    } else {
        draw_spiral_galaxy(frame);
    }
    draw_shooting_star(frame);
    draw_constellation();
    draw_hill(frame->panorama_x);
    if (frame->is_left) {
        draw_observatory_walls(HILL_Y - 3);
        draw_dome(HILL_Y - 3, frame->time);
    } else {
        canvas_sprite(SPRITE(astronomer), 9, HILL_Y - 10);
    }
}

/** Adds a star to the constellation, at a place that recalls the key's. */
static void add_star(const scene_frame_t *frame, uint8_t x, uint8_t row) {
    const bool is_too_soon = constellation.count && constellation.life > NEXT_STAR_LIFE; // three stars per second at most
    if (is_too_soon) return;
    const bool starts_another = constellation.count >= CONSTELLATION_STARS || constellation.life < EXPIRED_LIFE;
    if (starts_another) constellation.count = 0;

    const uint8_t top       = frame->is_left ? 8 : 56; // on the right, leave the galaxy visible
    const uint8_t row_pitch = frame->is_left ? 13 : 7;
    const uint8_t jitter    = noise(frame->activity->key_count * 3) % (frame->is_left ? 9 : 5);

    constellation.stars[constellation.count++] = (star_t){MIN(29, x + 1), top + row * row_pitch + jitter};
    constellation.life                         = CONSTELLATION_LIFE;
}

const scene_t galaxy_scene = {.draw = draw_galaxy, .on_key = add_star};
