# SPDX-License-Identifier: GPL-2.0-or-later
# Emplacements communs aux tests et aux générateurs. À lancer depuis ce dossier.
import os
ICI = os.path.dirname(os.path.abspath(__file__))
KM = os.path.join(ICI, '../keyboards/splitkb/aurora/sofle_v2/keymaps/bepo')
IMG = os.path.join(ICI, '../docs/images')
SRC = os.environ.get('SOURCES', os.path.join(ICI, '.sources'))  # rempli par preparer.sh
