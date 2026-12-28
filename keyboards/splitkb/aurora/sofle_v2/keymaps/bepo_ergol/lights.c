// SPDX-License-Identifier: GPL-2.0-or-later
#include "lights.h"

#include QMK_KEYBOARD_H

#ifdef RGB_MATRIX_ENABLE

#    include "key_views.h"
#    include "layers.h"
#    include "layout_wave.h"
#    include "status_sync.h"

/** A color at full brightness. The general brightness is applied when it is sent to the LED. */
typedef struct {
    uint8_t red, green, blue;
} color_t;

#    define FULL_STRENGTH 255
#    define KEYBOARD_WIDTH 224 // QMK's unit for LED positions, both halves included

// The wave has a short rising edge in front, and a long tail behind.
#    define WAVE_EDGE 14
#    define WAVE_TAIL 80
#    define WAVE_TRAVEL (KEYBOARD_WIDTH + WAVE_EDGE + WAVE_TAIL)
#    define WAVE_FOAM_THRESHOLD 215  // above this strength, the crest turns white
#    define WAVE_VISIBLE_STRENGTH 60 // below it, the usual RGB effect shows through

/** Effect of the layout wave on one LED. */
typedef struct {
    uint8_t strength;  // of the wave itself
    uint8_t remaining; // share of its normal color the LED keeps, darkened ahead of the wave
} wave_effect_t;

static const color_t role_colors[ROLE_COUNT] = {
    [ROLE_OFF]            = {0, 0, 0},
    [ROLE_BACKGROUND]     = {10, 10, 10},
    [ROLE_LETTER]         = {70, 70, 60},   // soft white
    [ROLE_HOME]           = {0, 70, 255},   // blue
    [ROLE_SIGN]           = {255, 200, 60}, // warm white
    [ROLE_DIGIT]          = {0, 255, 40},   // green
    [ROLE_MOVED]          = {255, 0, 110},  // pink
    [ROLE_DEAD_KEY]       = {255, 80, 0},   // orange
    [ROLE_ACCENTED]       = {255, 80, 0},
    [ROLE_SHIFT]          = {255, 170, 0}, // yellow
    [ROLE_MODIFIER]       = {45, 0, 90},   // dim purple
    [ROLE_NAVIGATION]     = {0, 220, 220}, // cyan
    [ROLE_FUNCTION]       = {0, 60, 255},
    [ROLE_SHORTCUT]       = {255, 0, 110},
    [ROLE_ERASE]          = {255, 0, 0}, // red
    [ROLE_ENTER]          = {0, 255, 40},
    [ROLE_TO_NAVIGATION]  = {0, 220, 220}, // the color of the layer it opens
    [ROLE_TO_NUMBERS]     = {0, 255, 40},
    [ROLE_ALTGR]          = {255, 80, 0},
    [ROLE_SETTING]        = {60, 60, 60},
    [ROLE_ACTIVE_SETTING] = {0, 255, 40},
};

static const color_t settings_layer_color = {120, 120, 120};

/** Underglow at rest: it tells which layout the computer is supposed to use. */
static const color_t host_colors[HOST_LAYOUT_COUNT] = {
    [HOST_US]              = {0, 40, 255},
    [HOST_AZERTY]          = {130, 130, 130},
    [HOST_BEPO]            = {140, 0, 255},
    [HOST_ERGOL]           = {255, 0, 90},
    [HOST_AZERTY_STANDARD] = {130, 130, 130},
    [HOST_AZERTY_BASIC]    = {130, 130, 130},
    [HOST_AZERTY_PLAIN]    = {130, 130, 130},
};

static const color_t wave_colors[] = {
    [LAYOUT_BEPO]  = {0, 50, 255},
    [LAYOUT_ERGOL] = {255, 80, 0},
};

/** Chooses the color of the underglow: the current mode or, at rest, the computer's layout. */
static color_t underglow_color(const keyboard_status_t *status) {
    if (status->pending_accent) return role_colors[ROLE_DEAD_KEY];
    switch (get_highest_layer(layer_state)) {
        case LAYER_SETTINGS:
            return settings_layer_color;
        case LAYER_NUMBERS:
            return role_colors[ROLE_DIGIT];
        case LAYER_NAVIGATION:
            return role_colors[ROLE_NAVIGATION];
    }
    if (status->altgr) return role_colors[ROLE_ALTGR];
    if (status->caps_lock) return role_colors[ROLE_ERASE];
    if (status->mods & MOD_MASK_SHIFT) return role_colors[ROLE_SHIFT];
    return host_colors[status->host_layout];
}

/** Slow pulse between 45 % and 100 %, once per second, for what waits for a letter. */
static uint8_t breathing_strength(void) {
    const uint16_t phase = timer_read() & 1023;
    const uint16_t rise  = phase < 512 ? phase / 2 : (1023 - phase) / 2;
    return 115 + rise * 140 / 256;
}

/**
 * Computes the effect of the wave on an LED. It runs left to right towards Ergo-L, right to left
 * towards bépo, so that the direction alone tells which layout was chosen.
 */
