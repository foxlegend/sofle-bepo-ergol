# Bépo et Ergo-L gérés par le clavier – Aurora Sofle v2 (QMK)

Le PC reste en US International ou en AZERTY. Le clavier envoie les frappes qui y produisent le caractère voulu, en bépo ou en Ergo-L.

## Installer

Sans rien compiler : voir le README à la racine du dépôt. Pour compiler soi-même :

1. Copier ce dossier `bepo` dans
   `qmk_firmware/keyboards/splitkb/aurora/sofle_v2/keymaps/`
2. Compiler (le Liatris est déjà choisi dans `rules.mk`) :

       qmk compile -kb splitkb/aurora/sofle_v2/rev1 -km bepo

   Le résultat est un fichier `.uf2`, à la racine de `qmk_firmware`.
3. Flasher les deux moitiés avec ce même fichier, une par une, chacune branchée
   en USB. Débrancher l'USB avant de retirer ou remettre le câble TRRS.
   - Passer la moitié en mode chargeur : double appui rapide sur reset.
   - Un lecteur `RPI-RP2` apparaît : y copier le fichier `.uf2`.
4. Dans Windows, choisir « États-Unis (international) », pas « États-Unis »
   tout court.

## Garder ta keymap actuelle

Si elle est écrite pour un PC en bépo (codes `BP_*`, ou `KC_*` d'après la
position des touches), elle n'a pas à changer :

