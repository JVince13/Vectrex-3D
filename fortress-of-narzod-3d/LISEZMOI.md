# Fortress of Narzod 3D

**La 3D stéréoscopique et la couleur sur Vectrex, à partir de la cartouche d'origine, non modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9.3 · gratuit, non commercial · GPL v3 · fourni en l'état, sans garantie (voir [Avertissement](#avertissement))

## Ce que c'est

*Fortress of Narzod* (GCE, 1982) est un jeu Vectrex plat, en noir et blanc. Ce
programme fait tourner **votre propre copie de la cartouche, sans en modifier
un seul octet**, dans un Vectrex émulé sur un PiTrex, et redessine tout ce
qu'elle affiche à travers le casque **3D Imager** (avec sa roue de couleurs de *Narrow Escape*) : **en relief**, avec une
image différente pour chaque œil, et **en couleurs**, pas seulement le bleu,
le vert et le rouge de la roue, mais aussi les couleurs obtenues en les
mélangeant (bleu ciel, jaune, violet…).

Le jeu lui-même ne change pas : mêmes niveaux, mêmes commandes, même son.

## Ce qu'il faut

- **Un Vectrex** avec le **3D Imager** (le casque GCE d'origine) sur la prise
  manette 2, et un joystick sur la prise 1. Sa **roue de couleurs est celle de
  *Narrow Escape***, le jeu pour lequel le 3D Imager a été conçu : des filtres
  bleu, vert et rouge qui tournent devant l'écran. C'est la seule roue que ce
  programme pilote.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban (celle du menu du PiTrex, dossier `piZero2/`).
- **Votre propre image de la cartouche *Fortress of Narzod*.** Elle n'est **pas
  fournie** : vous devez posséder le jeu.
- La ROM système du Vectrex est lue dans l'émulateur de Malban, déjà présent sur
  la carte SD ; rien d'autre à ajouter.

## Installation

Téléchargez `NARZOD3D_PiTrex_v0.9.2.zip` sur la
[page Releases](https://github.com/JVince13/vectrex-3D/releases) (il contient
`nz3d.img`), puis :

1. Copiez votre image de *Fortress of Narzod* dans le dossier **`vectrex`** de
   la carte SD. Le nom du fichier n'a pas d'importance (par exemple
   `narzod.bin`).
2. Le menu du PiTrex ne peut pas recevoir de nouvelle entrée : le jeu prend la
   place d'une entrée existante, **GS BASIC** (`gsbasic.img`) par exemple, ou
   tout autre programme du même groupe du menu (l'icône de l'ordinateur) qui
   n'est pas un jeu, comme **VTERM** (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `nz3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   Pour une autre entrée, faites de même avec son nom de fichier. Pour revenir
   en arrière, remettez l'ancien fichier. Rien d'autre n'est touché sur la
   carte.

   Pourquoi ces entrées ? Le menu du PiTrex ne lance un programme que sous le
   nom de fichier d'une de ses entrées, et on ne peut pas en ajouter : le jeu
   doit donc en emprunter une. GS BASIC et VTERM sont des outils, pas des
   jeux : les jeux du menu sont l'œuvre de leurs auteurs et on n'y touche pas.
   Pour garder plusieurs jeux 3D sur la carte, gardez chaque `.img` sous son
   propre nom dans `piZero2/` et copiez celui que vous voulez jouer à la place
   de l'entrée empruntée (les réglages de chaque jeu restent dans son propre
   `.ini`). L'intitulé du menu ne change pas : il affiche toujours
   « GS BASIC » (ou le nom de l'entrée empruntée).
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou l'entrée empruntée) dans
   son menu.

Si un message reste affiché à la place :

| message | signification |
|---|---|
| `NO NARZOD ROM` | aucune image de *Fortress of Narzod* dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban manque dans `piZero2/` (ou mettez la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | une ROM système a été trouvée, mais pas celle attendue |

La dernière ligne, `SEE NZ3DROM.TXT`, renvoie au fichier `nz3drom.txt` écrit
sur la carte SD : il liste les fichiers lus et la raison d'un refus (en
anglais).

## Jouer

- La roue démarre, le titre et sa musique apparaissent, puis la présentation
  (*in 3D… and in color*), puis la page **PLAYER / GAME** : appuyez sur le
  **bouton 4** pour commencer. N'importe quel bouton passe la présentation.
- **Dans le jeu :** les commandes de l'original (joystick, **bouton 4** pour
  tirer).
- **Bouton 2 seul** (appuyer puis relâcher) : pause et menu des réglages. Le
  réglage des couleurs (la mire) s'y trouve aussi, avec le bouton 3.
- **Les quatre boutons ensemble :** retour au menu du PiTrex.
- **Sans le casque :** au bout de 4 secondes, le jeu normal démarre, en 2D.

### Le menu des réglages

```
              -  3D 8  +
                CONV 0
```

| commande | réglage |
|---|---|
| joystick **gauche / droite** | **relief**, de 0 à 10 |
| joystick **haut / bas** | **convergence**, de −5 à +5 |
| **bouton 3** | la **mire** (calage des couleurs) |
| **bouton 4** | garder et enregistrer les réglages, reprendre |
| **bouton 1** | annuler les changements, reprendre |
| boutons **1 + 2** | rien (le menu reste ouvert) |

L'image en pause montre chaque changement tout de suite. Les réglages sont
enregistrés dans `nz3d.ini` sur la carte SD.

## Les réglages de la 3D

### Le relief (0 à 10)

La force de l'effet 3D. **0** = pas de relief (la couleur seulement), **8** =
le réglage pour lequel le jeu a été mis au point, **10** = le plus fort.
Baissez-le si vos yeux fatiguent ou si vous voyez double ; montez-le pour une
image plus spectaculaire.

Ce qui est en bas de l'écran (votre vaisseau) sort vers vous ; ce qui est en
haut (les montagnes) s'enfonce dans l'écran.

### La convergence (−5 à +5)

Rapproche ou éloigne **toute la scène d'un bloc**, sans changer le relief
lui-même (les distances entre les objets restent les mêmes).

- **0** : comme prévu. Le milieu de l'écran est au niveau de la vitre.
- **Positif** (joystick en haut) : la scène passe **derrière** l'écran, comme
  vue par une fenêtre. En général le plus confortable, et il y a moins
  d'images doubles sur votre vaisseau.
- **Négatif** (joystick en bas) : la scène vient **vers vous**. Plus
  spectaculaire, mais plus fatigant.

**Pourquoi ?** Les filtres du casque laissent passer un peu de lumière d'un œil
à l'autre, ce qui donne de légères images doubles. Elles sont les plus fortes
sur ce qui est loin devant ou loin derrière l'écran, et disparaissent sur ce
qui est au niveau de la vitre. La convergence permet de choisir ce qui est à ce
niveau : l'action que vous regardez. **Si vos yeux fatiguent, essayez +2 ou
+3.**

### La mire

Les couleurs doivent être tracées exactement pendant que le bon filtre passe
devant l'écran. Sinon, les lignes ont des **liserés de couleur** (du bleu sur
les murs verts, des points verts dans les tirs rouges). La mire permet de le
corriger à l'œil : ouvrez le menu (**bouton 2**), puis **bouton 3** ; de
nouveau le bouton 3 pour sortir.

Chaque œil voit **trois groupes de 2 x 3 barres** : pour chacune de ses
couleurs (bleu, vert, rouge), un groupe de trois barres tout au **début** de la
couleur et un groupe de trois tout à sa **fin**, côte à côte.

**Pourquoi plus de barres qu'avant :** les barres étaient dessinées au milieu
de leur couleur, où la marge est large : elles restaient pures même avec un
calage nettement faux, et la mire ne pouvait pas montrer une petite erreur.
Dessinées tout au bord de leur couleur, la moindre erreur se voit aussitôt :
une trace de la couleur d'avant sur le premier groupe, de la couleur d'après
sur le second. C'est aussi pourquoi elles changent de couleur dès que vous
bougez la tête vers le haut ou le bas : le bord entre deux filtres traverse
l'écran progressivement. Réglez la tête dans votre position de jeu
habituelle ; dans le jeu, aucun trait n'est dessiné aussi près des bords, et
bouger la tête n'y change pas les couleurs.

La mire tourne maintenant **à la vitesse de la roue pendant le jeu** : le
calage est un angle de la roue, mais les retards qu'il compense sont des
durées, et un réglage trouvé à une autre vitesse ne convenait pas au jeu.

1. **Fermez l'œil gauche.** L'œil droit lit `R x.x (CLOSE L)`. Poussez le
   joystick **en haut / en bas** jusqu'à ce que chaque barre soit **d'une seule
   couleur pure**, sans liseré d'une autre couleur sur ses bords et sans barre
   manquante.
2. **Fermez l'œil droit.** L'œil gauche lit `L x.x (CLOSE R)`. Même chose avec
   le joystick **à gauche / à droite**.
3. Restez **au milieu** de la plage où toutes les barres sont pures. **Bouton
   4** enregistre, **bouton 1** annule.

On ne le fait en général qu'une fois. Recommencez si les couleurs bavent.

## Signaler un problème

Appuyez sur le **bouton 1 avant le début de la partie** (pendant la musique du
titre ou la présentation). Une cinquantaine de secondes après le début de la
partie, le programme écrit `nz3dlog.txt` sur la carte SD (l'image s'arrête un
instant). Joignez ce fichier à votre signalement, dans les *Issues* de cette
page. Sans bouton 1, rien n'est écrit.

## Crédits

- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs, relief,
  présentation), tous les essais sur la console, chaque décision.
