# Star Ship (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `star-ship-vX.Y.Z` (the repository holds
several games) and a zip named `STARSHIP3D_PiTrex_vX.Y.Z.zip` whose `ss3d.img`
checksum is listed below. The game calls this first public version “0.9”.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `star-ship-vX.Y.Z` et un zip `STARSHIP3D_PiTrex_vX.Y.Z.zip`
dont l'empreinte MD5 de `ss3d.img` est donnée ci-dessous. Le jeu appelle cette
première version publique « 0.9 ».

## 0.9.3 — 2026-12-23

`ss3d.img` MD5 `074ea6b58e8af0ae3e3ff055c287ac30` (PiTrex, Pi Zero 2).

- When several versions of the cartridge are on the card, *Star Ship* is now
  taken first, then *Star Trek: The Motion Picture* (it was the other way
  round). *Star Trek* alone on the card still plays as before.
- The zip is now named `STARSHIP3D_PiTrex_vX.Y.Z.zip`.
- Si plusieurs versions de la cartouche sont sur la carte, *Star Ship* passe
  désormais en premier, puis *Star Trek: The Motion Picture* (c'était
  l'inverse). *Star Trek* seul sur la carte se joue toujours comme avant.
- Le zip s'appelle désormais `STARSHIP3D_PiTrex_vX.Y.Z.zip`.

## 0.9.2 — 2026-12-21

`ss3d.img` MD5 `32eaacc99b5bdc976a29b74c18615efe` (PiTrex, Pi Zero 2; not yet tested on a console / pas encore essayée sur console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec le jeu : les pages *in 3D* et
  *AND IN COLOR*, et la signature, sont retirées.
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.1 — 2026-12-13

`ss3d.img` MD5 `cb5fde9ed2cd4c84a255d563e2b993b1` (PiTrex, tested on a console / essayée sur console).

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

## 0.9.0 — 2026-12-05 — first public version / première version publique

`ss3d.img` MD5 `828819276365b8168a0d28f61c1fe2db` (PiTrex; checked in simulation / vérifiée en simulation).

- Original cartridge run unmodified, at its own speed; 3D and colors added
  through the 3D Imager wheel (Narrow Escape) / cartouche d'origine non
  modifiée, à sa vitesse ; 3D et couleurs par la roue du 3D Imager (Narrow
  Escape).
- Common parts taken from Pole Position (in 3D) 0.9: wheel driver, corrected "3D"
  logo (from Hyperchase (in 3D) 0.9), settings menu with log, English messages /
  parties communes reprises de Pole Position (in 3D) 0.9 : pilote, logo « 3D »
  corrigé, menu avec journal, messages en anglais.
- Relief from the game's zooms, Narzod (in 3D)'s strength; sight the nearest, stars
  at the back, a third of them on a plane a little forward / relief par les
  zooms du jeu, force de Narzod (in 3D) ; viseur le plus proche, étoiles au fond,
  un tiers sur un plan légèrement avancé.
- Enemy ships: colors drawn at random for each sector, the two shapes never
  sharing a color of the wheel; missiles in their ship's color / vaisseaux
  ennemis : couleurs tirées au sort à chaque secteur, sans couleur du disque en
  commun ; missiles de la couleur de leur vaisseau.
- Supply ship green (door and beams yellow); black hole sky blue and flat;
  flagship with white triangles and a yellow reactor, its base in a strong
  color drawn at random (red, blue, magenta, cyan) and kept until it is shot
  down in the current game, its mines in random strong colors / ravitailleur vert (porte et
  rayons jaunes) ; trou noir bleu ciel, à plat ; vaisseau amiral à triangles
  blancs et réacteur jaune, sa base d'une couleur franche tirée au sort à
  nouvelle partie ou après qu'il a été abattu (rouge, bleu, magenta, cyan),
  mines de couleurs
  franches au hasard.
- Sight yellow, lasers white, broken screen white, energy gauges blue / yellow
  / red; messages blue at full brightness / viseur jaune, lasers blancs, écran
  brisé blanc, jauges bleu / jaune / rouge ; messages bleus à pleine intensité.
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5, test
  pattern, log / menu de réglage par les boutons 1 + 2 : relief, convergence,
  mire, journal.
- Green sectors start a little later (no green line at the end of the blue) /
  le vert commence un peu plus tard (plus de trait vert à la fin du bleu).
- On READY CAPTAIN, SECTOR and the other message screens the wheel is held at
  22 turns a second, as in the presentation (the messages faded and wavered
  while it sped up) / sur READY CAPTAIN, SECTOR et les autres messages, la
  roue est tenue à 22 tours par seconde, comme pendant la présentation (les
  messages baissaient et vacillaient pendant qu'elle accélérait).
- READY CAPTAIN, SECTOR, REPLAY and PAUSE printed as the console prints
  them, in sky blue: printed in the blue sector and in the green one, twice
  per turn and per eye instead of once (in blue alone they looked switched
  off) / READY CAPTAIN, SECTOR, REPLAY et PAUSE imprimés comme la console, en
  bleu ciel : imprimés dans le secteur bleu et dans le vert, deux fois par tour
  et par œil au lieu d'une (en bleu seul, ils paraissaient éteints).
- Buttons 1 + 2 pressed again while the menu is open do nothing (they used to
  close it and write the log at once, and the game restarted) / les boutons
  1 + 2 pressés de nouveau dans le menu n'ont plus aucun effet (ils le
  fermaient en écrivant le journal, et le jeu redémarrait).
- Plays the same game sold as *Star Trek: The Motion Picture*: its usual
  image (STAR TREK - THE GAME, another build of the program, with its own map
  of addresses) and its "[a1]" image (Star Ship's program under another
  title); when several are on the card, Star Trek is taken first; the
  presentation shows the title of the cartridge used / joue aussi le même jeu
  vendu sous le nom de *Star Trek: The Motion Picture* : son image habituelle
  (STAR TREK - THE GAME, une autre version du programme, avec sa propre table
  d'adresses) et l'image « [a1] » (le programme de Star Ship sous un autre
  titre) ; si plusieurs sont sur la carte, Star Trek passe en premier ; la
  présentation affiche le titre de la cartouche utilisée.
- *Star Trek - The Game*: no more demonstration after its PLAYER / GAME
  page. That version plays a demonstration (the controller ignored, until a
  button restarts the console) when no button is down as the page ends; the
  button that skips the presentation is kept from the console until let go,
  so the page always timed out and the game looked stuck after NEXT SECTOR.
  Button 4 is now shown to it there / *Star Trek - The Game* : plus de
  démonstration après sa page PLAYER / GAME. Cette version joue une
  démonstration (manette ignorée, jusqu'à ce qu'un bouton relance la console)
  quand aucun bouton n'est enfoncé à la fin de la page ; le bouton qui saute
  la présentation étant retenu jusqu'au relâchement, la page se fermait
  toujours d'elle-même et le jeu semblait bloqué après NEXT SECTOR. Le
  bouton 4 lui est désormais présenté à ce moment.
- Installation: the game takes the place of **GS BASIC** (`gsbasic.img`), for
  example, or of another program of the same group of the menu that is not a
  game (such as VTERM) / installation : le jeu prend la place de **GS BASIC**
  par exemple, ou d'un autre programme du même groupe du menu qui n'est pas un
  jeu (comme VTERM).
- No wheel: plain 2D game; four buttons: back to the PiTrex menu / sans roue :
  jeu 2D ; quatre boutons : retour au menu du PiTrex.
