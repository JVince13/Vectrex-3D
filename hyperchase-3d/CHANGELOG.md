# Hyperchase 3D — Changelog / Journal des versions

Versioning: `MAJOR.MINOR.PATCH` ([semver](https://semver.org)). The number is in
`VERSION`; each release is a git tag `hyperchase-vX.Y.Z` (the repository holds
several games) and a zip named `HYPERCHASE3D_PiTrex_vX.Y.Z.zip` whose `hc3d.img`
checksum is listed below. The game calls this first public version “0.9”.
Numérotation `MAJEUR.MINEUR.CORRECTIF` : le numéro est dans `VERSION`, chaque
version est un tag git `hyperchase-vX.Y.Z` et un zip `HYPERCHASE3D_PiTrex_vX.Y.Z.zip`
dont l'empreinte MD5 de `hc3d.img` est donnée ci-dessous. Le jeu appelle cette
première version publique « 0.9 ».

## 0.9.0 — 2026-12-03 — first public version / première version publique

`hc3d.img` MD5 `f25576c431490d39b8ccfd26bea7f461` (PiTrex, tested on a console / essayée sur console).

- Original cartridge run unmodified; 3D and colors added through the 3D Imager
  wheel (Narrow Escape) / cartouche d'origine non modifiée ; 3D et couleurs par
  la roue du 3D Imager (Narrow Escape).
- Scenery colored by kind and series (grass, poles, barriers, street lamps,
  round trees, tunnel, rocks), road always green, your car red, other cars
  blue / décor coloré par genre et par série, route toujours verte, votre
  voiture rouge, autres voitures bleues.
- Your car and the other cars are enlarged in proportion to the relief that
  brings them out of the screen / voitures agrandies en proportion du relief
  qui les fait sortir de l'écran.
- One game picture per wheel turn (27 a second, never below 22) / une image de
  jeu par tour de roue (27 par seconde, jamais moins de 22).
- Settings menu opened with buttons 1 + 2: relief 0–10, convergence −5…+5,
  test pattern for the wheel timing / menu de réglage ouvert par les boutons
  1 + 2 : relief 0–10, convergence −5…+5, mire de calage.
- Presentation: “in 3D … and in color” (logo from Web Warp 3D), signature
  “3D BY J.VINCE” / présentation, logo de Web Warp 3D, signature.
- Engine sound kept after leaving the menu / bruit du moteur conservé après le
  menu.
- On-screen messages and the `hc3drom.txt` diagnostic file in English
  (`HYPERCHASE ROM MISSING`, `UNKNOWN ROM VERSION`, `SYSTEM ROM MISSING`,
  `UNKNOWN SYSTEM ROM`, `SEE HC3DROM.TXT`) / messages à l'écran et fichier de
  diagnostic en anglais.
- No wheel: plain 2D game; four buttons: back to the PiTrex menu / sans roue :
  jeu 2D ; quatre boutons : retour au menu du PiTrex.
