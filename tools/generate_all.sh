#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Rebuilds every generated file: tables, font, images, printable sheets and data of the web site.
set -eu
cd "$(dirname "$0")/.."

python3 -m tools.generate_dead_key_tables
python3 -m tools.generate_font
tests/build.sh # the next tools read the compiled firmware
python3 -m tools.generate_site_data
python3 -m tools.analyze_layouts
python3 -m tools.draw_layers
python3 -m tools.draw_lights
python3 -m tools.draw_sheets
