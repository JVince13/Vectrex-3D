# Polar Rescue (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `polar-rescue-vX.Y.Z` and a zip named
`POLARRESCUE3D_PiTrex_vX.Y.Z.zip`.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `polar-rescue-vX.Y.Z` et un zip `POLARRESCUE3D_PiTrex_vX.Y.Z.zip`.

## 0.9.2 — 2026-12-23

`pr3d.img` MD5 `9607f971eba7d123e531eca2bec88148` (PiTrex, Pi Zero 2).

- The pause and settings menu now opens with buttons 1 and 2 together, as in
  the other games (it took buttons 1, 2 and 3). It does not open while button
  3 or 4 is held.
- Button 3 (forward thrust) reaches the game at once: it is no longer held
  back for 0.12 s.
- Le menu de pause et de réglage s'ouvre désormais avec les boutons 1 et 2
  ensemble, comme dans les autres jeux (il fallait les boutons 1, 2 et 3). Il
  ne s'ouvre pas tant que le bouton 3 ou 4 est enfoncé.
- Le bouton 3 (marche avant) arrive tout de suite au jeu : il n'est plus
  retenu 0,12 s.

## 0.9.1 — 2026-12-21

`pr3d.img` MD5 `c83e22c7b0704215ad44bb0da33b539c` (PiTrex, Pi Zero 2; tested on a console / essayée sur console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec le jeu : les pages *in 3D* et
  *AND IN COLOR*, et la signature, sont retirées.
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.0 — 2026-12-19 — first version, being tested on a console / première version, en essai sur console

`pr3d.img` MD5 `5f0a2a296f2f7ec426c650f170ee79e3` (PiTrex, Pi Zero 2).

### Game / Jeu
- Original cartridge run unmodified, at its own speed; both known versions
  (READY FOR LAUNCH, READY CAPTAIN) / cartouche d'origine non modifiée, les
  deux versions connues.
- 8 KB cartridge mirrored over $0000-$7FFF as on the console (the game reads
  past one of its lists) / cartouche de 8 Ko en miroir comme sur la console.
- Title page and game select page (PLAYER blue, GAME blue, their numbers
  green) / page de titre et page de sélection des joueurs.

### Colours / Couleurs
- Launch tunnel: walls and ceiling green and blue frame by frame, floor dark
  orange; launch message in blue stroke letters at the far end of the tunnel,
  fading out as the submarine dives / tunnel de lancement vert et bleu, sol
  orangé sombre ; message de lancement en lettres tracées bleues au fond du
  tunnel, effacé à la plongée.
- Dashboard: hull and gauges green; sonar dial and needles red; torpedo,
  oxygen, damage and speed readouts by threshold; sonar dots by object
  (torpedoes magenta / brown, mines red, enemy submarines green, ice white)
  / tableau de bord : coque et jauges vertes, sonar rouge, indicateurs par
  seuils, points du sonar selon l'objet.
- RED ALERT and BATTLE MODE red, DOCKING cyan, in stroke letters within the
  sonar; NEXT PLAYER READY green; GAME OVER red; score blue / messages en
  lettres tracées dans le sonar.
- Enemy submarines green, their torpedoes brown, mines brown-orange on a blue
  cable, ice white, maelstrom and bubbles blue / ennemis verts, torpilles
  marron, mines marron-orangé, glace blanche.
- Rescue base cyan, its centre piece and ramp yellow, the leaving vehicle
  magenta; approach square cyan, its cross yellow / base cyan, pièce centrale
  et rampe jaunes, véhicule magenta.

### Relief
- Dashboard, score and messages on one plane, as far out as the relief goes
  / tableau de bord au premier plan.
- Sea objects at their real distance from the submarine; an explosion at the
  depth of the target it is on / objets à leur vraie distance, explosion au
  plan de sa cible.
- Bubbles over several depths each; maelstrom dots spread over the whole
  relief; final explosion from the back of the relief out to the dashboard
  / bulles étagées, maelström en volume, explosion finale sur tout le relief.
- Rescue base on one plane, its ramp from the dashboard down to it, the
  vehicle following the ramp / base sur un plan, rampe jusqu'au tableau de
  bord, véhicule le long de la rampe.

### Wheel / Roue
- Steady 22 turns a second; speed control that recovers from a hitch instead
  of freezing the drive / 22 tours par seconde, régulation qui se rattrape
  après un à-coup.
- Corner dots of the game's shapes left out (two thirds of the red sector's
  lines); dashboard drawn first; texts' time kept in the narrow red sector,
  which starts past the green filter's edge / points de coin retirés,
  tableau de bord prioritaire, temps des textes réservé dans le rouge étroit.
- Settings menu on buttons 1 + 2 + 3 / menu de réglage sur les boutons 1 + 2 + 3.
