# Vectrex 3D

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

| jeu | état | |
|---|---|---|
| **Fortress of Narzod 3D** (GCE, 1982) | 0.9.0, essayé sur console | [y jouer](fortress-of-narzod-3d/LISEZMOI.md) · [English](fortress-of-narzod-3d/README.md) |

D'autres jeux suivront.

## Ce qu'il faut

- un **Vectrex** avec le **3D Imager** (GCE) ; sa roue de couleurs est celle de
  *Narrow Escape*, la seule que ces programmes pilotent ;
- un **PiTrex** avec un **Raspberry Pi Zero 2 W** et la carte SD de Malban ;
- **votre propre image de chaque cartouche** : aucune ROM de jeu n'est fournie
  ici, et il n'y en aura jamais.

La page de chaque jeu explique son installation, ses commandes et ses réglages
3D. Les téléchargements sont sur la page **Releases**.

## Droits et avertissement

Projets de fan gratuits et non commerciaux, **sans lien** avec GCE, Milton
Bradley ni aucun détenteur de droits sur le Vectrex ou ses jeux. Les jeux et la
ROM système du Vectrex appartiennent à leurs ayants droit : **ne les partagez
jamais ici.** Code sous licence **GNU GPL version 3 ou ultérieure**
([LICENSE](LICENSE)).

Tout est fourni **« en l'état », sans aucune garantie**. Les programmes peuvent
encore contenir des bogues ; **vous les utilisez à vos propres risques**, et
l'auteur décline toute responsabilité pour tout dommage à votre matériel ou à
vos données. Voir l'*Avertissement* de chaque jeu et les articles 15 et 16 de
la [licence GNU GPL](LICENSE).

Par **Jerome V. (J.Vince)**. Les crédits sont sur la
page de chaque jeu.
