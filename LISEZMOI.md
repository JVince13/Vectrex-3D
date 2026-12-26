# Vectrex 3D / Color

### Redécouvrez les classiques du Vectrex en relief et en couleurs

*Read this in English: [README.md](README.md)*

Sorti en 1983, le 3D Imager du Vectrex n'a jamais eu qu'une poignée de jeux.
**Vectrex 3D** l'ouvre aux classiques de la console : **votre propre copie d'une
cartouche d'origine**, exécutée **sans en modifier un seul octet**, s'affiche dans
le casque **en relief et en couleurs**.

## Comment ça marche

La cartouche s'exécute dans un Vectrex émulé, sur un **PiTrex** (un Raspberry Pi
branché sur le Vectrex). Chaque trait du jeu reçoit une profondeur et une couleur,
puis il est redessiné sur votre vrai Vectrex, une fois pour chaque œil et pour
chaque couleur de la roue du 3D Imager. Le jeu reste le même : mêmes niveaux,
mêmes commandes, même son. Seule l'image change.

## Les jeux

| jeu Vectrex | version | jeu d'origine | conversion | téléchargement<br>(PiTrex) | téléchargement<br>(UVMC2) | instructions |
|---|---|:---:|:---:|---|:---:|---|
| **Fortress of Narzod&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.4 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger nz3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/narzod-v0.9.4) | <sub><i>en cours</i></sub> | [français](fortress-of-narzod-3d/LISEZMOI.md) · [English](fortress-of-narzod-3d/README.md) |
| **Hyperchase&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.3 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger hc3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/hyperchase-v0.9.3) | <sub><i>en cours</i></sub> | [français](hyperchase-3d/LISEZMOI.md) · [English](hyperchase-3d/README.md) |
| **Polar Rescue&nbsp;(in&nbsp;3D)** (GCE, 1983) | 0.9.2 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger pr3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/polar-rescue-v0.9.2) | <sub><i>en cours</i></sub> | [français](polar-rescue-3d/LISEZMOI.md) · [English](polar-rescue-3d/README.md) |
| **Pole Position&nbsp;(in&nbsp;3D)** (GCE, 1983) | 0.9.3 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger pp3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/pole-position-v0.9.3) | <sub><i>en cours</i></sub> | [français](pole-position-3d/LISEZMOI.md) · [English](pole-position-3d/README.md) |
| **Star Hawk&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.1 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger sh3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/star-hawk-v0.9.1) | <sub><i>en cours</i></sub> | [français](star-hawk-3d/LISEZMOI.md) · [English](star-hawk-3d/README.md) |
| **Star Ship&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.3 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger ss3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/star-ship-v0.9.3) | <sub><i>en cours</i></sub> | [français](star-ship-3d/LISEZMOI.md) · [English](star-ship-3d/README.md) |
| **Stevedore&nbsp;(in&nbsp;color)** (Graham Toal, 2020) | 0.9 | Vectrex (homebrew moderne) | <sub>NB<br>en<br>couleur</sub> | [**Télécharger stcolor.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/stevedore-color-v0.9.0) | <sub><i>en cours</i></sub> | [français](stevedore-color/LISEZMOI.md) · [English](stevedore-color/README.md) |
| **Web Wars&nbsp;(in&nbsp;3D)/Web Warp&nbsp;(in&nbsp;3D)** (GCE, 1983) | 0.9.2 | Vectrex (classique) | <sub>NB&nbsp;/&nbsp;pseudo&nbsp;3D<br>en<br>couleur&nbsp;/&nbsp;vraie&nbsp;3D</sub> | [**Télécharger ww3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/web-warp-v0.9.2) | <sub><i>en cours</i></sub> | [français](web-warp-3d/LISEZMOI.md) · [English](web-warp-3d/README.md) |

Les fichiers prêts à l'emploi ne figurent **pas** parmi les sources de cette
page : ils se trouvent dans le zip joint à la **Release** de chaque jeu (lien du
tableau, puis *Assets*). Pour jouer, il vous faut aussi votre propre copie de la
cartouche.

D'autres jeux suivront.

## Matériel nécessaire

- Un **Vectrex** équipé du **3D Imager** (GCE), muni du disque de couleurs de
  *Narrow Escape*, le seul que ces programmes savent piloter.
- Un **PiTrex** avec un **Raspberry Pi Zero 2 W** et la carte SD de Malban.
- **La ROM de chaque cartouche**, tirée de votre propre exemplaire. Aucune ROM de
  jeu n'est fournie ici, et il n'y en aura jamais.

La page de chaque jeu détaille son installation, ses commandes et ses réglages.
Sur le PiTrex, chaque jeu prend la place de **GS BASIC**, ou d'un autre outil du
même groupe du menu comme **VTERM** : aucun jeu d'un autre auteur n'est remplacé.
Tous les téléchargements sont réunis sur la
[page Releases](https://github.com/JVince13/vectrex-3D/releases).

## Droits et avertissement

Ces projets de passionné sont gratuits et non commerciaux. Ils n'ont **aucun
lien** avec GCE, Milton Bradley, Namco, Paramount ni aucun autre détenteur de
droits sur le Vectrex ou ses jeux. Les jeux et la ROM système du Vectrex
appartiennent à leurs ayants droit : **ne les partagez jamais ici.** Le code est
sous licence **GNU GPL version 3 ou ultérieure** ([LICENSE](LICENSE)).

Tout est fourni **« en l'état », sans aucune garantie**. Les programmes peuvent
encore contenir des bogues : **vous les utilisez à vos risques et périls**, et
l'auteur décline toute responsabilité en cas de dommage à votre matériel ou à vos
données. Voir l'*Avertissement* de chaque jeu et les articles 15 et 16 de la
[licence GNU GPL](LICENSE).

## Crédits

- **Jerome V. (J.Vince)** : l'idée, la direction artistique, les essais sur la
  console et l'ensemble des choix.
- **Malban** : le SDK « bare metal » du PiTrex, la routine d'affichage des textes,
  l'émulateur dont la ROM système est utilisée, et de nombreux exemples.
- **Graham Toal** et **Kevin Koster** (**OmberTech**) : le PiTrex, de l'idée à la
  carte.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex sur lequel reposent ces
  programmes.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui a permis de comprendre
  comment piloter la roue du 3D Imager.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et les
  jeux.
- **Graham Toal** : *Stevedore*, dont la version en couleurs est publiée avec son
  accord.
- **Madtronix** : la renaissance du 3D Imager.
- Les auteurs des bibliothèques utilisées par le SDK de Malban, et le projet xPack (compilateur ARM).
- **James Watt** et **Jon Day** : leurs expérimentations avec le 3D Imager.
- Toute la communauté Vectrex, qui fait vivre cette machine.

La page de chaque jeu donne ses propres crédits.
