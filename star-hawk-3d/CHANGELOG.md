# Star Hawk (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `star-hawk-vX.Y.Z` and a zip named
`STARHAWK3D_PiTrex_vX.Y.Z.zip`.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `star-hawk-vX.Y.Z` et un zip `STARHAWK3D_PiTrex_vX.Y.Z.zip`.

## 0.9.1 — 2026-12-21

`sh3d.img` MD5 `4d5a59192a74c042cf4cb7021ef688ff` (PiTrex, Pi Zero 2; not yet tested on a console / pas encore essayée sur console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec le jeu : les pages *in 3D* et
  *AND IN COLOR*, et la signature, sont retirées.
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.0 — 2026-12-13 — first public version / première version publique

`sh3d.img` MD5 `2527d880fbe6cbdfa396a2513814032e` (PiTrex, tested on a console / essayée sur console).

- Original cartridge run unmodified, at its own speed; 3D and colors added
  through the 3D Imager wheel (Narrow Escape) / cartouche d'origine non
  modifiée, à sa vitesse ; 3D et couleurs par la roue du 3D Imager.
- Common parts taken from Star Ship (in 3D) 0.9: wheel driver,
  presentation (logo "3D", "in 3D", "AND IN COLOR", "3D by J.Vince"),
  settings menu (buttons 1 + 2: relief, convergence, test pattern, log),
  "NO ROM" message / parties communes reprises de Star Ship (in 3D)
  0.9 : pilote, présentation, menu de réglage, message « NO ROM ».
- Relief: low on the screen = near, high = far; the game's zoom brings the
  enemy ships further forward, its share growing with the relief level /
  relief : en bas = proche, en haut = loin ; le zoom du jeu avance les
  vaisseaux ennemis, sa part augmente avec le niveau de relief.
- Colors: landscape yellow; sight green; beams white; the enemy ship
  heard when it appears red, the others blue or cyan, never two
  of the same color on the screen, an explosion keeping its ship's color;
  score and time blue, GAME OVER sky blue / couleurs : paysage jaune ; viseur
  vert ; tirs blancs ; vaisseau ennemi qu'on entend apparaître en rouge, les autres
  bleus ou cyan, jamais deux de la même couleur à
  l'écran, l'explosion gardant la couleur du vaisseau ; score et temps en
  bleu, GAME OVER en bleu ciel.
- Relief deeper (the landscape's top further back); the enemy ships always
  above the landscape; GAME OVER printed once, at full brightness; the
  sight at the depth of the ships' flight space at its height; after GAME OVER, the title
  page and the presentation as at the first start / relief plus profond (le haut du paysage
  plus loin) ; vaisseaux ennemis toujours au-dessus du paysage ; GAME OVER
  imprimé une fois, à pleine luminosité ; le viseur à la profondeur de l'espace où volent les vaisseaux à sa hauteur ; après GAME
  OVER, page de titre et présentation comme au premier démarrage.
- The mire of BERZERK IN COLOR: bars at the very edges of their sector,
  recorded in the journal (without its EDGE tests) / la mire de BERZERK IN
  COLOR : barres aux bords mêmes de leur secteur, notée dans le journal (sans
  ses tests EDGE).
- The mire turns at the game's speed (22 turns a second): set at 27 it did
  not fit the game; its readings are never put off any more / la mire
  tourne à la vitesse du jeu (22 tours par seconde) : réglée à 27 elle ne
  correspondait pas au jeu ; ses textes ne sont plus jamais sautés.
- Title page: STAR HAWK centred on the screen / page de titre : STAR HAWK
  centré à l'écran.
- Wheel timing taken from `ss3d.ini` (then `pp3d.ini`, `hc3d.ini`, `nz3d.ini`)
  while there is no `sh3d.ini` / calage repris de `ss3d.ini` (puis des autres)
  tant qu'il n'y a pas de `sh3d.ini`.