static wave_effect_t wave_effect(uint8_t led, typing_layout_t layout) {
    const uint16_t age      = layout_wave_age();
    const uint8_t  led_x    = g_led_config.point[led].x;
    const int16_t  distance = layout == LAYOUT_ERGOL ? led_x : KEYBOARD_WIDTH - led_x;
    const int16_t  front    = (int32_t)age * WAVE_TRAVEL / LAYOUT_WAVE_LIGHTS_DURATION - WAVE_EDGE;
    const int16_t  behind   = front - distance; // how far the wave has gone past this LED

    if (behind <= -WAVE_EDGE) return (wave_effect_t){0, FULL_STRENGTH - MIN(200, age * 4 / 3)};
    if (behind < 0) return (wave_effect_t){(behind + WAVE_EDGE) * 255 / WAVE_EDGE, FULL_STRENGTH};
    if (behind < WAVE_TAIL) return (wave_effect_t){(WAVE_TAIL - behind) * 255 / WAVE_TAIL, FULL_STRENGTH};
    return (wave_effect_t){0, FULL_STRENGTH};
}

/** Mixes one color channel of an LED with the wave. */
static uint8_t mix_channel(uint8_t normal, uint8_t normal_strength, uint8_t wave, uint8_t wave_strength) {
    const uint8_t foam = wave_strength > WAVE_FOAM_THRESHOLD ? (wave_strength - WAVE_FOAM_THRESHOLD) * 2 : 0;
    return MIN(255, normal * normal_strength / 255 + wave * wave_strength / 255 + foam);
}

/** Lays the wave over a color. */
static color_t blend_wave(color_t color, uint8_t strength, wave_effect_t effect, typing_layout_t layout) {
    const color_t wave = wave_colors[layout];
    const uint8_t kept = (uint16_t)strength * effect.remaining / 255 * (255 - effect.strength) / 255;
    return (color_t){
        .red   = mix_channel(color.red, kept, wave.red, effect.strength),
        .green = mix_channel(color.green, kept, wave.green, effect.strength),
        .blue  = mix_channel(color.blue, kept, wave.blue, effect.strength),
    };
}

/** Sends a color to an LED, at the brightness chosen by the user. */
static void set_led(uint8_t led, color_t color, uint8_t strength) {
    const uint16_t brightness = (uint16_t)rgb_matrix_get_val() * strength / 255;
    rgb_matrix_set_color(led, color.red * brightness / 255, color.green * brightness / 255, color.blue * brightness / 255);
}

/** Tells whether the wave is crossing the keys. The screens keep playing a little longer. */
static bool wave_is_on_lights(void) {
    return layout_wave_is_playing() && layout_wave_age() < LAYOUT_WAVE_LIGHTS_DURATION;
}

/** Lights an LED with its normal color, plus the wave if there is one. */
static void light_led(uint8_t led, color_t color, uint8_t strength, typing_layout_t layout) {
    if (wave_is_on_lights()) {
        color    = blend_wave(color, strength, wave_effect(led, layout), layout);
        strength = FULL_STRENGTH;
    }
    set_led(led, color, strength);
}

/** Draws nothing but the wave, over the RGB effect the user chose instead of the help colors. */
static void draw_wave_only(uint8_t first_led, uint8_t end_led, typing_layout_t layout) {
    if (!wave_is_on_lights()) return;
    for (uint8_t led = first_led; led < end_led; led++) {
        const wave_effect_t effect = wave_effect(led, layout);
        if (effect.strength <= WAVE_VISIBLE_STRENGTH) continue;
        set_led(led, blend_wave((color_t){0, 0, 0}, 0, effect, layout), FULL_STRENGTH);
    }
}

/** Lights the LEDs under the keyboard. */
static void draw_underglow(uint8_t first_led, uint8_t end_led, const keyboard_status_t *status) {
    const color_t color    = underglow_color(status);
    const uint8_t strength = status->pending_accent ? breathing_strength() : FULL_STRENGTH;
    for (uint8_t led = first_led; led < end_led; led++) {
        if (g_led_config.flags[led] & LED_FLAG_UNDERGLOW) light_led(led, color, strength, status->layout);
    }
}

/** Lights the keys, each with the color of its role. */
static void draw_keys(uint8_t first_led, uint8_t end_led, const keyboard_status_t *status) {
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t column = 0; column < MATRIX_COLS; column++) {
            const uint8_t led = g_led_config.matrix_co[row][column];
            if (led == NO_LED || led < first_led || led >= end_led) continue;
            const key_role_t role     = key_view(row, column).role;
            const uint8_t    strength = role == ROLE_ACCENTED ? breathing_strength() : FULL_STRENGTH;
            light_led(led, role_colors[role], strength, status->layout);
        }
    }
}

void lights_init(void) {
    if (rgb_matrix_config.mode > RGB_MATRIX_NONE && rgb_matrix_config.mode < RGB_MATRIX_EFFECT_MAX) return;
    // Not rgb_matrix_mode(), which does nothing while the lights are switched off.
    rgb_matrix_config.mode = RGB_MATRIX_DEFAULT_MODE;
    eeconfig_force_flush_rgb_matrix();
}

void lights_draw(uint8_t first_led, uint8_t end_led) {
    const keyboard_status_t *status = current_status();
    if (!status->help_colors) {
        draw_wave_only(first_led, end_led, status->layout);
        return;
    }
    draw_underglow(first_led, end_led, status);
    draw_keys(first_led, end_led, status);
}

#endif // RGB_MATRIX_ENABLE
