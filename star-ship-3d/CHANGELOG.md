# Star Ship (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `star-ship-vX.Y.Z` (the repository holds
several games) and a zip named `STARSHIP3D_PiTrex_vX.Y.Z.zip` whose `ss3d.img`
checksum is listed below. The game calls this first public version “0.9”.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `star-ship-vX.Y.Z` et à un zip `STARSHIP3D_PiTrex_vX.Y.Z.zip`. La somme de contrôle MD5 de chaque image est indiquée ci-dessous.

## 0.9.3 — 2026-12-23

`ss3d.img` MD5 `074ea6b58e8af0ae3e3ff055c287ac30` (PiTrex, Pi Zero 2).

- When several versions of the cartridge are on the card, *Star Ship* is now taken
  first, then *Star Trek: The Motion Picture* (it was the other way round). *Star
  Trek* alone on the card still plays as before.
- The zip is now named `STARSHIP3D_PiTrex_vX.Y.Z.zip`.

**En français**

- Si plusieurs versions de la cartouche sont sur la carte, *Star Ship* est désormais prioritaire sur *Star Trek: The
  Motion Picture* ; c'était auparavant l'inverse. *Star Trek* seule fonctionne comme avant.
- Le zip s'appelle désormais `STARSHIP3D_PiTrex_vX.Y.Z.zip`.

## 0.9.2 — 2026-12-21

`ss3d.img` MD5 `32eaacc99b5bdc976a29b74c18615efe` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the game: the *in 3D* and *AND IN COLOR*
  pages, and the signature, are gone.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement au jeu. Les pages *in 3D* et *AND IN COLOR*, ainsi que
  la signature, ont été supprimées.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.1 — 2026-12-13

`ss3d.img` MD5 `cb5fde9ed2cd4c84a255d563e2b993b1` (PiTrex, tested on a console).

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

## 0.9.0 — 2026-12-05 — first public version / première version publique

`ss3d.img` MD5 `828819276365b8168a0d28f61c1fe2db` (PiTrex; checked in simulation).

- Original cartridge run unmodified, at its own speed; 3D and colors added through
  the 3D Imager wheel (Narrow Escape).
- Common parts taken from Pole Position (in 3D) 0.9: wheel driver, corrected "3D"
  logo (from Hyperchase (in 3D) 0.9), settings menu with log, English messages.
- Relief from the game's zooms, Narzod (in 3D)'s strength; sight the nearest,
  stars at the back, a third of them on a plane a little forward.
- Enemy ships: colors drawn at random for each sector, the two shapes never
  sharing a color of the wheel; missiles in their ship's color.
- Supply ship green (door and beams yellow); black hole sky blue and flat;
  flagship with white triangles and a yellow reactor, its base in a strong color
  drawn at random (red, blue, magenta, cyan) and kept until it is shot down in the
  current game, its mines in random strong colors.
- Sight yellow, lasers white, broken screen white, energy gauges blue / yellow /
  red; messages blue at full brightness.
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5, test
  pattern, log.
- Green sectors start a little later (no green line at the end of the blue).
- On READY CAPTAIN, SECTOR and the other message screens the wheel is held at 22
  turns a second, as in the presentation (the messages faded and wavered while it
  sped up).
- READY CAPTAIN, SECTOR, REPLAY and PAUSE printed as the console prints them, in
  sky blue: printed in the blue sector and in the green one, twice per turn and
  per eye instead of once (in blue alone they looked switched off).
- Buttons 1 + 2 pressed again while the menu is open do nothing (they used to
  close it and write the log at once, and the game restarted).
- Plays the same game sold as *Star Trek: The Motion Picture*: its usual image
  (STAR TREK - THE GAME, another build of the program, with its own map of
  addresses) and its "[a1]" image (Star Ship's program under another title); when
  several are on the card, Star Trek is taken first; the presentation shows the
  title of the cartridge used.
- *Star Trek - The Game*: no more demonstration after its PLAYER / GAME page. That
  version plays a demonstration (the controller ignored, until a button restarts
  the console) when no button is down as the page ends; the button that skips the
  presentation is kept from the console until let go, so the page always timed out
  and the game looked stuck after NEXT SECTOR. Button 4 is now shown to it there.
- Installation: the game takes the place of **GS BASIC** (`gsbasic.img`), for
  example, or of another program of the same group of the menu that is not a game
  (such as VTERM).
- No wheel: plain 2D game; four buttons: back to the PiTrex menu.

**En français**

- La cartouche d'origine fonctionne sans modification et à sa vitesse normale ; le relief et les couleurs sont
  ajoutés grâce à la roue du 3D Imager (disque de *Narrow Escape*).
- Pilotage de la roue, menu, journal et messages en anglais repris de *Pole Position (in 3D)* 0.9 ; logo « 3D »
  corrigé d'*Hyperchase (in 3D)* 0.9.
- Relief tiré des zooms du jeu, de même force que dans *Fortress of Narzod (in 3D)* : viseur au premier plan,
  étoiles au fond, un tiers d'entre elles légèrement en avant.
- Vaisseaux ennemis : couleurs tirées au sort à chaque secteur, toujours bien distinctes d'une forme à l'autre ;
  missiles de la couleur du vaisseau qui les tire.
- Ravitailleur vert à porte et rayons jaunes ; trou noir bleu ciel, sans relief ; vaisseau amiral à triangles blancs
  et réacteur jaune, dont la base change de couleur après chaque destruction ; mines de couleurs vives.
- Viseur jaune, lasers et écran brisé blancs, jauges bleues, puis jaunes et rouges.
- READY CAPTAIN, SECTOR, REPLAY et PAUSE en bleu ciel : ils sont tracés deux fois par tour et par œil au lieu d'une,
  car le bleu seul manquait de luminosité. La roue garde une vitesse de 22 tours par seconde pendant leur
  affichage, ce qui supprime les vacillements.
- Menu des réglages (boutons 1 + 2) : relief de 0 à 10, convergence de −5 à +5, mire, journal. Appuyer à nouveau
  sur les boutons 1 + 2 dans le menu n'a aucun effet.
- Le vert commence un peu plus tard, ce qui supprime un trait vert parasite à la fin du bleu.
- *Star Trek: The Motion Picture* est aussi acceptée, dans sa version courante (STAR TREK - THE GAME) comme dans la
  version « [a1] ». Si plusieurs versions sont présentes, elle est prioritaire. La présentation affiche le titre de
  la cartouche utilisée.
- *Star Trek - The Game* : la partie démarre normalement après la page PLAYER / GAME. Le jeu passait auparavant en
  démonstration et semblait bloqué après NEXT SECTOR.
- Installation : le jeu remplace **GS BASIC**, ou un autre outil du même groupe du menu (comme VTERM).
- Sans la roue, le jeu démarre en 2D ; les quatre boutons ensemble ramènent au menu du PiTrex.
