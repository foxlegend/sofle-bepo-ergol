# Bépo et Ergo-L sur l'Aurora Sofle v2

[English](README.md) | **Français**

Un firmware QMK qui fait taper en **bépo** ou en **Ergo-L** sur **les ordinateurs où l'on ne peut pas
installer ces dispositions** : un PC de travail verrouillé, un poste partagé, un ordinateur d'école.
L'ordinateur reste en **US International** ou en **AZERTY**, et c'est le clavier qui traduit.

**[Apprendre sur le site](https://foxlegend.github.io/sofle-bepo-ergol/?lang=fr)** : leçons, jeux et
fiches à imprimer, en français et en anglais.

![Le clavier, ses lumières et ses écrans pendant la frappe](docs/images/fr/demo.gif)

Il a été créé pour quelqu'un qui tapait en bépo sur un **TypeMatrix 2030** : les lettres restent là où
ses doigts les attendent. Ce qui a bougé :

| Touche | Nouvelle place |
|---|---|
| W | à gauche de B |
| Tab | pouce gauche, 3e touche |
| % | AltGr + = |
| Maj de droite | Maj du pouce gauche |
| Entrée, Retour arrière | sous les pouces |

## Matériel visé

| | |
|---|---|
| Clavier | **splitkb.com Aurora Sofle v2** (rev1), cible QMK `splitkb/aurora/sofle_v2/rev1` |
| Microcontrôleur | **splitkb.com Liatris**, basé sur le **RP2040**, un par moitié |
| Lumières | RGB par touche et éclairage du dessous |
| Écrans | deux OLED de 128 × 32 pixels |
| Molettes | une par moitié |

Le fichier `.uf2` ne convient qu'à ce matériel. Pour un autre contrôleur, il faut recompiler (voir plus
bas).

## Ce qu'il sait faire

- **Tous les caractères** du bépo et d'Ergo-L, accents et touches mortes compris.
- **Trois réglages de PC** : US International, AZERTY, ou bépo là où il est disponible.
- **Des couches sous les pouces** : navigation, pavé numérique, symboles, réglages.
- **Des lumières utiles** : chaque couche a sa couleur, et les touches qui servent s'allument.
- **Des écrans animés** : aurore, jardin japonais, lucioles, Voie lactée, et un aide-mémoire dès qu'on
  hésite.

| Bépo | Ergo-L |
|---|---|
| ![Bépo](docs/images/fr/bepo.png) | ![Ergo-L](docs/images/fr/ergol.png) |

## État du projet

Le firmware compile, et des tests automatiques relisent ce qu'il tape sur des ordinateurs simulés, dans
les trois réglages. **Il n'a pas encore été essayé sur un vrai clavier.** Gardez votre firmware actuel
sous la main.

## Installer

1. Télécharger le fichier `.uf2` dans **Releases**, à droite de cette page.
2. Débrancher l'USB, puis le câble entre les deux moitiés. Jamais l'inverse.
3. Brancher une moitié en USB et appuyer deux fois vite sur reset. Un lecteur `RPI-RP2` apparaît : y
   copier le fichier.
4. Faire de même avec l'autre moitié, avec le même fichier.
5. Débrancher l'USB, relier les deux moitiés, puis rebrancher l'USB.
6. Dans Windows, choisir « États-Unis (international) » ou « Français (AZERTY) », puis le dire au
   clavier : tenir Retour arrière, puis AltGr, et taper B (US) ou É (AZERTY).

Pour changer de disposition : tenir Retour arrière, puis AltGr, et taper la 2e touche du haut (bépo) ou
la 3e (Ergo-L).

## Les signes rares

Le français, l'anglais et le code ne demandent rien de plus. Quelques signes rares sont écrits autrement : `<=` pour ≤,
`>=` pour ≥, `!=` pour ≠, `2` pour ₂, `^4` pour ⁴. Pour obtenir les vrais, et les accents d'autres langues, sans
installer de logiciel :

1. Ouvrir [`enable_unicode_input.reg`](tools/windows/enable_unicode_input.reg), ou lancer dans une invite de commandes :

       reg add "HKCU\Control Panel\Input Method" /v EnableHexNumpad /t REG_SZ /d 1

2. Fermer la session Windows et la rouvrir.
3. Tenir Retour arrière, puis AltGr, et taper deux fois O (P en Ergo-L) : l'écran affiche `H`.

Ce n'est pas activé au départ, car tant que Windows n'attend pas ces codes, ils peuvent ouvrir un menu. Certains
logiciels les ignorent, comme Firefox.

## Les couches

| Couche | Comment | Plan |
|---|---|---|
| Navigation | tenir Retour arrière | [voir](docs/images/fr/navigation.png) |
| Chiffres | tenir Entrée | [voir](docs/images/fr/numbers.png) |
| Symboles | tenir AltGr | [bépo](docs/images/fr/bepo-altgr.png), [Ergo-L](docs/images/fr/ergol-altgr.png) |
| Accents d'Ergo-L | taper ★ | [voir](docs/images/fr/ergol-star.png) |
| Réglages | tenir Retour arrière, puis AltGr | [voir](docs/images/fr/settings.png) |

À imprimer, deux pages A4 chacun : [bépo](docs/print/fr/bepo.pdf), [Ergo-L](docs/print/fr/ergol.pdf).

## Compiler soi-même

    qmk config user.overlay_dir="$(pwd)"
    qmk compile -kb splitkb/aurora/sofle_v2/rev1 -km bepo_ergol

Autre contrôleur : changer `CONVERT_TO` dans le `rules.mk` de la keymap.

## Documentation

Le reste du dépôt est en anglais :

- [Guide de la keymap](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo_ergol/README.md) : chaque touche,
  les couleurs, les écrans, la saisie Unicode, les options.
- [CONTRIBUTING.md](CONTRIBUTING.md) : l'organisation du code, les tests et les générateurs.
- [CODE_REVIEW.md](CODE_REVIEW.md) : ce qu'une revue de code a trouvé, et ce qui a été changé.

## Fait avec une IA

Claude, l'IA d'Anthropic, a écrit ce projet : firmware, tests, images, site et documentation. La personne
qui tape sur le clavier l'a demandé, a choisi et corrigé.

## Licence

[GPL-2.0-or-later](LICENSE), la licence libre et open source de QMK. Vous pouvez utiliser, modifier et
partager ce projet, à condition de garder la même licence et de fournir les sources. Emprunts et
remerciements : [CREDITS.md](CREDITS.md).
