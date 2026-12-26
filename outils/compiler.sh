#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Compile le vrai moteur du clavier pour le PC, avec les vraies sources de QMK :
#   t   : frappe        th : frappe, avec MODS_REPOS        vis : lumières et écrans
set -e
cd "$(dirname "$0")"
Q=${SOURCES:-.sources}/qmk_firmware
K=../keyboards/splitkb/aurora/sofle_v2/keymaps/bepo
DRAP="-std=gnu11 -funsigned-char -fshort-enums -fcommon -Wall -g -fsanitize=address,undefined"
DEF='-DMATRIX_ROWS=10 -DMATRIX_COLS=6 -DQMK_KEYBOARD_H="kb.h" -DQMK_KEYBOARD="t" -DQMK_KEYMAP="t" -DPRODUCT="t" -DMANUFACTURER="t" -DDEVICE_VER=1 -DVENDOR_ID=1 -DPRODUCT_ID=1 -DEEPROM_TEST_HARNESS -DEEPROM_ENABLE -DEXTRAKEY_ENABLE -DMAX_DEFERRED_EXECUTORS=1 -DDEBOUNCE=5 -DSEND_STRING_ENABLE'
VIS='-DSPLIT_KEYBOARD -DOLED_ENABLE -DRGB_MATRIX_ENABLE -DRGB_MATRIX_LED_COUNT=70 -DRGB_MATRIX_SPLIT={35,35} -DRGB_MATRIX_WS2812'
INC="-I. -I$K -I$Q"
for d in quantum quantum/keymap_extras quantum/logging quantum/process_keycode quantum/sequencer quantum/bootmagic quantum/nvm quantum/nvm/eeprom quantum/send_string quantum/split_common quantum/rgb_matrix quantum/rgb_matrix/animations quantum/rgb_matrix/animations/runners platforms platforms/test platforms/test/drivers tmk_core tmk_core/protocol drivers drivers/oled drivers/led lib/lib8tion lib/printf/src lib/printf/src/printf; do INC="$INC -I$Q/$d"; done
INC="$INC -include $K/config.h -include keymap_introspection_stub.h"
S="$K/bepo_host.c"
for f in quantum/keymap_introspection quantum/process_keycode/process_oneshot quantum/process_keycode/process_quantum quantum/process_keycode/process_default_layer quantum/action quantum/action_layer quantum/action_tapping quantum/action_util quantum/keymap_common quantum/keycode_config quantum/quantum quantum/eeconfig quantum/bitwise quantum/nvm/eeprom/nvm_eeconfig quantum/logging/debug platforms/test/eeprom platforms/test/timer platforms/timer tmk_core/protocol/usb_device_state tmk_core/protocol/host tmk_core/protocol/report tmk_core/protocol/usb_util; do S="$S $Q/$f.c"; done
gcc $DRAP $DEF $INC main.c $S -o t
gcc $DRAP $DEF -DMODS_REPOS $INC main.c $S -o th
gcc $DRAP $DEF $VIS $INC vis.c $K/visuel.c $S -o vis
