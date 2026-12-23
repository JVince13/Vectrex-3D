# Web Wars (in 3D)/Web Warp (in 3D) — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `web-warp-vX.Y.Z` (the repository holds
several games) and a zip named `WEBWARS3D_WEBWARP3D_PiTrex_vX.Y.Z.zip` whose `ww3d.img`
checksum is listed below. The game calls this first public version “0.9”.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `web-warp-vX.Y.Z` et un zip `WEBWARS3D_WEBWARP3D_PiTrex_vX.Y.Z.zip`
dont l'empreinte MD5 de `ww3d.img` est donnée ci-dessous. Le jeu appelle cette
première version publique « 0.9 ».

## 0.9.2 — 2026-12-21

`ww3d.img` MD5 `ce290009def93d64e7f9fcdbb8a28dd8` (PiTrex, Pi Zero 2; not yet tested on a console / pas encore essayée sur console).

- The title page goes straight on to the game (or to the COLORS page once the
  choice is open): the *in 3D* and *AND IN COLOR* pages, and the signature,
  are gone, at the start as at the end screen after 120 creatures.
- Name: the original name followed by “(in 3D)”.
- Nothing else changed: same game, same 3D, same colors, same settings.
- La page de titre s'enchaîne directement avec le jeu (ou avec la page COLORS
  une fois le choix ouvert) : les pages *in 3D* et *AND IN COLOR*, et la
  signature, sont retirées, au début comme à l'écran de fin après 120
  créatures.
- Nom : le nom d'origine suivi de « (in 3D) ».
- Rien d'autre ne change : même jeu, même 3D, mêmes couleurs, mêmes réglages.

## 0.9.1 — 2026-12-13

`ww3d.img` MD5 `662ebfd6bc9fa95a9f37b7fae1d64305` (PiTrex, tested on a console / essayée sur console).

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

## 0.9.0 — 2026-12-04 — first public version / première version publique

`ww3d.img` MD5 `20d723a3368ffe5395d7f1d5b157d13a` (PiTrex; the earlier development builds were tested on a console, this one in simulation / les versions de développement ont été essayées sur console, celle-ci en simulation).

- Deeper 3D: 1.5 times the depths of before (at relief 8: centre of the
  web +1050 behind the screen, its rim about −1650 in front, the hawk about
  −2190), relief 8 by default / 3D plus profonde : 1,5 fois les profondeurs
  d'avant (au relief 8 : centre de la toile à +1050 derrière l'écran, son bord
  vers −1650 devant, le faucon vers −2190), relief 8 par défaut.
- The menu open, the web no longer waves: the menu, in blue, took nearly all
  the blue sectors, so the paused blue web was drawn a few lines at a time,
  in turn. The menu is now drawn in a color other than the web's (green, or
  blue when the web is green), the paused picture's lines are always the
  same ones while it is open, and the wheel keeps its speed / menu ouvert, la
  toile n'ondule plus : le menu, en bleu, prenait presque tout le bleu, et la
  toile bleue en pause n'était dessinée que quelques lignes à la fois, à tour
  de rôle. Le menu est maintenant dessiné dans une autre couleur que la toile
  (vert, ou bleu si la toile est verte), l'image en pause garde toujours les
  mêmes lignes pendant le menu, et la roue garde sa vitesse.
- Once the color choice is open: any button skipping the presentation leads
  to the COLORS page (with the last combination; button 4 there starts the
  game), and after a game the COLORS page comes straight after the title /
  une fois le choix des couleurs ouvert : tout bouton qui passe la
  présentation mène à la page COLORS (avec la dernière combinaison ; le
  bouton 4 y lance la partie), et après une partie la page COLORS vient
  juste après le titre.
- The choice just opened (the 20th trophy shown in the trophy room): as the
  room is left, the game pauses on the COLORS page; button 4 takes it up
  again in the colors chosen / le choix tout juste ouvert (le 20ᵉ trophée
  exposé dans la salle des trophées) : en sortant de la salle, le jeu se met
  en pause sur la page COLORS ; le bouton 4 le reprend dans les couleurs
  choisies.
