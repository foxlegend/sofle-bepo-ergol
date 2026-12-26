// SPDX-License-Identifier: GPL-2.0-or-later
#include "screen.h"

#include QMK_KEYBOARD_H

#ifdef OLED_ENABLE

#    include "canvas.h"
#    include "cheat_sheet.h"
#    include "icons.h"
#    include "layout_banner.h"
#    include "layout_wave.h"
#    include "legends.h"
#    include "pixel_math.h"
#    include "scenes/scene.h"
#    include "status_sync.h"
#    include "sync_timer.h"
#    include "typing_activity.h"

// In normal typing, Shift, AltGr and accents are brief: help only comes if the user hesitates.
#    define SHIFT_HESITATION 350 // ms
#    define ALTGR_HESITATION 200 // ms

#    define STATUS_TEXT_Y (STATUS_LINE_Y + 3)

/** Transition between the scene and the cheat sheet. */
typedef struct {
    sheet_t  wanted;      // sheet that matches the keyboard now
    uint32_t wanted_time; // since when
    sheet_t  shown;       // sheet on the screen, or fading out
    uint32_t shown_time;  // since when
    bool     is_open;     // the sheet is asked for, and the user hesitated long enough
    uint8_t  opacity;     // 0 is the scene, 255 the sheet
} sheet_transition_t;

/** Returns how long the user must hesitate before a sheet appears, in ms. */
static uint16_t hesitation_before(sheet_t sheet, const keyboard_status_t *status) {
    if (status->pinned_sheet) return 0;
    if (sheet == SHEET_SHIFT || sheet == SHEET_ACCENT) return SHIFT_HESITATION;
    if (sheet == SHEET_ALTGR) return ALTGR_HESITATION;
    return 0; // the user holds a layer key: show it at once
}

/** Advances the transition: which sheet to show, and how opaque it is. */
static void update_transition(sheet_transition_t *transition, uint32_t time, const keyboard_status_t *status) {
    static uint32_t previous_time = 0;
    const uint8_t   elapsed       = MIN(200, time - previous_time);
    previous_time                 = time;

    const sheet_t wanted = cheat_sheet_wanted(status);
    if (wanted != transition->wanted) {
        transition->wanted      = wanted;
        transition->wanted_time = time;
    }
    transition->is_open = wanted != SHEET_NONE && time - transition->wanted_time >= hesitation_before(wanted, status);

    if (transition->is_open && (transition->shown != wanted || transition->opacity == 0)) {
        transition->shown      = wanted;
        transition->shown_time = time;
    }
    if (transition->is_open) {
        transition->opacity = MIN(255, transition->opacity + elapsed * 3 / 2);
    } else {
        transition->opacity = transition->opacity > elapsed ? transition->opacity - elapsed : 0;
    }
}

/** Mixes the current picture with the scene, down to the bottom of the cheat sheet. */
static void dissolve_into_scene(const picture_t *scene, uint8_t opacity) {
    for (uint8_t y = 0; y < CHEAT_SHEET_HEIGHT; y++) {
        for (uint8_t x = 0; x < SCREEN_WIDTH; x++) {
            if (dither_threshold(x, y) >= opacity) canvas_set(x, y, picture_get(scene, x, y));
        }
    }
}

/** Draws the cheat sheet over the scene, if there is one to see. */
static void draw_sheet(const sheet_transition_t *transition, bool is_left, uint32_t time, bool blink, const picture_t *scene, const keyboard_status_t *status) {
    if (!transition->opacity) return;
    // A sheet that is fading out while another one is waiting gives way to it.
    const bool    keeps_shown = transition->is_open || transition->wanted == SHEET_NONE;
    const sheet_t sheet       = keeps_shown ? transition->shown : transition->wanted;
    cheat_sheet_draw(sheet, is_left, time - transition->shown_time, blink, status);
    dissolve_into_scene(scene, transition->opacity);
}

