# Bépo et Ergo-L sur Aurora Sofle v2

Un firmware QMK qui fait taper en **bépo** ou en **Ergo-L** sur un PC réglé en
**US International** ou en **AZERTY**. C'est le clavier qui traduit : rien à installer
sur l'ordinateur, et on change de disposition d'un geste.

![Le clavier et ses écrans pendant la frappe](docs/images/8-demo-animee.gif)

*In English: a QMK keymap for the splitkb Aurora Sofle v2 (Liatris) that types bépo or
Ergo-L on a computer set to US International or French AZERTY. The keyboard does the
translation. Documentation is in French.*

## Ce qu'il sait faire

- **Tous les caractères** du bépo et d'Ergo-L, accents et touches mortes compris.
- **Trois réglages de PC** : US International, AZERTY, ou bépo natif.
- **Des couches pensées pour les pouces** : navigation, pavé numérique, symboles, réglages.
- **Des lumières utiles** : chaque couche a sa couleur, et les touches qui servent s'allument.
- **Des écrans animés** : aurore, jardin japonais, lucioles, Voie lactée, et un aide-mémoire
  dès qu'on hésite.

| Bépo | Ergo-L |
|---|---|
| ![Bépo](docs/images/1-bepo.png) | ![Ergo-L](docs/images/11-ergol.png) |

## État du projet

Le code est testé en simulation : le vrai moteur est compilé pour le PC, et ses frappes
relues par un PC virtuel dans les trois réglages. **Il n'a pas encore été essayé sur un vrai
clavier.** Gardez votre firmware actuel sous la main avant de flasher.

## Installer

Pour un Aurora Sofle v2 avec un contrôleur **Liatris**.

1. Dans **Releases**, à droite de cette page, télécharger le fichier `.uf2`. GitHub le
   compile à chaque modification (onglet **Actions**).
2. Débrancher l'USB, puis le câble entre les deux moitiés. Jamais l'inverse.
3. Brancher une moitié en USB et appuyer deux fois vite sur reset. Un lecteur `RPI-RP2`
   apparaît : y copier le fichier.
4. Faire de même avec l'autre moitié, avec le même fichier.
5. Tout débrancher, relier les deux moitiés, puis rebrancher l'USB.
6. Dans Windows, choisir « États-Unis (international) » ou « Français (AZERTY) », puis le
   même réglage sur le clavier : tenir Retour arrière, puis AltGr, et taper B (US) ou É
   (AZERTY).

Pour changer de disposition : tenir Retour arrière, puis AltGr, et taper la 2e touche du haut
(bépo) ou la 3e (Ergo-L).

Le [guide complet](keyboards/splitkb/aurora/sofle_v2/keymaps/bepo/LISEZMOI.md) décrit chaque
touche, les couleurs, les écrans, la saisie Unicode et les réglages.

## Les couches

| Couche | Comment | Image |
|---|---|---|
| Navigation | tenir Retour arrière | [voir](docs/images/3-navigation.png) |
| Chiffres | tenir Entrée | [voir](docs/images/5-chiffres.png) |
| Symboles | tenir AltGr | [bépo](docs/images/2-bepo-altgr.png), [Ergo-L](docs/images/13-ergol-altgr.png) |
| Accents d'Ergo-L | taper ★ | [voir](docs/images/12-ergol-accents.png) |
| Réglages | tenir Retour arrière, puis AltGr | [voir](docs/images/4-reglages.png) |

## Apprendre

- **Page d'entraînement** : [`docs/index.html`](docs/index.html). Leçons de bépo, d'Ergo-L et
  des couches, trois jeux sonores, et une comparaison chiffrée des deux dispositions. À
  télécharger avec `docs/jeux.js` puis à ouvrir dans un navigateur, ou à mettre en ligne :
  Settings, Pages, branche `main`, dossier `/docs`.
- **À imprimer**, en A4 recto verso : [bépo](docs/aide-memoire-bepo.pdf) et
  [Ergo-L](docs/aide-memoire-ergol.pdf).

## Compiler soi-même

    qmk config user.overlay_dir="$(pwd)"
    qmk compile -kb splitkb/aurora/sofle_v2/rev1 -km bepo

Autre contrôleur : changer `CONVERT_TO` dans le `rules.mk` de la keymap. Les tests sont
décrits dans [`outils/`](outils/LISEZMOI.md).

## Licence

GPL, version 2 ou ultérieure. Sources et remerciements dans [CREDITS.md](CREDITS.md).
