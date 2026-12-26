# Web Wars (in 3D)/Web Warp (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `web-warp-vX.Y.Z` (the repository holds
several games) and a zip named `WEBWARS3D_WEBWARP3D_PiTrex_vX.Y.Z.zip` whose `ww3d.img`
checksum is listed below. The game calls this first public version “0.9”.

Les versions sont numérotées `MAJEUR.MINEUR.CORRECTIF`. Le numéro figure dans `VERSION` ; chaque version
correspond à une étiquette git `web-warp-vX.Y.Z` et à un zip `WEBWARS3D_WEBWARP3D_PiTrex_vX.Y.Z.zip`. La somme de contrôle MD5 de chaque image est indiquée ci-dessous.

## 0.9.2 — 2026-12-21

`ww3d.img` MD5 `ce290009def93d64e7f9fcdbb8a28dd8` (PiTrex, Pi Zero 2; tested on a console).

- The title page goes straight on to the game (or to the COLORS page once the
  choice is open): the *in 3D* and *AND IN COLOR* pages, and the signature, are
  gone, at the start as at the end screen after 120 creatures.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.

**En français**

- La page de titre mène directement au jeu, ou à la page COLORS si les combinaisons sont débloquées. Les pages
  *in 3D* et *AND IN COLOR*, ainsi que la signature, ont été supprimées, y compris sur l'écran de fin après
  120 créatures.
- Le jeu porte désormais son nom d'origine, suivi de « (in 3D) ».
- Le jeu, le relief, les couleurs et les réglages sont inchangés.

## 0.9.1 — 2026-12-13

`ww3d.img` MD5 `662ebfd6bc9fa95a9f37b7fae1d64305` (PiTrex, tested on a console).

- Test pattern: for each color, a group of three bars at the very start of its
  sector and a group of three at its very end (three groups of 2 x 3 bars for each
  eye), instead of three bars in the middle: any timing error shows.
- Test pattern at the game's own wheel speed: a setting found at another speed did
  not fit the game.
- Its readings (R x.x, L x.x) never drawn over the bars any more (they were
  sometimes missing).

**En français**

- Nouvelle mire : chaque couleur est encadrée par deux groupes de trois barres, l'un au début du
  passage du filtre, l'autre à la fin. Le moindre décalage devient visible.
- La mire tourne à la même vitesse que le jeu : ses réglages sont donc directement valables.
- Les valeurs affichées (R x.x, L x.x) ne recouvrent plus les barres et ne disparaissent plus.

## 0.9.0 — 2026-12-04 — first public version / première version publique

`ww3d.img` MD5 `20d723a3368ffe5395d7f1d5b157d13a` (PiTrex; the earlier development builds were tested on a console, this one in simulation).

- Deeper 3D: 1.5 times the depths of before (at relief 8: centre of the web +1050
  behind the screen, its rim about −1650 in front, the hawk about −2190), relief 8
  by default.
- The menu open, the web no longer waves: the menu, in blue, took nearly all the
  blue sectors, so the paused blue web was drawn a few lines at a time, in turn.
  The menu is now drawn in a color other than the web's (green, or blue when the
  web is green), the paused picture's lines are always the same ones while it is
  open, and the wheel keeps its speed.
- Once the color choice is open: any button skipping the presentation leads to the
  COLORS page (with the last combination; button 4 there starts the game), and
  after a game the COLORS page comes straight after the title.
- The choice just opened (the 20th trophy shown in the trophy room): as the room
  is left, the game pauses on the COLORS page; button 4 takes it up again in the
  colors chosen.
