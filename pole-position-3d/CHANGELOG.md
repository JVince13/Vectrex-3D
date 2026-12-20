# Pole Position (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `pole-position-vX.Y.Z` (the repository
holds several games) and a zip named `POLEPOSITION3D_PiTrex_vX.Y.Z.zip` whose
`pp3d.img` checksum is listed below. The game calls this first public version
“0.9”.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `pole-position-vX.Y.Z` et un zip
`POLEPOSITION3D_PiTrex_vX.Y.Z.zip` dont l'empreinte MD5 de `pp3d.img` est
donnée ci-dessous. Le jeu appelle cette première version publique « 0.9 ».

## 0.9.3 — 2026-12-21

`pp3d.img` MD5 `a3f40d6cf966eb3a73751eb428b9d8c5` (PiTrex, Pi Zero 2; not yet tested on a console / pas encore essayée sur console).

- The title page goes straight on to the DISPLAY page: the *in 3D* and *AND IN
  COLOR* pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec la page DISPLAY : les pages *in
  3D* et *AND IN COLOR*, et la signature, sont retirées.
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.2 — 2026-12-13

`pp3d.img` MD5 `8142d6d2551139e30b09b127dbb91c13` (PiTrex, tested on a console / essayée sur console).

- Test pattern: for each color, a group of three bars at the very start of
  its sector and a group of three at its very end (three groups of 2 x 3 bars
  for each eye), instead of three bars in the middle: any timing error shows.
- Test pattern at the game's own wheel speed: a setting found at another
  speed did not fit the game.
- Its readings (R x.x, L x.x) never drawn over the bars any more (they were
  sometimes missing).
- The cartridge's title centred on the title page.
- Mire : pour chaque couleur, un groupe de trois barres tout au début de son
  secteur et un groupe de trois tout à sa fin (trois groupes de 2 x 3 barres
  par œil), au lieu de trois barres au milieu : la moindre erreur de calage
  se voit.
- Mire à la vitesse de la roue pendant le jeu : un réglage trouvé à une autre
  vitesse ne convenait pas au jeu.
- Ses textes (R x.x, L x.x) ne sont plus dessinés sur les barres (ils
  manquaient parfois).
- Le titre de la cartouche centré sur la page de titre.

## 0.9.1 — 2026-12-06

`pp3d.img` MD5 `7a60d9dfbfd3dd6d5f522eae50b16371` (PiTrex; the button fix is Star Ship (in 3D)'s code, checked there in simulation / la correction des boutons est le code de Star Ship (in 3D), vérifié en simulation).

- Buttons 1 + 2 pressed again while the settings menu is open do nothing (they closed it and wrote the log at the same time, and the game restarted) /
  les boutons 1 + 2 pressés de nouveau dans le menu des réglages n'ont plus
  aucun effet (ils le fermaient en écrivant le journal, et le jeu redémarrait).
- Installation: the game now takes the place of **GS BASIC** (`gsbasic.img`),
  for example, or of another program of the same group of the menu that is
  not a game (such as VTERM), so that no one else's game is replaced /
  installation : le jeu prend désormais la place de **GS BASIC** par exemple,
  ou d'un autre programme du même groupe du menu qui n'est pas un jeu (comme
  VTERM), pour ne remplacer le jeu de personne.

## 0.9.0 — 2026-12-04 — first public version / première version publique

`pp3d.img` MD5 `dc45f333a5e7c6ba25e5f078b6be7dc3` (PiTrex, tested on a console / essayée sur console).

- Original cartridge run unmodified, at its own speed; 3D and colors added
  through the 3D Imager wheel (Narrow Escape) / cartouche d'origine non
  modifiée, à sa vitesse ; 3D et couleurs par la roue du 3D Imager (Narrow
  Escape).
- Road blue, horizon and hills green, your car red, start flags red and
  yellow, billboards green, oil slicks orange / route bleue, horizon et
  collines verts, votre voiture rouge, drapeaux rouges et jaunes, panneaux
  verts, taches d'huile orange.
- Other cars in seven colors, each drawn at random among those the wheel has
  room for at that moment / autres voitures en sept couleurs, tirées au hasard
  parmi celles que la roue peut encore tracer.
- DISPLAY page before each game: COLOR+ (snowy mountain, orange flanks, white
  snow, sky blue messages; default) or 3D IMAGER BOX (all-green mountain, as
  on the box) / page DISPLAY avant chaque partie : COLOR+ (par défaut) ou
  3D IMAGER BOX.
- Panel in vector digits; messages at full brightness; the scrolling message
  follows its steady speed / tableau de bord en chiffres vectoriels ; messages
  à pleine intensité ; le texte qui défile suit sa vitesse régulière.
- Settings menu opened with buttons 1 + 2 (even while accelerating): relief
  0–10, convergence −5…+5, test pattern for the wheel timing, log / menu de
  réglage ouvert par les boutons 1 + 2 (même en accélérant) : relief 0–10,
  convergence −5…+5, mire de calage, journal.
- Presentation: “in 3D … and in color” (from Hyperchase (in 3D) 0.9), signature
  “3D BY J.VINCE” / présentation reprise d'Hyperchase (in 3D) 0.9, signature.
- Engine sound kept after leaving the menu / bruit du moteur conservé après le
  menu.
- On-screen messages and the `pp3drom.txt` diagnostic file in English
  (`NO POLE POSITION ROM`, `UNKNOWN ROM VERSION`, `NO SYSTEM ROM`,
  `UNKNOWN SYSTEM ROM`, `SEE PP3DROM.TXT`) / messages à l'écran et fichier de
  diagnostic en anglais.
- No wheel: plain 2D game; four buttons: back to the PiTrex menu / sans roue :
  jeu 2D ; quatre boutons : retour au menu du PiTrex.