- ajouter `bepo_host.c`, `bepo_host.h` et `mortes.h` au dossier de la keymap ;
- ajouter `SRC += bepo_host.c` dans `rules.mk` (et `CONVERT_TO = liatris` si
  la ligne n'y est pas déjà) ;
- ajouter `#include "bepo_host.h"` en haut de `keymap.c` ;
- appeler `bepo_host_init();` dans `keyboard_post_init_user()`, et
  `bepo_host_tache();` dans `housekeeping_task_user()` ;
- mettre en première ligne de `process_record_user()` :
  `if (!process_record_bepo_host(keycode, record)) return false;`
- placer `BH_US`, `BH_FR`, `BH_OS` (et `BH_WINC`) sur une couche ;
- pour Ergo-L, réserver la couche 1 (voir `_ERGOL` dans `keymap.c`) et placer
  `BH_BEPO` et `BH_ERGOL`.

`MT()`, `LT()`, `OSM()`, `S()`, `ALGR()` et `C()` sont pris en charge.
`SEND_STRING`, `tap_code`, les combos et les key overrides ne sont pas traduits.

## Venir d'un TypeMatrix 2030

Les six colonnes de chaque main sont à la même place que sur le TypeMatrix, sauf
Tab. Le Sofle n'a pas la 7e colonne de droite (%, W, Maj). À la place :

- W : à gauche de B. C'est l'emplacement retenu par schodet dans le fil « Bépo
  sur Sofle » du forum bépo ;
- Tab : pouce gauche, 3e touche. Aussi à son ancienne place, à gauche de B, sur
  les couches NAV et Chiffres ;
- % : AltGr + =, donc la touche juste avant son ancienne place. Aussi sur la
  couche Chiffres ;
- Maj de droite : remplacée par la Maj du pouce gauche.

Conséquences de % sur AltGr + = : ≠ passe sur AltGr + Maj + =, et ′ ″ ‰ vont sur
la couche Chiffres (maintenir Entrée), main droite, rangée du bas, avec ° :
′ ″ ° ‰ de gauche à droite. L'accent grave ` reste sur AltGr + Maj + È.

Alt + Tab : Alt au pouce droit (4e touche), Tab au pouce gauche.

Entrée et Retour arrière quittent le centre pour les pouces. Appuyer sur la
molette droite, au centre du clavier, fait aussi Entrée. Échap : taper Ctrl
gauche seul. Les flèches de la couche NAV gardent le même dessin, avec Début et
Fin de part et d'autre de la flèche haut.

## Les couches et l'ergonomie

| Pouce | Tapée | Maintenue |
|---|---|---|
| gauche, 4e touche | Maj pour la lettre suivante | Maj |
| gauche, grande touche | Retour arrière | NAV |
| droit, grande touche | Espace | Espace |
| droit, 2e touche | – | AltGr |
| droit, 3e touche | Entrée | Chiffres |

- Pour répéter Retour arrière : taper, puis maintenir aussitôt. Pour répéter
  Entrée : la retaper.
- Maj tapée vaut pour la lettre suivante. Un second appui ou Échap l'annule ; oubliée,
  elle s'annule après 2 secondes.
- Maj tapée puis Espace donne une espace normale. Pour l'espace insécable, maintenir Maj.
- Dans `config.h`, enlever les `//` devant `#define MODS_REPOS` place Win, Alt,
  Ctrl, Maj sur A U I E et N R S T quand on les maintient. À essayer
  une fois à l'aise avec le reste.
- Si une touche double part trop vite en « maintenue », augmenter `TAPPING_TERM`.

## Les touches ajoutées

Couche réglages : maintenir Retour arrière (pouce gauche), puis AltGr.

| Touche | Effet |
|---|---|
| B : `BH_US` | cible US International (au premier démarrage) |
| É : `BH_FR` | cible AZERTY classique |
| P : `BH_OS` | PC déjà en bépo : aucune traduction |
| O : `BH_WINC` | saisie Unicode : sans, WinCompose (W), code Windows (H) |
| È : `BH_AIDE` | couleurs d'aide, ou effets RGB habituels |
| , : `BH_FICHE` | écrans : aide-mémoire permanent, ou décor |
| K : `BH_DECOR` | écrans : décor suivant |

Le choix est mémorisé et affiché sur les écrans.

## Couleurs des touches

| Couleur | Sens |
|---|---|
| bleu | rangée de repos (A U I E, T S R N), touches F |
| blanc doux | autres lettres et signes |
| rose | W et Tab (déplacées) ; raccourcis de la couche NAV |
| jaune | Maj |
| violet discret | Ctrl, Alt, Win |
| cyan | Retour arrière / NAV, et les flèches de cette couche |
| vert | Entrée / Chiffres, et les chiffres |
| orange | AltGr et les accents |
| rouge | effacer, Échap |
| éteinte | rien à cet endroit |

Après un accent, seules les lettres qui se combinent avec lui pulsent en orange.

Éclairage du dessous : cyan = NAV, vert = Chiffres, orange = AltGr ou accent,
jaune = Maj, rouge = verrouillage majuscules, blanc = Réglages. Au repos, il
indique la cible : bleu = US International, blanc = AZERTY, violet = PC en bépo.

Luminosité : couche Réglages, touches E (plus) et point (moins).
Les couleurs se changent dans le tableau `couleurs` de `visuel.c`.

## Écrans

**Au repos et en frappe : un décor animé**, qui réagit à la vitesse de frappe.
La touche K de la couche Réglages passe au suivant ; le choix est mémorisé.

1. Aurore (au premier démarrage) : montagnes, chalet et lac. Chaque touche
   allume un rayon.
2. Jardin japonais : cerisier, lanterne, torii devant la lune, carpe dans
   l'étang. Chaque touche détache un pétale ; taper vite lève le vent.
3. Lucioles : une par touche, elles s'éteignent une à une quand tu t'arrêtes. Le
   cerf lève la tête quand tu tapes, le hibou cligne des yeux.
4. Voie lactée : observatoire et galaxie. Tes touches allument des étoiles qui se
   relient en constellations, placées comme les touches sur le clavier.

Les décors sont dans `decors.h`. Le décor par défaut est `cfg_decor` dans
`bepo_host.c`.

**Quand tu maintiens une couche : l'aide-mémoire** de cette moitié. Il apparaît
tout de suite pour NAV, Chiffres et Réglages, et seulement si tu hésites pour
AltGr (0,2 s), Maj et les accents (0,35 s).

- les cinq colonnes de lettres, touches enfoncées en négatif ;
- sous le trait, les cinq touches de pouce ;
- après ↕, la colonne du bord, de haut en bas.

En bas, toujours : la cible (US, FR, BP), Ctrl, Alt ou Win, Maj ou verrouillage.

Pour garder l'aide-mémoire affiché en permanence : couche Réglages, touche virgule.
Les écrans s'éteignent après une minute sans frappe.

## Ergo-L

Couche Réglages : touche `"` (1) pour taper en bépo, touche `«` (2) pour Ergo-L. Le
choix est mémorisé ; la lettre `b` ou `e` l'indique en bas des écrans.

Au changement, une vague traverse les deux moitiés en une seconde : orange de gauche
à droite pour Ergo-L, bleue de droite à gauche pour le bépo. Le nom s'affiche en grand
sur les écrans pendant deux secondes. Le clavier tape déjà dans la nouvelle
disposition : rien à attendre. Durées : `VAGUE_LED` et `VAGUE_ECRAN` en tête de
`visuel.c`.

- La table suit Ergo-L 1.0 (https://ergol.org) et se trouve dans `bepo_host.c`.
- ★ est à droite du D. Taper ★ puis une lettre : ★ E = è, ★ S = é, ★ A = à, ★ N = ê,
  ★ C = ç, ★ O = œ. ★ puis Espace = ’. ★ ★ puis une voyelle = tréma.
- Une touche sans accent après ★ donne simplement sa lettre. Échap ou Retour
  arrière annule ★.
- Les symboles de programmation sont sous AltGr, au pouce droit.
- Tab retrouve sa place à gauche de Q ; un Ctrl occupe la 3e touche de pouce.
- Colonnes du bord : à gauche ` Tab Maj Ctrl, à droite / = ' \. Les touches [ ] et < >
  du bord n'y sont pas : elles sont sous AltGr.
- Toutes les touches mortes d'Ergo-L sont là, avec leurs tables officielles
  (`mortes.h`), sur AltGr + Maj : ^ Q, ˇ A, ~ Z, virgule souscrite X, ˛ sur -, ˙ N,
  monnaies P, ˚ J, / L, ¯ T, ¸ G, ´ ★, ˝ U, ` Y, ˘ K. Et ★ G pour l'alphabet grec.
  Suivies d'une espace, elles donnent leur signe seul.
- Un accent peut se combiner avec ★ : ¯ puis ★ Z = ǣ.
- Une touche maintenue se répète toujours, même un symbole sous AltGr.

NAV, Chiffres et Réglages sont les mêmes dans les deux dispositions. Dans une couche,
les codes `CH_*` et `CT_*` donnent un caractère ou un Ctrl+lettre fixe.

## Ce qui est envoyé

1. la touche directe du PC (é, «, €...) ;
2. sinon une touche morte du PC + la lettre (ê, à...) ;
3. sinon un code Alt+0xxx (œ, …, –, —, “ ”, espace insécable, É en AZERTY) ;
4. sinon, si elle est activée, la saisie Unicode : ≠ ≤ ≥ ₂ ⁴ ā ő ş ẞ α ₿...
   Sans elle, l'espace fine insécable et le tiret insécable deviennent une espace
   insécable et un tiret normaux ; les autres ne donnent rien.

## Saisie Unicode

Les lettres, accents et signes français n'en ont pas besoin. Pour le reste, deux
façons ; la touche O de la couche Réglages passe de l'une à l'autre, et l'écran
affiche `W`, `H` ou `-`.

**Code Windows (H) : rien à installer.** À activer une fois, dans une invite de
commandes, puis fermer la session et la rouvrir :

    reg add "HKCU\Control Panel\Input Method" /v EnableHexNumpad /t REG_SZ /d 1

Le clavier maintient Alt et tape + puis le code. Toutes les applications ne
l'acceptent pas ; un menu peut s'ouvrir si le réglage n'est pas actif.

**WinCompose (W)** : plus fiable là où il est installé. Dans ses réglages, choisir
**Arrêt défil (Scroll Lock)** comme touche Compose, pas Alt droite : c'est AltGr. Ne
l'activer que là où WinCompose tourne : sinon la séquence s'écrit en clair et finit
par **Entrée**, ce qui peut envoyer un message.

## Raccourcis

- Ctrl, Alt et Win suivent la lettre bépo : Ctrl + C bépo = copier.
- Rangée du haut : Ctrl avec + - / * garde le signe ; les autres touches, et
  toutes celles combinées à Win ou à Maj, donnent le chiffre.

## Limites

- Bépo : tous les caractères et toutes les touches mortes officiels sont là. AltGr + G
  est la touche morte grecque : AltGr + G puis M donne μ, AltGr + G puis A donne α.
  Le µ de « micro » (µm, µs) est aussi sur AltGr + Maj + G, sans saisie Unicode.
- Un seul accent à la fois : les lettres vietnamiennes à deux accents (ở, ế) ne
  sont pas gérées.
- Si des accents sautent dans une application lente, ajouter dans `config.h` :
  `#define BEPO_HOST_DELAY 15`
