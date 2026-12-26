#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Récupère les sources dont les tests ont besoin, aux versions vérifiées.
set -e
cd "$(dirname "$0")"
mkdir -p .sources && cd .sources
prendre() { # dossier, dépôt, version
    [ -d "$1" ] && return
    git init -q "$1" && git -C "$1" fetch -q --depth 1 "$2" "$3" && git -C "$1" checkout -q FETCH_HEAD
}
prendre qmk_firmware https://github.com/qmk/qmk_firmware 6edd6171afbf32db7149817868f47aadf6259ebe
git -C qmk_firmware submodule -q update --init --depth 1 lib/printf
prendre ergol https://github.com/Nuclear-Squid/ergol 03c6c7c8b329d53dcf9c8a5b40a82f75e80b64c1
prendre kalamine https://github.com/OneDeadKey/kalamine a9724bf6e93a34c740f9349b8811b2e51cc62c41
