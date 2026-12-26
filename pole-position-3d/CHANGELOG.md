# Pole Position (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `pole-position-vX.Y.Z` (the repository
holds several games) and a zip named `POLEPOSITION3D_PiTrex_vX.Y.Z.zip` whose
`pp3d.img` checksum is listed below. The game calls this first public version
“0.9”.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `pole-position-vX.Y.Z` et à un zip `POLEPOSITION3D_PiTrex_vX.Y.Z.zip`. La somme de contrôle MD5 de chaque image est indiquée ci-dessous.

## 0.9.3 — 2026-12-21

`pp3d.img` MD5 `a3f40d6cf966eb3a73751eb428b9d8c5` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the DISPLAY page: the *in 3D* and *AND IN
  COLOR* pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement à la page DISPLAY. Les pages *in 3D* et *AND IN COLOR*, ainsi que
  la signature, ont été supprimées.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.2 — 2026-12-13

`pp3d.img` MD5 `8142d6d2551139e30b09b127dbb91c13` (PiTrex, tested on a console).

- Test pattern: for each color, a group of three bars at the very start of its
  sector and a group of three at its very end (three groups of 2 x 3 bars for each
  eye), instead of three bars in the middle: any timing error shows.
- Test pattern at the game's own wheel speed: a setting found at another speed did
  not fit the game.
- Its readings (R x.x, L x.x) never drawn over the bars any more (they were
  sometimes missing).
- The cartridge's title centred on the title page.

**En français**

- Nouvelle mire : chaque couleur est encadrée par deux groupes de trois barres, l'un au début du
  passage du filtre, l'autre à la fin. Le moindre décalage devient visible.
- La mire tourne à la même vitesse que le jeu : ses réglages sont donc directement valables.
- Les valeurs affichées (R x.x, L x.x) ne recouvrent plus les barres et ne disparaissent plus.
- Le titre de la cartouche est centré sur la page de titre.

## 0.9.1 — 2026-12-06

`pp3d.img` MD5 `7a60d9dfbfd3dd6d5f522eae50b16371` (PiTrex; the button fix is Star Ship (in 3D)'s code, checked there in simulation).

- Buttons 1 + 2 pressed again while the settings menu is open do nothing (they
  closed it and wrote the log at the same time, and the game restarted).
- Installation: the game now takes the place of **GS BASIC** (`gsbasic.img`), for
  example, or of another program of the same group of the menu that is not a game
  (such as VTERM), so that no one else's game is replaced.

**En français**

- Dans le menu des réglages, appuyer à nouveau sur les boutons 1 + 2 n'a plus aucun effet. Le menu se
  fermait en écrivant le journal, et le jeu redémarrait.
- Installation : le jeu remplace désormais **GS BASIC**, ou un autre outil du même groupe du menu
  (comme VTERM), afin de ne prendre la place d'aucun jeu.

## 0.9.0 — 2026-12-04 — first public version / première version publique

`pp3d.img` MD5 `dc45f333a5e7c6ba25e5f078b6be7dc3` (PiTrex, tested on a console).

- Original cartridge run unmodified, at its own speed; 3D and colors added through
  the 3D Imager wheel (Narrow Escape).
- Road blue, horizon and hills green, your car red, start flags red and yellow,
  billboards green, oil slicks orange.
- Other cars in seven colors, each drawn at random among those the wheel has room
  for at that moment.
- DISPLAY page before each game: COLOR+ (snowy mountain, orange flanks, white
  snow, sky blue messages; default) or 3D IMAGER BOX (all-green mountain, as on
  the box).
- Panel in vector digits; messages at full brightness; the scrolling message
  follows its steady speed.
- Settings menu opened with buttons 1 + 2 (even while accelerating): relief 0–10,
  convergence −5…+5, test pattern for the wheel timing, log.
- Presentation: “in 3D … and in color” (from Hyperchase (in 3D) 0.9), signature
  “3D BY J.VINCE”.
- Engine sound kept after leaving the menu.
- On-screen messages and the `pp3drom.txt` diagnostic file in English (`NO POLE
  POSITION ROM`, `UNKNOWN ROM VERSION`, `NO SYSTEM ROM`, `UNKNOWN SYSTEM ROM`,
  `SEE PP3DROM.TXT`).
- No wheel: plain 2D game; four buttons: back to the PiTrex menu.

**En français**

- La cartouche d'origine fonctionne sans modification et à sa vitesse normale ; le relief et les couleurs sont
  ajoutés grâce à la roue du 3D Imager (disque de *Narrow Escape*).
- Route bleue, horizon et collines verts, voiture du joueur rouge, drapeaux rouges et jaunes, panneaux verts,
  taches d'huile orange.
- Les autres voitures reçoivent au hasard l'une de sept couleurs, parmi celles que la roue a le temps de tracer.
- Page DISPLAY avant chaque partie : COLOR+ (montagne enneigée, messages bleu ciel, choix par défaut) ou 3D IMAGER
  BOX (montagne verte, comme sur la boîte).
- Tableau de bord en chiffres vectoriels, messages à pleine luminosité, défilement régulier du texte.
- Menu des réglages (boutons 1 + 2, même en accélérant) : relief de 0 à 10, convergence de −5 à +5, mire, journal.
- Présentation reprise d'*Hyperchase (in 3D)* 0.9, avec signature.
- Le bruit du moteur reprend normalement à la sortie du menu.
- Messages à l'écran et fichier de diagnostic `pp3drom.txt` en anglais.
- Sans la roue, le jeu démarre en 2D ; les quatre boutons ensemble ramènent au menu du PiTrex.
