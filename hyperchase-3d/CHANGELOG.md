# Hyperchase (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `hyperchase-vX.Y.Z` (the repository holds
several games) and a zip named `HYPERCHASE3D_PiTrex_vX.Y.Z.zip` whose `hc3d.img`
checksum is listed below. The game calls this first public version “0.9”.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `hyperchase-vX.Y.Z` et à un zip `HYPERCHASE3D_PiTrex_vX.Y.Z.zip`. La somme de contrôle MD5 de chaque image est indiquée ci-dessous.

## 0.9.3 — 2026-12-21

`hc3d.img` MD5 `3fd8980a56f04777ce3506184208883d` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement au jeu. Les pages *in 3D* et *AND IN COLOR*, ainsi que
  la signature, ont été supprimées.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.2 — 2026-12-13

`hc3d.img` MD5 `33e079cdddecedf62ced3a32f3ad085f` (PiTrex, tested on a console).

- Test pattern: for each color, a group of three bars at the very start of its
  sector and a group of three at its very end (three groups of 2 x 3 bars for each
  eye), instead of three bars in the middle: any timing error shows.
- Test pattern at the game's own wheel speed: a setting found at another speed did
  not fit the game.
- Its readings (R x.x, L x.x) never drawn over the bars any more (they were
  sometimes missing).

**En français**

- Nouvelle mire : chaque couleur est encadrée par deux groupes de trois barres, l'un au début du
  passage du filtre, l'autre à la fin. Le moindre décalage devient visible.
- La mire tourne à la même vitesse que le jeu : ses réglages sont donc directement valables.
- Les valeurs affichées (R x.x, L x.x) ne recouvrent plus les barres et ne disparaissent plus.

## 0.9.1 — 2026-12-06

`hc3d.img` MD5 `9956de5d81512fcbf1dbe623f14a610a` (PiTrex; the button fix is Star Ship (in 3D)'s code, checked there in simulation).

- Buttons 1 + 2 pressed again while the settings menu is open do nothing (button 1
  closed it and the changes were lost).
- Installation: the game now takes the place of **GS BASIC** (`gsbasic.img`), for
  example, or of another program of the same group of the menu that is not a game
  (such as VTERM), so that no one else's game is replaced.

**En français**

- Dans le menu des réglages, appuyer à nouveau sur les boutons 1 + 2 n'a plus aucun effet. Le bouton 1 fermait
  le menu, et les changements étaient perdus.
- Installation : le jeu remplace désormais **GS BASIC**, ou un autre outil du même groupe du menu
  (comme VTERM), afin de ne prendre la place d'aucun jeu.

## 0.9.0 — 2026-12-03 — first public version / première version publique

`hc3d.img` MD5 `f25576c431490d39b8ccfd26bea7f461` (PiTrex, tested on a console).

- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel (Narrow Escape).
- Scenery colored by kind and series (grass, poles, barriers, street lamps, round
  trees, tunnel, rocks), road always green, your car red, other cars blue.
- Your car and the other cars are enlarged in proportion to the relief that brings
  them out of the screen.
- One game picture per wheel turn (27 a second, never below 22).
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5, test
  pattern for the wheel timing.
- Presentation: “in 3D … and in color” (logo), signature “3D BY J.VINCE”.
- Engine sound kept after leaving the menu.
- On-screen messages and the `hc3drom.txt` diagnostic file in English (`HYPERCHASE
  ROM MISSING`, `UNKNOWN ROM VERSION`, `SYSTEM ROM MISSING`, `UNKNOWN SYSTEM ROM`,
  `SEE HC3DROM.TXT`).
- No wheel: plain 2D game; four buttons: back to the PiTrex menu.

**En français**

- La cartouche d'origine fonctionne sans modification ; le relief et les couleurs sont ajoutés grâce à la
  roue du 3D Imager (disque de *Narrow Escape*).
- Couleurs du décor par type d'élément et par série ; route verte, voiture du joueur rouge, autres voitures
  bleues.
- Les voitures grandissent à mesure que le relief les fait sortir de l'écran.
- Une image du jeu par tour de roue : 27 par seconde, et jamais moins de 22.
- Menu des réglages (boutons 1 + 2) : relief de 0 à 10, convergence de −5 à +5, mire.
- Présentation « in 3D … and in color », avec logo et signature.
- Le bruit du moteur reprend normalement à la sortie du menu.
- Messages à l'écran et fichier de diagnostic `hc3drom.txt` en anglais.
- Sans la roue, le jeu démarre en 2D ; les quatre boutons ensemble ramènent au menu du PiTrex.