- **Malban** : le SDK bare-metal du PiTrex, la routine des textes, l'émulateur
  dont la ROM système est utilisée, et de nombreux exemples.
- **OmberTech** : le matériel du PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex au cœur de ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui explique comment la
  roue du 3D Imager est pilotée.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et
  *Fortress of Narzod*.
- **Madtronix** : pour avoir fait revenir le 3D Imager.
- Les auteurs des bibliothèques incluses dans le SDK de Malban, et le projet
  xPack (compilateur ARM).
- Les précédents projets 3D du même auteur pour le PiTrex (*Star Trek 3D/Star
  Ship 3D*, *Pole Position 3D*), d'où viennent l'animation du logo, la
  convergence et la signature.
- Toute la communauté Vectrex qui fait vivre cette machine.

## Droits

Projet de fan gratuit et non commercial, **sans lien** avec GCE, Milton Bradley
ni aucun détenteur de droits sur le Vectrex ou ses jeux. Il ne contient **ni la
ROM du jeu ni celle de la console**. *Fortress of Narzod* et la ROM système du
Vectrex appartiennent à leurs ayants droit : **ne les partagez jamais ici.**

Code : Copyright © 2026 Jerome V. (J.Vince), **GNU GPL version 3 ou
ultérieure** ([LICENSE](../LICENSE)). Le cœur de l'émulateur vient de *vecx*
(GPL v3). Pour compiler le programme vous-même :
[docs/BUILDING.md](docs/BUILDING.md).

## Avertissement

Ce programme est fourni **« en l'état », sans aucune garantie**, expresse ou
implicite, y compris, sans s'y limiter, les garanties de qualité marchande,
d'adéquation à un usage particulier et d'absence de contrefaçon. Il peut encore
contenir des bogues. **Vous l'utilisez à vos propres risques.** En aucun cas
l'auteur ou les contributeurs ne pourront être tenus responsables d'une
réclamation, d'un dommage ou de toute autre responsabilité, y compris d'un
dommage à votre console, à votre 3D Imager, à votre PiTrex, à votre carte SD ou
à ses données, découlant de l'utilisation de ce programme ou de l'impossibilité
de l'utiliser. Voir les articles 15 et 16 de la [licence GNU GPL](../LICENSE).
