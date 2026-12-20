# Hyperchase (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `hyperchase-vX.Y.Z` (the repository holds
several games) and a zip named `HYPERCHASE3D_PiTrex_vX.Y.Z.zip` whose `hc3d.img`
checksum is listed below. The game calls this first public version “0.9”.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `hyperchase-vX.Y.Z` et un zip `HYPERCHASE3D_PiTrex_vX.Y.Z.zip`
dont l'empreinte MD5 de `hc3d.img` est donnée ci-dessous. Le jeu appelle cette
première version publique « 0.9 ».

## 0.9.3 — 2026-12-21

`hc3d.img` MD5 `3fd8980a56f04777ce3506184208883d` (PiTrex, Pi Zero 2; not yet tested on a console / pas encore essayée sur console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec le jeu : les pages *in 3D* et
  *AND IN COLOR*, et la signature, sont retirées.
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.2 — 2026-12-13

`hc3d.img` MD5 `33e079cdddecedf62ced3a32f3ad085f` (PiTrex, tested on a console / essayée sur console).

- Test pattern: for each color, a group of three bars at the very start of
  its sector and a group of three at its very end (three groups of 2 x 3 bars
  for each eye), instead of three bars in the middle: any timing error shows.
- Test pattern at the game's own wheel speed: a setting found at another
  speed did not fit the game.
- Its readings (R x.x, L x.x) never drawn over the bars any more (they were
  sometimes missing).
- Mire : pour chaque couleur, un groupe de trois barres tout au début de son
  secteur et un groupe de trois tout à sa fin (trois groupes de 2 x 3 barres
  par œil), au lieu de trois barres au milieu : la moindre erreur de calage
  se voit.
- Mire à la vitesse de la roue pendant le jeu : un réglage trouvé à une autre
  vitesse ne convenait pas au jeu.
- Ses textes (R x.x, L x.x) ne sont plus dessinés sur les barres (ils
  manquaient parfois).

## 0.9.1 — 2026-12-06

`hc3d.img` MD5 `9956de5d81512fcbf1dbe623f14a610a` (PiTrex; the button fix is Star Ship (in 3D)'s code, checked there in simulation / la correction des boutons est le code de Star Ship (in 3D), vérifié en simulation).

- Buttons 1 + 2 pressed again while the settings menu is open do nothing (button 1 closed it and the changes were lost) /
  les boutons 1 + 2 pressés de nouveau dans le menu des réglages n'ont plus
  aucun effet (le bouton 1 le fermait et les changements étaient perdus).
- Installation: the game now takes the place of **GS BASIC** (`gsbasic.img`),
  for example, or of another program of the same group of the menu that is
  not a game (such as VTERM), so that no one else's game is replaced /
  installation : le jeu prend désormais la place de **GS BASIC** par exemple,
  ou d'un autre programme du même groupe du menu qui n'est pas un jeu (comme
  VTERM), pour ne remplacer le jeu de personne.

## 0.9.0 — 2026-12-03 — first public version / première version publique

`hc3d.img` MD5 `f25576c431490d39b8ccfd26bea7f461` (PiTrex, tested on a console / essayée sur console).

- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel (Narrow Escape) / cartouche d'origine non modifiée ; 3D et couleurs par
  la roue du 3D Imager (Narrow Escape).
- Scenery colored by kind and series (grass, poles, barriers, street lamps,
  round trees, tunnel, rocks), road always green, your car red, other cars
  blue / décor coloré par genre et par série, route toujours verte, votre
  voiture rouge, autres voitures bleues.
- Your car and the other cars are enlarged in proportion to the relief that
  brings them out of the screen / voitures agrandies en proportion du relief
  qui les fait sortir de l'écran.
- One game picture per wheel turn (27 a second, never below 22) / une image de
  jeu par tour de roue (27 par seconde, jamais moins de 22).
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5,
  test pattern for the wheel timing / menu de réglage ouvert par les boutons
  1 + 2 : relief 0–10, convergence −5…+5, mire de calage.
- Presentation: “in 3D … and in color” (logo), signature
  “3D BY J.VINCE” / présentation, logo, signature.
- Engine sound kept after leaving the menu / bruit du moteur conservé après le
  menu.
- On-screen messages and the `hc3drom.txt` diagnostic file in English
  (`HYPERCHASE ROM MISSING`, `UNKNOWN ROM VERSION`, `SYSTEM ROM MISSING`,
  `UNKNOWN SYSTEM ROM`, `SEE HC3DROM.TXT`) / messages à l'écran et fichier de
  diagnostic en anglais.
- No wheel: plain 2D game; four buttons: back to the PiTrex menu / sans roue :
  jeu 2D ; quatre boutons : retour au menu du PiTrex.
