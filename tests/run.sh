#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Builds the simulators and runs every test, except those that need a browser.
set -eu
cd "$(dirname "$0")/.."

tests/build.sh
python3 -m unittest discover --start-directory tests --top-level-directory .
node --test tests/site/modules.test.mjs
