# Fortress of Narzod (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `narzod-vX.Y.Z` (the repository holds several
games) and a zip named
`NARZOD3D_PiTrex_vX.Y.Z.zip` whose `nz3d.img` checksum is listed below.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `narzod-vX.Y.Z` (le dépôt contient plusieurs jeux) et un zip `NARZOD3D_PiTrex_vX.Y.Z.zip` dont
l'empreinte MD5 de `nz3d.img` est donnée ci-dessous.

## 0.9.4 — 2026-12-21

`nz3d.img` MD5 `5a67561e0b306485faa65a242d5de272` (PiTrex, Pi Zero 2; not yet tested on a console / pas encore essayée sur console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- The pause and settings menu now opens with buttons 1 and 2 together, as in
  the other games (button 2 alone used to open it).
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec le jeu : les pages *in 3D* et
  *AND IN COLOR*, et la signature, sont retirées.
- Le menu de pause et de réglage s'ouvre désormais avec les boutons 1 et 2
  ensemble, comme dans les autres jeux (auparavant le bouton 2 seul).
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.3 — 2026-12-13

`nz3d.img` MD5 `5e9677e97c0b462aed95ddd81c7bd9b6` (PiTrex, tested on a console / essayée sur console).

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

## 0.9.2 — 2026-12-06

`nz3d.img` MD5 `2e167f27cd9c0c4d3ac858f09a749c8b` (PiTrex; the button fix is Star Ship (in 3D)'s code, checked there in simulation / la correction des boutons est le code de Star Ship (in 3D), vérifié en simulation).

- Buttons 1 + 2 pressed again while the settings menu is open do nothing (button 1 closed it and the changes were lost) /
  les boutons 1 + 2 pressés de nouveau dans le menu des réglages n'ont plus
  aucun effet (le bouton 1 le fermait et les changements étaient perdus).
- Installation: the game now takes the place of **GS BASIC** (`gsbasic.img`),
  for example, or of another program of the same group of the menu that is
  not a game (such as VTERM), so that no one else's game is replaced /
  installation : le jeu prend désormais la place de **GS BASIC** par exemple,
  ou d'un autre programme du même groupe du menu qui n'est pas un jeu (comme
  VTERM), pour ne remplacer le jeu de personne.

## 0.9.1 — 2026-12-03

`nz3d.img` MD5 `464a5b82e0abcf71b305f653b1ba0c26` (PiTrex).

- On-screen messages and the `nz3drom.txt` diagnostic file are now in English
  (`NO NARZOD ROM`, `UNKNOWN ROM VERSION`, `NO SYSTEM ROM`,
  `UNKNOWN SYSTEM ROM`, `SEE NZ3DROM.TXT`) / messages à l'écran et fichier de
  diagnostic `nz3drom.txt` en anglais.
- The French development notes were removed from the repository / les notes
  de développement en français ont été retirées du dépôt.
- Nothing else changed: same game, same 3D, same settings / rien d'autre ne
  change : même jeu, même 3D, mêmes réglages.

## 0.9.0 — 2026-12-01 — first public version / première version publique

`nz3d.img` MD5 `f426380a673158271dcd3b76abbd62fc` (PiTrex, tested on a console / essayée sur console).

- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel / cartouche d'origine non modifiée ; 3D et couleurs par la roue du 3D Imager.
- Relief 0–10 and convergence −5…+5 in the pause menu, test pattern for the wheel
  timing / relief 0–10 et convergence −5…+5 dans le menu de pause, mire de calage.
- Presentation: “in 3D … and in color” (logo), signature
  “3D BY J.VINCE” / présentation, logo, signature.
- Final fight: the city behind the boss in green, which relieves the blue sector
  / combat final : la cité derrière le boss en vert, ce qui soulage le bleu.
- Documentation: the colour adjustment is reached from the pause menu (button 2,
  then button 3); the three-button shortcut is no longer documented, it never
  responded on the console / la mire s'ouvre par le menu de pause (bouton 2,
  puis bouton 3) ; le geste « trois boutons » n'est plus documenté, il n'a
  jamais répondu sur la console.
- Wheel speed predicted from the last 8 turns; faster emulation (bit-identical
  to the previous one) / vitesse de la roue prévue sur 8 tours ; émulation plus
  rapide (identique au bit près).
- Journal `nz3dlog.txt` only written if button 1 is pressed before the game
  / journal écrit seulement si le bouton 1 est pressé avant la partie.
- No wheel: plain 2D game; four buttons: back to the PiTrex menu
  / sans roue : jeu 2D ; quatre boutons : retour au menu du PiTrex.
