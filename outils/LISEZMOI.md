# Tests et générateurs

Le vrai code du clavier est compilé pour le PC avec les vraies sources de QMK. Un
clavier US International, AZERTY ou bépo simulé relit ensuite ses frappes.

    ./preparer.sh   # récupère QMK, Ergo-L et kalamine aux versions vérifiées
    ./tester.sh     # compile et lance tous les tests

Il faut Linux avec gcc, Python 3.11 ou plus, PyYAML, Pillow, `rsvg-convert`, et les
données X11 (`libx11-data`, `xkb-data`) qui servent de référence.

| Fichier | Rôle |
|---|---|
| `audit_bepo.py` | compare la table bépo à la référence, touche par touche |
| `test_bepo.py`, `test_ergol.py` | tous les caractères et accents, sur trois PC et trois modes Unicode |
| `test3.py` | pouces, raccourcis, mods sur la rangée de repos |
| `test_maj.py` | Maj tapée, annulée, maintenue |
| `test_rep.py` | répétition d'une touche maintenue |
| `test_vague.py` | animation au changement de disposition |
| `endurance.py` | frappe au hasard : rien ne doit rester enfoncé |
| `sim.py`, `test.py`, `scenes.py`, `oled2.py` | outils communs |
| `gen_ergol.py`, `gen_mortes.py`, `glyphs.py` | produisent les tables et la police |
| `draw.py` | produit les images des couches |
| `analyse.py` | compare bépo et Ergo-L (français, anglais, code) |
