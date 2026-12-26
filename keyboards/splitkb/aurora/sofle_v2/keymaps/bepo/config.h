/* Copyright 2023 splitkb.com <support@splitkb.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#define RGB_MATRIX_SLEEP
#define RGB_MATRIX_KEYPRESSES
#define ENABLE_RGB_MATRIX_SOLID_REACTIVE_SIMPLE
#define ENABLE_RGB_MATRIX_SOLID_SPLASH
#define ENABLE_RGB_MATRIX_RAINBOW_BEACON
#define ENABLE_RGB_MATRIX_CYCLE_LEFT_RIGHT

// --- Ergonomie -------------------------------------------------------------
#define TAPPING_TERM 200     // au-delà (ms), une touche double est « maintenue »
#define PERMISSIVE_HOLD      // couche ouverte dès qu'une touche est tapée pendant l'appui
#define QUICK_TAP_TERM 120   // tapée puis aussitôt maintenue : répétition (Retour arrière)
#define QUICK_TAP_TERM_PER_KEY
#define HOLD_ON_OTHER_KEY_PRESS_PER_KEY
#define ONESHOT_TIMEOUT 2000 // Maj tapée puis oubliée : annulée après 2 s

// Option : Win, Alt, Ctrl, Maj en maintenant A U I E (et N R S T à droite).
// Enlever les // de la ligne suivante pour l'activer.
// #define MODS_REPOS

#ifdef MODS_REPOS
#    define CHORDAL_HOLD
#    define FLOW_TAP_TERM 150
#endif

// --- Couleurs et écrans ----------------------------------------------------
#ifndef SPLIT_LAYER_STATE_ENABLE
#    define SPLIT_LAYER_STATE_ENABLE // l'autre moitié connaît la couche active
#endif
#define SPLIT_TRANSACTION_IDS_USER SYNC_BEPO
#define OLED_UPDATE_INTERVAL 40 // 25 images par seconde