- In a game for two, each player must deliver his own 20 creatures to open the
  choice (the two players' were added together).
- Green sectors start a little later (no green line at the end of the blue), as in
  Star Ship (in 3D).
- Buttons 1 + 2 pressed again while the settings menu is open do nothing (button 1
  closed the menu and gave up the settings, button 2 wrote the journal, which
  stops the picture: the game seemed cut), as in the other games of the series.
- Installation: the game takes the place of **GS BASIC** (`gsbasic.img`), for
  example, or of another program of the same group of the menu that is not a game
  (such as VTERM), so that no one else's game is replaced.
- Both names of the cartridge accepted: *Web Wars* (CRC32 `2EE20103`, taken first
  when both are on the card) and *Web Warp* (`521107C3`), one title letter apart;
  the title page shows the cartridge's own title.
- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel (Narrow Escape).
- The whole picture one cone: the centre of the web the farthest, the rim towards
  you; the hawk, creatures and enemies at the depth of the web they cover.
- Web blue, hawk and creatures green, enemies red; six combinations, chosen on the
  COLORS page once the 20 creatures have been delivered in one game (written to
  the card 3 s after the 20th trophy shows in the room).
- Trophy room: 20 strong colors, dealt at random each game among 256 rooms worked
  out in advance (neighbours of distant hues, the load of each wheel color fitted
  to its time); rainbow arrival tunnel.
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5, test
  pattern for the wheel timing, log on request (button 2).
- Wheel driver brought up to Hyperchase (in 3D) 0.9 and Pole Position (in 3D) 0.9:
  blue started late (no stray red lines on the logo), no text at the very start of
  green, sound restored from the emulated chip after the menu and the saves.
- Presentation: the title page (title and copyright line read from the cartridge's
  header), “in 3D … and in color”, signature “3D BY J.VINCE”.
- Fixes after the first console tests: the title page centred again (the header's
  title ends with a space); the music right after a game over (the sound chip set
  from the emulated one when the sound opens); the COLORS page only after the 20
  creatures (a `1` left in `ww3d.ini` by an earlier version no longer opens it;
  the choice is now kept as `20`); the 20 trophies keep their colors (they no
  longer turn round); the COLORS page's drawings are the game's own hawk and
  drone, the drone with narrower branches.
- On-screen messages and the `ww3drom.txt` diagnostic file in English (`NO ROM`,
  `UNKNOWN ROM VERSION`, `NO SYSTEM ROM`, `UNKNOWN SYSTEM ROM`, `SEE
  WW3DROM.TXT`).
- No wheel: plain 2D game; four buttons: back to the PiTrex menu.

**En français**

- La cartouche d'origine fonctionne sans modification ; le relief et les couleurs sont ajoutés grâce à la roue du 3D
  Imager (disque de *Narrow Escape*). Les deux versions de la cartouche, *Web Wars* et *Web Warp*, sont acceptées.
  Si les deux sont présentes, la première est utilisée.
- Relief en forme de cône : le centre de la toile est loin, son bord vient vers le joueur, et les personnages suivent
  la profondeur de la toile. Il est 1,5 fois plus prononcé que dans les versions d'essai ; relief 8 par défaut.
- Toile bleue, faucon et créatures verts, ennemis rouges. Six combinaisons au choix sur la page COLORS, débloquées
  après avoir rapporté 20 créatures dans une même partie ; à deux, chaque joueur doit rapporter les siennes. Le
  déblocage est enregistré 3 s après l'apparition du vingtième trophée.
- Au moment du déblocage, la partie se met en pause sur la page COLORS dès la sortie de la salle des trophées. La
  page s'affiche ensuite avant chaque partie, avec la dernière combinaison choisie. Le faucon et le drone de l'aperçu
  sont ceux du jeu.
- Salle des trophées : 20 couleurs vives, réparties au hasard à chaque partie parmi 256 dispositions calculées à
  l'avance, de façon que deux voisins soient toujours bien distincts. Tunnel d'arrivée arc-en-ciel.
- Menu des réglages (boutons 1 + 2) : relief de 0 à 10, convergence de −5 à +5, mire, journal à la demande (bouton
  2). Il s'affiche dans une autre couleur que la toile, qui ne tremble plus pendant la pause. Appuyer à nouveau sur
  les boutons 1 + 2 n'a aucun effet.
- Pilotage de la roue aligné sur celui d'*Hyperchase (in 3D)* et de *Pole Position (in 3D)* 0.9 : plus de traits
  parasites sur le logo ni à la fin du bleu, et son rétabli après le menu et les enregistrements.
- Page de titre lue dans la cartouche et recentrée ; musique rétablie après une fin de partie.
- Installation : le jeu remplace **GS BASIC**, ou un autre outil du même groupe du menu (comme VTERM).
- Messages à l'écran et fichier de diagnostic `ww3drom.txt` en anglais.
- Sans la roue, le jeu démarre en 2D ; les quatre boutons ensemble ramènent au menu du PiTrex.
