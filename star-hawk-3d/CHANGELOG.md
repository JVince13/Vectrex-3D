# Star Hawk (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `star-hawk-vX.Y.Z` and a zip named
`STARHAWK3D_PiTrex_vX.Y.Z.zip`.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `star-hawk-vX.Y.Z` et à un zip `STARHAWK3D_PiTrex_vX.Y.Z.zip`.

## 0.9.1 — 2026-12-21

`sh3d.img` MD5 `4d5a59192a74c042cf4cb7021ef688ff` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement au jeu. Les pages *in 3D* et *AND IN COLOR*, ainsi que
  la signature, ont été supprimées.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.0 — 2026-12-13 — first public version / première version publique

`sh3d.img` MD5 `2527d880fbe6cbdfa396a2513814032e` (PiTrex, tested on a console).

- Original cartridge run unmodified, at its own speed; 3D and colors added through
  the 3D Imager wheel (Narrow Escape).
- Common parts taken from Star Ship (in 3D) 0.9: wheel driver, presentation (logo
  "3D", "in 3D", "AND IN COLOR", "3D by J.Vince"), settings menu (buttons 1 + 2:
  relief, convergence, test pattern, log), "NO ROM" message.
- Relief: low on the screen = near, high = far; the game's zoom brings the enemy
  ships further forward, its share growing with the relief level.
- Colors: landscape yellow; sight green; beams white; the enemy ship heard when it
  appears red, the others blue or cyan, never two of the same color on the screen,
  an explosion keeping its ship's color; score and time blue, GAME OVER sky blue.
- Relief deeper (the landscape's top further back); the enemy ships always above
  the landscape; GAME OVER printed once, at full brightness; the sight at the
  depth of the ships' flight space at its height; after GAME OVER, the title page
  and the presentation as at the first start.
- The mire of BERZERK IN COLOR: bars at the very edges of their sector, recorded
  in the journal (without its EDGE tests).
- The mire turns at the game's speed (22 turns a second): set at 27 it did not fit
  the game; its readings are never put off any more.
- Title page: STAR HAWK centred on the screen.
- Wheel timing taken from `ss3d.ini` (then `pp3d.ini`, `hc3d.ini`, `nz3d.ini`)
  while there is no `sh3d.ini`.

**En français**

- La cartouche d'origine fonctionne sans modification et à sa vitesse normale ; le relief et les couleurs sont
  ajoutés grâce à la roue du 3D Imager.
- Pilotage de la roue, présentation, menu des réglages et message « NO ROM » repris de *Star Ship (in 3D)* 0.9.
- Relief : le bas de l'image est proche, le haut est loin. Le zoom du jeu fait avancer les vaisseaux ennemis,
  d'autant plus que le relief est fort. Ils restent toujours au-dessus du paysage, et le viseur se place à la
  profondeur où ils volent.
- Couleurs : paysage jaune, viseur vert, tirs blancs, score et temps bleus, GAME OVER bleu ciel. Le vaisseau
  annoncé par un son est rouge, les autres sont bleus ou cyan, et deux vaisseaux présents ensemble n'ont jamais la
  même couleur. Une explosion garde celle du vaisseau.
- GAME OVER s'affiche en une seule fois, à pleine luminosité. La page de titre et la présentation reviennent
  ensuite, comme au premier démarrage.
- Mire reprise de *Berzerk in Color*, avec des barres à la limite de chaque couleur. Elle tourne à la vitesse du
  jeu (22 tours par seconde), et ses valeurs restent affichées en permanence.
- Titre STAR HAWK centré sur la page de titre.
- En l'absence de `sh3d.ini`, le réglage des couleurs est repris d'un autre jeu 3D (`ss3d.ini`, puis `pp3d.ini`,
  `hc3d.ini` et `nz3d.ini`).