/** Draws the name of the layout that was just chosen. Any help asked for meanwhile comes first. */
static void draw_banner(const sheet_transition_t *transition, bool is_left, const picture_t *scene, const keyboard_status_t *status) {
    const bool another_sheet_is_open = transition->is_open && transition->wanted != SHEET_SETTINGS;
    if (!layout_wave_is_playing() || another_sheet_is_open) return;

    static picture_t under;
    canvas_save(&under);
    layout_banner_draw(status->layout, is_left, scene, &under);
}

/** Draws the icons of the modifiers in use. */
static void draw_modifiers(bool blink, const keyboard_status_t *status) {
    if (status->caps_lock) {
        canvas_glyph(26, STATUS_TEXT_Y, ICON_CAPS_LOCK, blink);
    } else if (status->mods & MOD_MASK_SHIFT) {
        canvas_glyph(26, STATUS_TEXT_Y, ICON_SHIFT, true);
    }
    if (status->mods & MOD_MASK_CTRL) {
        canvas_glyph(20, STATUS_TEXT_Y, ICON_CTRL, true);
    } else if (status->mods & MOD_BIT(KC_LALT)) {
        canvas_glyph(20, STATUS_TEXT_Y, ICON_ALT, true);
    } else if (status->mods & MOD_MASK_GUI) {
        canvas_glyph(20, STATUS_TEXT_Y, legend_of_gui(status), true);
    }
}

/** Draws the line at the bottom: the computer's layout, ours, and the modifiers in use. */
static void draw_status_line(bool blink, const keyboard_status_t *status) {
    static const character_t host_names[HOST_LAYOUT_COUNT][2] = {
        [HOST_US]              = {u'U', u'S'},
        [HOST_AZERTY]          = {u'F', u'R'},
        [HOST_BEPO]            = {u'B', u'P'},
        [HOST_ERGOL]           = {u'E', u'L'},
        [HOST_AZERTY_STANDARD] = {u'F', u'N'},
        [HOST_AZERTY_BASIC]    = {u'F', u'B'},
        [HOST_AZERTY_PLAIN]    = {u'F', u'P'},
    };
    canvas_fill(0, STATUS_LINE_Y, SCREEN_WIDTH, 1, true);
    canvas_glyph(1, STATUS_TEXT_Y, host_names[status->host_layout][0], false);
    canvas_glyph(7, STATUS_TEXT_Y, host_names[status->host_layout][1], false);
    canvas_glyph(14, STATUS_TEXT_Y, status->layout == LAYOUT_ERGOL ? u'e' : u'b', false);
    draw_modifiers(blink, status);
}

/** Tells whether nobody is looking. A still picture on all day would leave its mark on the screens. */
static bool must_rest(void) {
#    ifdef RGB_MATRIX_ENABLE
    // QMK only tells the half without the cable that the computer sleeps through its lights.
    if (rgb_matrix_get_suspend_state()) return true;
#    endif
    return last_input_activity_elapsed() > IDLE_TIMEOUT;
}

void screen_draw(void) {
    if (must_rest()) {
        oled_off(); // the next picture switches the screen on again
        return;
    }
    static sheet_transition_t transition = {.wanted = SHEET_NONE, .shown = SHEET_BASE};
    static picture_t          scene;

    const keyboard_status_t *status  = current_status();
    const bool               is_left = is_keyboard_left();
    const uint32_t           time    = sync_timer_read32(); // same time on both halves: one continuous panorama
    const bool               blink   = time & 256;

    typing_activity_update(is_left, time, scene_on_key);
    update_transition(&transition, time, status);

    canvas_clear();
    scene_draw(status->scene, is_left, time);
    canvas_save(&scene);
    draw_sheet(&transition, is_left, time, blink, &scene, status);
    draw_banner(&transition, is_left, &scene, status);
    draw_status_line(blink, status);
    canvas_show();
}

#endif // OLED_ENABLE
