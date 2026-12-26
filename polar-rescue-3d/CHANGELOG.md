# Polar Rescue (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `polar-rescue-vX.Y.Z` and a zip named
`POLARRESCUE3D_PiTrex_vX.Y.Z.zip`.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `polar-rescue-vX.Y.Z` et à un zip `POLARRESCUE3D_PiTrex_vX.Y.Z.zip`.

## 0.9.2 — 2026-12-23

`pr3d.img` MD5 `9607f971eba7d123e531eca2bec88148` (PiTrex, Pi Zero 2).

- The pause and settings menu now opens with buttons 1 and 2 together, as in the
  other games (it took buttons 1, 2 and 3). It does not open while button 3 or 4
  is held.
- Button 3 (forward thrust) reaches the game at once: it is no longer held back
  for 0.12 s.

**En français**

- Le menu de pause et de réglage s'ouvre avec les boutons 1 et 2 ensemble, comme dans les autres jeux, au
  lieu des boutons 1, 2 et 3. Il ne s'ouvre pas tant que le bouton 3 ou 4 est enfoncé.
- Le bouton 3 (marche avant) agit immédiatement : il n'est plus retardé de 0,12 s.

## 0.9.1 — 2026-12-21

`pr3d.img` MD5 `c83e22c7b0704215ad44bb0da33b539c` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement au jeu. Les pages *in 3D* et *AND IN COLOR*, ainsi que
  la signature, ont été supprimées.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.0 — 2026-12-19 — first version, being tested on a console / première version, en essai sur console

`pr3d.img` MD5 `5f0a2a296f2f7ec426c650f170ee79e3` (PiTrex, Pi Zero 2).

### Game

- Original cartridge run unmodified, at its own speed; both known versions (READY
  FOR LAUNCH, READY CAPTAIN).
- 8 KB cartridge mirrored over $0000-$7FFF as on the console (the game reads past
  one of its lists).
- Title page and game select page (PLAYER blue, GAME blue, their numbers green).

### Colours

- Launch tunnel: walls and ceiling green and blue frame by frame, floor dark
  orange; launch message in blue stroke letters at the far end of the tunnel,
  fading out as the submarine dives.
- Dashboard: hull and gauges green; sonar dial and needles red; torpedo, oxygen,
  damage and speed readouts by threshold; sonar dots by object (torpedoes magenta
  / brown, mines red, enemy submarines green, ice white).
- RED ALERT and BATTLE MODE red, DOCKING cyan, in stroke letters within the sonar;
  NEXT PLAYER READY green; GAME OVER red; score blue.
- Enemy submarines green, their torpedoes brown, mines brown-orange on a blue
  cable, ice white, maelstrom and bubbles blue.
- Rescue base cyan, its centre piece and ramp yellow, the leaving vehicle magenta;
  approach square cyan, its cross yellow.

### Relief

- Dashboard, score and messages on one plane, as far out as the relief goes.
- Sea objects at their real distance from the submarine; an explosion at the depth
  of the target it is on.
- Bubbles over several depths each; maelstrom dots spread over the whole relief;
  final explosion from the back of the relief out to the dashboard.
- Rescue base on one plane, its ramp from the dashboard down to it, the vehicle
  following the ramp.

### Wheel

- Steady 22 turns a second; speed control that recovers from a hitch instead of
  freezing the drive.
- Corner dots of the game's shapes left out (two thirds of the red sector's
  lines); dashboard drawn first; texts' time kept in the narrow red sector, which
  starts past the green filter's edge.
- Settings menu on buttons 1 + 2 + 3.

**En français**

- **Jeu.** La cartouche d'origine fonctionne sans modification et à sa vitesse normale ; les deux versions
  connues sont acceptées. La ROM de 8 Ko est répétée en mémoire comme sur la console, car le jeu lit au-delà
  de l'une de ses listes. Page de titre et page de choix des joueurs.
- **Couleurs du décor.** Tunnel vert et bleu à sol orange foncé, avec le message de lancement en bleu au fond ;
  sous-marins ennemis verts à torpilles marron ; mines orangées sur câble bleu ; glace blanche ; maelström et
  bulles bleus ; base cyan, pièce centrale et rampe jaunes, véhicule magenta.
- **Couleurs du tableau de bord.** Coque et jauges vertes, sonar rouge, échos colorés selon l'objet ; la couleur
  des torpilles, de l'oxygène, des dégâts et de la vitesse dépend de leur niveau. Messages RED ALERT, BATTLE MODE
  et GAME OVER rouges, DOCKING cyan, NEXT PLAYER READY vert, score bleu.
- **Relief.** Le tableau de bord, le score et les messages occupent le premier plan. En mer, chaque objet est placé
  à sa distance réelle et explose à cette même distance ; les bulles, le maelström et l'explosion finale
  s'étendent en profondeur ; la rampe relie la base au tableau de bord, et le véhicule la suit.
- **Roue.** Vitesse constante de 22 tours par seconde, avec une régulation qui se rétablit après un à-coup. Le
  tableau de bord est tracé en premier ; les points inutiles, aux angles des formes, ne sont plus tracés.
- **Menu.** Réglages accessibles par les boutons 1 + 2 + 3.