- In a game for two, each player must deliver his own 20 creatures to open
  the choice (the two players' were added together) / dans une partie à
  deux, chaque joueur doit livrer ses propres 20 créatures pour ouvrir le
  choix (celles des deux joueurs s'additionnaient).
- Green sectors start a little later (no green line at the end of the
  blue), as in Star Ship (in 3D) / le vert commence un peu plus tard (plus de
  trait vert à la fin du bleu), comme dans Star Ship (in 3D).
- Buttons 1 + 2 pressed again while the settings menu is open do nothing
  (button 1 closed the menu and gave up the settings, button 2 wrote the
  journal, which stops the picture: the game seemed cut), as in the other
  games of the series / les boutons 1 + 2 pressés de nouveau dans le menu des
  réglages n'ont plus aucun effet (le 1 fermait le menu, le 2 écrivait le
  journal, ce qui arrête l'image : le jeu semblait coupé), comme dans les
  autres jeux de la série.
- Installation: the game takes the place of **GS BASIC** (`gsbasic.img`),
  for example, or of another program of the same group of the menu that is
  not a game (such as VTERM), so that no one else's game is replaced /
  installation : le jeu prend la place de **GS BASIC** par exemple, ou d'un
  autre programme du même groupe du menu qui n'est pas un jeu (comme VTERM),
  pour ne remplacer le jeu de personne.
- Both names of the cartridge accepted: *Web Wars* (CRC32 `2EE20103`, taken
  first when both are on the card) and *Web Warp* (`521107C3`), one title
  letter apart; the title page shows the cartridge's own title / les deux noms
  de la cartouche acceptés : *Web Wars* (pris en premier si les deux sont sur
  la carte) et *Web Warp*, à une lettre de titre près ; la page de titre
  affiche le titre de la cartouche.
- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel (Narrow Escape) / cartouche d'origine non modifiée ; 3D et couleurs par
  la roue du 3D Imager (Narrow Escape).
- The whole picture one cone: the centre of the web the farthest, the rim
  towards you; the hawk, creatures and enemies at the depth of the web they
  cover / toute l'image en un cône : le centre de la toile le plus loin, le bord
  vers vous ; faucon, créatures et ennemis à la profondeur de la toile qu'ils
  couvrent.
- Web blue, hawk and creatures green, enemies red; six combinations, chosen on
  the COLORS page once the 20 creatures have been delivered in one game
  (written to the card 3 s after the 20th trophy shows in the room) /
  toile bleue, faucon et créatures verts, ennemis rouges ; six combinaisons,
  choisies sur la page COLORS une fois les 20 créatures livrées dans une même
  partie (écrit sur la carte 3 s après l'apparition du 20ᵉ trophée).
- Trophy room: 20 strong colors, dealt at random each game among 256 rooms
  worked out in advance (neighbours of distant hues, the load of each wheel
  color fitted to its time); rainbow arrival tunnel / salle des trophées :
  20 couleurs franches, tirées au hasard à chaque partie parmi 256 salles
  calculées à l'avance ; tunnel d'arrivée arc-en-ciel.
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5,
  test pattern for the wheel timing, log on request (button 2) / menu de
  réglage ouvert par les boutons 1 + 2 : relief 0–10, convergence −5…+5, mire,
  journal sur demande (bouton 2).
- Wheel driver brought up to Hyperchase (in 3D) 0.9 and Pole Position (in 3D) 0.9: blue
  started late (no stray red lines on the logo), no text at the very start of
  green, sound restored from the emulated chip after the menu and the saves /
  pilote de la roue au niveau d'Hyperchase (in 3D) 0.9 et de Pole Position (in 3D) 0.9 :
  bleu commencé tard, pas de texte au tout début du vert, son rétabli depuis la
  puce émulée après le menu et les enregistrements.
- Presentation: the title page (title and copyright line read from the
  cartridge's header), “in 3D … and in color”, signature “3D BY J.VINCE” /
  présentation : page de titre (lue dans l'en-tête de la cartouche), « in 3D … and
  in color », signature.
- Fixes after the first console tests / corrections après les premiers essais
  sur console: the title page centred again (the header's title ends with a
  space) / page de titre recentrée ; the music right after a game over (the
  sound chip set from the emulated one when the sound opens) / la musique
  juste après une fin de partie ; the COLORS page only after the 20 creatures
  (a `1` left in `ww3d.ini` by an earlier version no longer opens it; the
  choice is now kept as `20`) / la page COLORS seulement après les 20
  créatures ; the 20 trophies keep their colors (they no longer turn round) /
  les 20 trophées gardent leurs couleurs ; the COLORS page's drawings are the
  game's own hawk and drone, the drone with narrower branches / les dessins de
  la page COLORS sont le faucon et le drone du jeu, le drone aux branches plus
  étroites.
- On-screen messages and the `ww3drom.txt` diagnostic file in English
  (`NO ROM`, `UNKNOWN ROM VERSION`, `NO SYSTEM ROM`,
  `UNKNOWN SYSTEM ROM`, `SEE WW3DROM.TXT`) / messages à l'écran et fichier de
  diagnostic en anglais.
- No wheel: plain 2D game; four buttons: back to the PiTrex menu / sans roue :
  jeu 2D ; quatre boutons : retour au menu du PiTrex.
