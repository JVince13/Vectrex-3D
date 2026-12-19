# Vectrex 3D / Color

### Une nouvelle façon de jouer à vos classiques du Vectrex

*Read this in English: [README.md](README.md)*

Le 3D Imager du Vectrex (1983) n'a jamais eu qu'une poignée de jeux.
**Vectrex 3D** l'ouvre aux classiques : **votre propre copie d'une cartouche
d'origine**, exécutée **sans en modifier un seul octet**, s'affiche à travers le
3D Imager **en relief et en couleurs**.

## Le principe

La cartouche tourne dans un Vectrex émulé sur un **PiTrex** (un Raspberry Pi
dans votre Vectrex). Chaque ligne que le jeu trace est captée, reçoit une
profondeur et une couleur, puis est redessinée sur votre vrai Vectrex, une fois
pour chaque œil et pour chaque couleur de la roue du 3D Imager. Le jeu lui-même
ne change pas : mêmes niveaux, mêmes commandes, même son. Seule l'image est
nouvelle.

## Les jeux

| jeu Vectrex | version | image | jeu d'origine | conversion | téléchargement<br>(PiTrex) | téléchargement<br>(UVMC2)<br><sub><i>en cours</i></sub> | instructions |
|---|---|---|:---:|:---:|---|:---:|---|
| **Fortress of Narzod&nbsp;3D** (GCE, 1982) | 0.9.3 | <img src="images/narzod.jpg" width="160" alt="Fortress of Narzod 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger nz3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/narzod-v0.9.3) | — | [français](fortress-of-narzod-3d/LISEZMOI.md) · [English](fortress-of-narzod-3d/README.md) |
| **Hyperchase&nbsp;3D** (GCE, 1982) | 0.9.2 | <img src="images/hyperchase.jpg" width="160" alt="Hyperchase 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger hc3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/hyperchase-v0.9.2) | — | [français](hyperchase-3d/LISEZMOI.md) · [English](hyperchase-3d/README.md) |
| **Polar Rescue&nbsp;3D** (GCE, 1983) | 0.9 | <img src="images/polar-rescue.jpg" width="160" alt="Polar Rescue 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger pr3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/polar-rescue-v0.9.0) | — | [français](polar-rescue-3d/LISEZMOI.md) · [English](polar-rescue-3d/README.md) |
| **Pole Position&nbsp;3D** (GCE, 1983) | 0.9.2 | <img src="images/pole-position.jpg" width="160" alt="Pole Position 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger pp3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/pole-position-v0.9.2) | — | [français](pole-position-3d/LISEZMOI.md) · [English](pole-position-3d/README.md) |
| **Star Hawk&nbsp;3D** (GCE, 1982) | 0.9 | <img src="images/star-hawk.jpg" width="160" alt="Star Hawk 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger sh3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/star-hawk-v0.9.0) | — | [français](star-hawk-3d/LISEZMOI.md) · [English](star-hawk-3d/README.md) |
| **Star Trek&nbsp;3D/Star Ship&nbsp;3D** (GCE, 1982) | 0.9.1 | <img src="images/star-trek-star-ship.jpg" width="160" alt="Star Trek 3D/Star Ship 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger ss3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/star-ship-v0.9.1) | — | [français](star-ship-3d/LISEZMOI.md) · [English](star-ship-3d/README.md) |
| **Stevedore&nbsp;(color)** (Graham Toal, 2020) | 0.9 | <img src="images/stevedore-color.jpg" width="160" alt="Stevedore (color)"> | Vectrex (homebrew moderne) | <sub>NB<br>en<br>couleur</sub> | [**Télécharger stcolor.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/stevedore-color-v0.9.0) | — | [français](stevedore-color/LISEZMOI.md) · [English](stevedore-color/README.md) |
| **Web Wars&nbsp;3D/Web Warp&nbsp;3D** (GCE, 1983) | 0.9.1 | <img src="images/web-wars-web-warp.jpg" width="160" alt="Web Wars 3D/Web Warp 3D"> | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger ww3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/web-warp-v0.9.1) | — | [français](web-warp-3d/LISEZMOI.md) · [English](web-warp-3d/README.md) |

Les fichiers prêts à l'emploi (`nz3d.img`, `hc3d.img`, `pp3d.img`, `pr3d.img`, `sh3d.img`, `ss3d.img`, `stcolor.img`, `ww3d.img`) ne sont **pas** parmi les fichiers source
de cette page : ils sont dans le zip joint à la **Release** de chaque jeu (lien
ci-dessus, puis *Assets*). Il vous faut aussi votre propre copie de la
cartouche du jeu.

D'autres jeux suivront.

## Ce qu'il faut

- un **Vectrex** avec le **3D Imager** (GCE) ; sa roue de couleurs est celle de
  *Narrow Escape*, la seule que ces programmes pilotent ;
- un **PiTrex** avec un **Raspberry Pi Zero 2 W** et la carte SD de Malban ;
- **votre propre image de chaque cartouche** : aucune ROM de jeu n'est fournie
  ici, et il n'y en aura jamais.

La page de chaque jeu explique son installation, ses commandes et ses réglages
3D. Sur le PiTrex, chaque jeu prend la place de **GS BASIC** par exemple, ou de
tout autre programme du même groupe du menu qui n'est pas un jeu, comme
**VTERM** : aucun jeu d'un autre auteur n'est remplacé. Les téléchargements sont sur la [page Releases](https://github.com/JVince13/vectrex-3D/releases).

## Droits et avertissement

Projets de fan gratuits et non commerciaux, **sans lien** avec GCE, Milton
Bradley, Namco, Paramount ni aucun détenteur de droits sur le Vectrex ou ses jeux. Les jeux et la
ROM système du Vectrex appartiennent à leurs ayants droit : **ne les partagez
jamais ici.** Code sous licence **GNU GPL version 3 ou ultérieure**
([LICENSE](LICENSE)).

Tout est fourni **« en l'état », sans aucune garantie**. Les programmes peuvent
encore contenir des bogues ; **vous les utilisez à vos propres risques**, et
l'auteur décline toute responsabilité pour tout dommage à votre matériel ou à
vos données. Voir l'*Avertissement* de chaque jeu et les articles 15 et 16 de
la [licence GNU GPL](LICENSE).

## Crédits

- **Jerome V. (J.Vince)** : l'idée, la direction artistique, tous les essais sur
  la console, chaque décision.
- **Malban** : le SDK bare-metal du PiTrex, la routine des textes, l'émulateur
  dont la ROM système est utilisée, et de nombreux exemples.
- **OmberTech** : le matériel du PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex au cœur de ces
  programmes.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui explique comment la
  roue du 3D Imager est pilotée.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et les
  jeux.
- **Graham Toal** : *Stevedore* (Stevedore (color) est publié avec son accord).
- **Madtronix** : pour avoir fait revenir le 3D Imager.
- Les auteurs des bibliothèques incluses dans le SDK de Malban, et le projet
  xPack (compilateur ARM).
- Toute la communauté Vectrex qui fait vivre cette machine.

La page propre à chaque jeu donne ses crédits en détail.
