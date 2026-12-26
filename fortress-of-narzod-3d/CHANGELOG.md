# Fortress of Narzod (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `narzod-vX.Y.Z` (the repository holds several
games) and a zip named
`NARZOD3D_PiTrex_vX.Y.Z.zip` whose `nz3d.img` checksum is listed below.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `narzod-vX.Y.Z` et à un zip `NARZOD3D_PiTrex_vX.Y.Z.zip`. La somme de contrôle MD5 de chaque image est indiquée ci-dessous.

## 0.9.4 — 2026-12-21

`nz3d.img` MD5 `5a67561e0b306485faa65a242d5de272` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- The pause and settings menu now opens with buttons 1 and 2 together, as in the
  other games (button 2 alone used to open it).
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement au jeu. Les pages *in 3D* et *AND IN COLOR*, ainsi que
  la signature, ont été supprimées.
- Le menu de pause et de réglage s'ouvre avec les boutons 1 et 2 ensemble, comme dans les autres jeux,
  et non plus avec le bouton 2 seul.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.3 — 2026-12-13

`nz3d.img` MD5 `5e9677e97c0b462aed95ddd81c7bd9b6` (PiTrex, tested on a console).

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

## 0.9.2 — 2026-12-06

`nz3d.img` MD5 `2e167f27cd9c0c4d3ac858f09a749c8b` (PiTrex; the button fix is Star Ship (in 3D)'s code, checked there in simulation).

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

## 0.9.1 — 2026-12-03

`nz3d.img` MD5 `464a5b82e0abcf71b305f653b1ba0c26` (PiTrex).

- On-screen messages and the `nz3drom.txt` diagnostic file are now in English (`NO
  NARZOD ROM`, `UNKNOWN ROM VERSION`, `NO SYSTEM ROM`, `UNKNOWN SYSTEM ROM`, `SEE
  NZ3DROM.TXT`).
- The French development notes were removed from the repository.
- Nothing else changed: same game, same 3D, same settings.

**En français**

- Les messages à l'écran et le fichier de diagnostic `nz3drom.txt` sont en anglais.
- Les notes de développement ont été retirées du dépôt.
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.0 — 2026-12-01 — first public version / première version publique

`nz3d.img` MD5 `f426380a673158271dcd3b76abbd62fc` (PiTrex, tested on a console).

- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel.
- Relief 0–10 and convergence −5…+5 in the pause menu, test pattern for the wheel
  timing.
- Presentation: “in 3D … and in color” (logo), signature “3D BY J.VINCE”.
- Final fight: the city behind the boss in green, which relieves the blue sector.
- Documentation: the colour adjustment is reached from the pause menu (button 2,
  then button 3); the three-button shortcut is no longer documented, it never
  responded on the console.
- Wheel speed predicted from the last 8 turns; faster emulation (bit-identical to
  the previous one).
- Journal `nz3dlog.txt` only written if button 1 is pressed before the game.
- No wheel: plain 2D game; four buttons: back to the PiTrex menu.

**En français**

- La cartouche d'origine fonctionne sans modification ; le relief et les couleurs sont ajoutés grâce à la
  roue du 3D Imager.
- Menu de pause : relief de 0 à 10, convergence de −5 à +5, mire pour régler les couleurs.
- Présentation « in 3D … and in color », avec logo et signature.
- Combat final : la cité, derrière le boss, est verte, ce qui allège le tracé du bleu.
- La mire s'ouvre depuis le menu de pause. Le raccourci à trois boutons n'est plus documenté : il n'a jamais
  fonctionné sur la console.
- Vitesse de la roue calculée sur les 8 derniers tours ; émulation plus rapide, au résultat strictement
  identique.
- Le journal `nz3dlog.txt` n'est écrit que si le bouton 1 est pressé avant la partie.
- Sans la roue, le jeu démarre en 2D ; les quatre boutons ensemble ramènent au menu du PiTrex.
