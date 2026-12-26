#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Compile puis lance tous les tests. S'arrête au premier écart.
set -e
cd "$(dirname "$0")"
./compiler.sh
for t in audit_bepo test_bepo test_ergol test3 test_maj test_rep test_vague endurance; do
    echo "== $t"
    python3 "$t.py" > "/tmp/$t.txt" 2>&1 || { cat "/tmp/$t.txt"; exit 1; }
    if grep -nE "[ée]carts ?:? ?([1-9]|\[[^]])|False" "/tmp/$t.txt"; then echo "ÉCHEC : $t"; exit 1; fi
done
echo "Tout est bon."
