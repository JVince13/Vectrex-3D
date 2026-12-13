# Star Trek 3D/Star Ship 3D

**Relief stéréoscopique et couleurs pour le Vectrex, à partir de la cartouche d'origine, non modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni tel quel, sans garantie (voir [Avertissement](#avertissement))

## Ce que c'est

*Star Ship* (GCE, 1982) est un jeu de combat spatial Vectrex en noir et blanc,
vu depuis le cockpit. Le même jeu a aussi été vendu sous le nom de *Star Trek:
The Motion Picture* : ce programme joue l'une ou l'autre cartouche (voir
ci-dessous). Ce programme joue **votre propre copie de la cartouche,
sans en modifier un seul octet**, dans un Vectrex émulé sur un PiTrex, et
redessine tout ce qu'elle affiche à travers le casque du **3D Imager** (avec sa
roue de couleurs de *Narrow Escape*) : **en relief**, avec une image différente
pour chaque œil, et **en couleurs**, y compris les couleurs mélangées (jaune,
magenta, cyan, bleu ciel, blanc).

Le jeu lui-même ne change pas : mêmes secteurs, même vitesse, mêmes commandes,
même son. Seule l'image est nouvelle.

## Ce qu'il faut

- **Un Vectrex** avec le **3D Imager** (le casque GCE d'origine) sur la prise de
  manette 2, et une manette sur la prise 1. Sa **roue de couleurs est celle de
  *Narrow Escape*** : filtres bleu, vert et rouge qui tournent devant l'écran.
  C'est la seule roue que ce programme pilote.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban (celle du menu PiTrex, dossier `piZero2/`).
- **Votre propre image de la cartouche**, dans l'une des trois versions que
  le programme connaît (4096 octets chacune). Elle n'est **pas fournie** :
  vous devez posséder le jeu.

  | version | titre affiché par la console | CRC32 |
  |---|---|---|
  | *Star Trek: The Motion Picture* (l'image habituelle) | STAR TREK - THE GAME | `3768D8C3` |
  | *Star Trek: The Motion Picture* (l'autre image, « [a1] ») | STAR TREK | `563F846B` |
  | *Star Ship* | STAR SHIP | `7967A8CB` |

  L'image habituelle de *Star Trek* est une autre version du programme (le
  même jeu, son code déplacé) : elle a sa propre table d'adresses dans le
  portage. L'image « [a1] » est le programme de *Star Ship* sous un autre
  titre. Les autres images qu'on trouve sous ce nom (une image abîmée par un
  transfert en mode texte, un mauvais dump, une version modifiée pour une
  autre manette) ne sont pas acceptées.
- La ROM système du Vectrex est lue dans l'émulateur de Malban déjà présent sur
  la carte SD ; rien d'autre à ajouter.

## Installation

Téléchargez `STARTREK3D_STARSHIP3D_PiTrex_v0.9.0.zip` sur la page
[Releases](https://github.com/JVince13/vectrex-3D/releases) (il contient
`ss3d.img`), puis :

1. Copiez votre image dans le dossier **`vectrex`** de la carte SD. Le nom
   importe peu (par exemple `starship.bin` ou `startrek.bin`, en `.bin` ou
   `.vec`) : le programme reconnaît le jeu et sa version à leur contenu. S'il
   y en a plusieurs, il prend **Star Trek** en premier (l'image habituelle,
   puis « [a1] »), puis *Star Ship*. La présentation et la page de titre
   affichent le titre de la cartouche utilisée ; `ss3drom.txt` l'indique.
2. Le menu du PiTrex ne peut pas recevoir de nouvelle entrée : le jeu prend la
   place d'une entrée existante, **GS BASIC** (`gsbasic.img`) par exemple, ou
   tout autre programme du même groupe du menu (l'icône de l'ordinateur) qui
   n'est pas un jeu, comme **VTERM** (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `ss3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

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
4. Calage de la roue : tant qu'il n'y a pas de `ss3d.ini`, le programme reprend
   celui de *Pole Position 3D* (`pp3d.ini`), sinon d'*Hyperchase 3D*
   (`hc3d.ini`) ou de *Fortress of Narzod 3D* (`nz3d.ini`) s'il est sur la carte : même casque, même roue. Sinon,
   utilisez la mire ci-dessous.

Si un message reste à l'écran :

| message | signification |
|---|---|
| `NO ROM` | aucune image de *Star Ship* ni de *Star Trek* trouvée dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban manque dans `piZero2/` (ou mettez la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | une ROM système a été trouvée, mais pas celle attendue |

La dernière ligne, `SEE SS3DROM.TXT`, renvoie au fichier `ss3drom.txt` écrit
sur la carte SD : il liste les fichiers lus et la raison de leur refus.

## Jouer

- La roue prend sa vitesse pendant que la page de titre de la cartouche
  s'affiche ; sa musique démarre une fois la roue stable. Puis la présentation
  (*in 3D… and in color*, signée « 3D BY J.VINCE »), puis la page PLAYER /
  GAME de la cartouche et la partie. N'importe quel bouton passe la
  présentation.
- **En jeu :** les commandes d'origine : joystick pour diriger, **bouton 1**
  pause (*Star Ship* et l'image « [a1] » seulement : l'image habituelle de
  *Star Trek* n'a pas de pause, le bouton 1 n'y fait rien), **bouton 2** amarrage au ravitailleur, **bouton 3** bouclier,
  **bouton 4** lasers.
- **Boutons 1 et 2 ensemble** (appuyez sur les deux, puis relâchez), même avec
  le bouclier ou les lasers : pause et menu de réglage. Un bouton 1 ou 2 seul
  va toujours au jeu (retenu environ un dixième de seconde, le temps de voir si
  l'autre suit). Le bouclier et les lasers ne sont jamais retenus.
- **Les quatre boutons ensemble :** retour au menu du PiTrex.
- **Sans le casque :** au bout de 4 secondes, le jeu normal démarre, en 2D.

### Couleurs

- **Étoiles :** blanches, au fond ; environ un tiers sur un plan légèrement
  avancé.
- **Votre vaisseau :** viseur jaune ; lasers blancs ; écran brisé quand vous
  êtes touché, blanc ; rayon d'amarrage jaune.
- **Jauges d'énergie** (bouclier, tir) : bleues, jaunes dès la moitié, rouges
  dès le quart.
- **Vaisseaux ennemis :** une couleur par forme et par secteur, **tirée au sort
  au début de chaque secteur** parmi rouge, vert, bleu, magenta et cyan. Dans
  un secteur, tous les vaisseaux de même forme ont la même couleur, et les deux
  formes n'ont **jamais de couleur du disque en commun** (rouge / vert,
  rouge / bleu, rouge / cyan, vert / bleu, vert / magenta). Leurs **missiles ont
  toujours la couleur du vaisseau qui les a tirés**.
- **Vaisseau ravitailleur :** vert ; sa porte qui se déplace et les rayons du
  ravitaillement, jaunes.
- **Trou noir** (les carrés concentriques qui mènent au vaisseau amiral) :
  bleu ciel, à plat sur un seul plan, comme en 2D.
- **Vaisseau amiral ennemi :** sa base prend une couleur franche **tirée au
  sort** (rouge, bleu, magenta ou cyan), qu'il **garde tant qu'il n'a pas été
  abattu** dans la partie en cours ; le suivant prend une autre couleur ; ses trois triangles isocèles (un central, un sur
  chaque aile) restent blancs ; son réacteur arrière (le cercle et les lignes
  en étoile qui tournent) reste jaune. **Ses mines** : chacune d'une couleur
  franche tirée au sort (rouge, vert, bleu, jaune, magenta, cyan ou blanc).
- Une explosion garde la couleur de ce qui explose.
- **Textes :** score en vert ; vaisseaux restants en bleu ; READY CAPTAIN,
  SECTOR, REPLAY et PAUSE imprimés comme la console, en **bleu ciel** : ils
  sont ainsi imprimés dans le secteur bleu et dans le vert, deux fois par tour
  au lieu d'une (en bleu seul, ils paraissaient éteints), la roue tenue à 22 tours par seconde pendant qu'ils
  sont seuls à l'écran ; sur la page PLAYER / GAME, les mots en bleu et les chiffres
  en vert.

### Le menu de réglage

```
              -  3D 8  +
                CONV 0
```

| commande | réglage |
|---|---|
| joystick **gauche / droite** | **relief**, de 0 à 10 |
| joystick **haut / bas** | **convergence**, de −5 à +5 |
| **bouton 3** | la **mire** (calage des couleurs) |
| **bouton 2** | écrit le journal `ss3dlog.txt` (les dernières secondes du calage de la roue), pour signaler un défaut de couleur |
| **bouton 4** | garder et enregistrer les réglages, reprendre |
| **bouton 1** | annuler les changements, reprendre |
| boutons **1 + 2** | rien (le menu reste ouvert) |

L'image en pause montre chaque changement aussitôt. Les réglages sont
enregistrés dans `ss3d.ini` sur la carte SD.

## Les réglages de la 3D

### Relief (0 à 10)

L'intensité de l'effet 3D, réglée sur celle de *Fortress of Narzod 3D*.
**0** = pas de relief (seulement les couleurs), **8** = le réglage pour lequel
le jeu a été mis au point, **10** = le plus fort. Le relief vient des zooms du
jeu : un ennemi grossit en approchant, c'est ce qui donne sa profondeur. Il naît
au fond, traverse l'écran à mi-chemin de son approche et en sort quand il vous
fonce dessus. Le **viseur**, sur la vitre du cockpit, est toujours ce qu'il y a
de plus proche ; les **étoiles** sont tout au fond (un tiers un peu plus en
avant).

### Convergence (−5 à +5)

Avance ou recule **toute la scène d'un bloc**, sans changer le relief
lui-même. **0** : comme prévu. **Positif** (joystick en haut) : la scène
s'enfonce **derrière** l'écran, en général le plus reposant. **Négatif**
(joystick en bas) : la scène vient **vers vous**, plus spectaculaire mais plus
fatigant. Le tableau de bord et les messages restent sur la vitre. **Si vos
yeux fatiguent, essayez +2 ou +3.**

### La mire

Les couleurs doivent être tracées exactement pendant que le bon filtre passe
devant l'écran. Sinon, les traits ont des **franges colorées**. La mire permet
de le corriger à l'œil : ouvrez le menu (**boutons 1 + 2**), puis **bouton 3** ;
bouton 3 à nouveau pour en sortir.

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

1. **Fermez l'œil gauche.** L'œil droit lit `R x.x (CLOSE L)`. Bougez le
   joystick **haut / bas** jusqu'à ce que chaque barre soit **d'une seule
   couleur pure**, sans frange d'une autre couleur sur ses bords et sans barre
   manquante.
2. **Fermez l'œil droit.** L'œil gauche lit `L x.x (CLOSE R)`. Même chose avec
   le joystick **gauche / droite**.
3. Restez **au milieu** de la plage où toutes les barres sont pures. **Bouton
   4** enregistre, **bouton 1** annule.

En général, on le fait une fois. Recommencez si les couleurs bavent.

## Crédits

- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs, relief,
  présentation), le code, tous les essais sur la console, toutes les décisions.
- **Malban** : le SDK bare-metal du PiTrex, la routine des textes, l'émulateur
  dont la ROM système est reprise, et de nombreux exemples.
- **OmberTech** : le matériel PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex au cœur de ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui explique comment la
  roue du 3D Imager est pilotée.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et
  *Star Ship*.
- **Madtronix** : pour avoir fait revivre le 3D Imager.
- Les auteurs des bibliothèques incluses dans le SDK de Malban, et le projet
  xPack (compilateur ARM).
- Les autres projets 3D PiTrex du même auteur (*Pole Position 3D*,
  *Hyperchase 3D*, *Fortress of Narzod 3D*), d'où viennent le
  pilote de la roue, la présentation, le menu de réglage et la signature.
- Toute la communauté Vectrex qui fait vivre cette machine.

## Droits

Un projet de fan gratuit et non commercial, **sans lien** avec GCE, Milton
Bradley, Paramount ni aucun ayant droit du Vectrex ou de ses jeux. Il ne contient **ni la
ROM du jeu ni celle de la console** ; les textes de la page de titre sont lus
dans votre propre ROM. *Star Ship*, *Star Trek: The Motion Picture* et la ROM système du Vectrex appartiennent
à leurs ayants droit : **ne les partagez jamais ici.**

Code : Copyright © 2026 Jerome V. (J.Vince), **GNU GPL version 3 ou
ultérieure** ([LICENSE](../LICENSE)). Le cœur de l'émulateur vient de *vecx*
(GPL v3). Pour compiler le programme vous-même :
[docs/BUILDING.md](docs/BUILDING.md).

## Avertissement

Ce programme est fourni **« tel quel », sans aucune garantie**, expresse ou
implicite, notamment de qualité marchande, d'adéquation à un usage particulier
ou d'absence de contrefaçon. Il peut encore contenir des défauts. **Vous
l'utilisez à vos risques et périls.** En aucun cas l'auteur ou les
contributeurs ne pourront être tenus responsables d'une réclamation, d'un
dommage ou d'une autre responsabilité, y compris d'un dommage à votre console,
votre 3D Imager, votre PiTrex, votre carte SD ou ses données, découlant de
l'utilisation de ce programme ou de l'impossibilité de l'utiliser. Voir les
articles 15 et 16 de la [GNU GPL](../LICENSE).
