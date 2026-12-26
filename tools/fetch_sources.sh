#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Downloads the projects that the tools and tests read, at the versions they were checked with.
set -eu
cd "$(dirname "$0")/.."
mkdir -p .sources
cd .sources

# $1: directory, $2: repository, $3: commit
fetch() {
    [ -d "$1" ] && return
    git init -q "$1"
    git -C "$1" fetch -q --depth 1 "$2" "$3"
    git -C "$1" checkout -q FETCH_HEAD
}

fetch qmk_firmware https://github.com/qmk/qmk_firmware 6edd6171afbf32db7149817868f47aadf6259ebe
git -C qmk_firmware submodule -q update --init --depth 1 lib/printf
fetch ergol https://github.com/Nuclear-Squid/ergol 03c6c7c8b329d53dcf9c8a5b40a82f75e80b64c1
# Only the layouts of macOS: the rest of CLDR is huge.
if [ ! -d cldr ]; then
    git init -q cldr
    git -C cldr sparse-checkout set keyboards/osx
    git -C cldr fetch -q --depth 1 --filter=blob:none https://github.com/unicode-org/cldr 1e28c0fbb43b719b43127432f0a86323578789a4
    git -C cldr checkout -q FETCH_HEAD
fi
fetch kalamine https://github.com/OneDeadKey/kalamine a9724bf6e93a34c740f9349b8811b2e51cc62c41
