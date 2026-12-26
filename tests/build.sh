#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Compiles the real keymap for this PC, with the real sources of QMK. Produces, in tests/build:
#   keyboard_simulator            typing
#   keyboard_simulator_home_row   typing, with HOME_ROW_MODS
#   display_simulator             lights and screens
#   layout_dump                   layout tables, for the tools
set -eu
cd "$(dirname "$0")"

qmk=${QMK:-../.sources/qmk_firmware}
keymap=../keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol
build=build
mkdir -p "$build"

warnings="-Wall -Werror -Wno-error=unused-function"
flags="-std=gnu11 -funsigned-char -fshort-enums -fcommon -g -fsanitize=address,undefined $warnings"

# What QMK's own build would define for this keyboard.
defines='-DMATRIX_ROWS=10 -DMATRIX_COLS=6 -DQMK_KEYBOARD_H="fake_keyboard.h" -DQMK_KEYBOARD="test" -DQMK_KEYMAP="test"
  -DPRODUCT="test" -DMANUFACTURER="test" -DDEVICE_VER=1 -DVENDOR_ID=1 -DPRODUCT_ID=1 -DEEPROM_TEST_HARNESS
  -DEEPROM_ENABLE -DEXTRAKEY_ENABLE -DMAX_DEFERRED_EXECUTORS=1 -DDEBOUNCE=5 -DSEND_STRING_ENABLE -DMAGIC_ENABLE'
display_defines='-DSPLIT_KEYBOARD -DOLED_ENABLE -DRGB_MATRIX_ENABLE -DRGB_MATRIX_LED_COUNT=70
  -DRGB_MATRIX_SPLIT={35,35} -DRGB_MATRIX_WS2812 -DOLED_MATRIX_SIZE=512'

includes="-Isimulator -I$keymap -I$qmk"
for directory in quantum quantum/keymap_extras quantum/logging quantum/process_keycode quantum/sequencer \
    quantum/bootmagic quantum/nvm quantum/nvm/eeprom quantum/send_string quantum/split_common quantum/rgb_matrix \
    quantum/rgb_matrix/animations quantum/rgb_matrix/animations/runners platforms platforms/test \
    platforms/test/drivers tmk_core tmk_core/protocol drivers drivers/oled drivers/led lib/lib8tion \
    lib/printf/src lib/printf/src/printf; do
    includes="$includes -I$qmk/$directory"
done
includes="$includes -include $keymap/config.h -include keymap_introspection_stub.h"

qmk_sources=
for source in quantum/keymap_introspection quantum/process_keycode/process_oneshot \
    quantum/process_keycode/process_quantum quantum/process_keycode/process_default_layer quantum/process_keycode/process_magic quantum/action \
    quantum/action_layer quantum/action_tapping quantum/action_util quantum/keymap_common quantum/keycode_config \
    quantum/quantum quantum/eeconfig quantum/bitwise quantum/nvm/eeprom/nvm_eeconfig quantum/logging/debug \
    platforms/test/eeprom platforms/test/timer platforms/timer tmk_core/protocol/usb_device_state \
    tmk_core/protocol/host tmk_core/protocol/report tmk_core/protocol/usb_util; do
    qmk_sources="$qmk_sources $qmk/$source.c"
done

# Lists the sources of the keymap from rules.mk, so that the tests never miss a file.
keymap_sources=$(sed -n 's/^SRC += //p' "$keymap/rules.mk" | tr ' ' '\n' | sed "s|^|$keymap/|")
typing_sources=$(echo "$keymap_sources" | sed '/status_sync.c/,$d')

# $1: output, $2: simulator, $3: sources of the keymap, $4: extra options
compile() {
    # shellcheck disable=SC2086 # the lists are meant to be split
    gcc $flags $defines $4 $includes "simulator/$2" simulator/firmware_stubs.c $3 $qmk_sources -o "$build/$1"
}

jobs=
# shellcheck disable=SC2086
gcc $flags $defines $includes simulator/layout_dump.c "$keymap/layouts.c" "$keymap/characters.c" -o "$build/layout_dump" &
jobs="$jobs $!"
compile keyboard_simulator keyboard_simulator.c "$typing_sources" "" &
jobs="$jobs $!"
compile keyboard_simulator_home_row keyboard_simulator.c "$typing_sources" "-DHOME_ROW_MODS" &
jobs="$jobs $!"
compile display_simulator display_simulator.c "$keymap_sources" "$display_defines ${DISPLAY_OPTIONS:-}" &
jobs="$jobs $!"
for job in $jobs; do wait "$job"; done # stops at the first failure, unlike a bare "wait"
