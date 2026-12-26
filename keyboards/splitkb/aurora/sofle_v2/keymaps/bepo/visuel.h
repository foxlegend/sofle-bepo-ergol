// SPDX-License-Identifier: GPL-2.0-or-later
// Couleurs d'aide sur les LED et aide-mémoire animé sur les deux écrans.
#pragma once
#include "bepo_host.h"

// Couches et touches de la keymap que les couleurs doivent reconnaître
#define COUCHE_NAV 2
#define COUCHE_NUM 3
#define COUCHE_REGL 4

void visuel_init(void);  // keyboard_post_init_user
void visuel_sync(void);  // housekeeping_task_user
void visuel_leds(uint8_t led_min, uint8_t led_max); // rgb_matrix_indicators_advanced_user
void visuel_oled(void);  // oled_task_user
