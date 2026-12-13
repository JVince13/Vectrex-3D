# Star Hawk 3D

**Le relief stéréoscopique et la couleur sur Vectrex, à partir de la cartouche d'origine, non modifiée.**

*Read me in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni tel quel, sans garantie (voir [Avertissement](#avertissement))

## Ce que c'est

*Star Hawk* (GCE, 1982) est un jeu de tir Vectrex en noir et blanc et à plat :
vous survolez un canyon et abattez les vaisseaux ennemis avec votre viseur. Ce
programme fait tourner **votre propre copie de la cartouche, sans en changer un
seul octet**, dans un Vectrex émulé sur un PiTrex, et retrace tout ce qu'elle
affiche à travers le casque **3D Imager** (avec la roue de couleurs de *Narrow
Escape*) : **en relief**, avec une image différente pour chaque œil, et **en
couleur**, couleurs mélangées comprises (jaune, cyan, bleu ciel, blanc).

Le jeu lui-même ne change pas : même vitesse, mêmes commandes, même son. Seule
l'image est nouvelle.

## Ce qu'il faut

- **Un Vectrex** avec le **3D Imager** (le casque GCE d'origine) dans le port
  manette 2, et une manette dans le port 1. Sa **roue de couleurs est celle de
  *Narrow Escape*** : des filtres bleu, vert et rouge qui tournent devant
  l'écran. C'est la seule roue que ce programme pilote.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban (celle du menu PiTrex, dossier `piZero2/`).
- **Votre propre image de la cartouche** (4096 octets, CRC32 `4DE1F06B`). Elle
  **n'est pas fournie** : vous devez posséder le jeu.
- La ROM système du Vectrex est lue dans l'émulateur de Malban déjà présent sur
  la carte SD ; rien d'autre à ajouter.

## Installation

Prenez `sh3d.img` dans le zip, puis :

1. Copiez votre image dans le dossier **`vectrex`** de la carte SD. Son nom
   n'a pas d'importance (par exemple `starhawk.bin`, `.bin` ou `.vec`) : le
   programme reconnaît le jeu à son contenu ; `sh3drom.txt` donne le fichier
   utilisé.
2. Le menu du PiTrex n'accepte pas de nouvelle entrée : le jeu prend donc la
   place d'une entrée existante, **GS BASIC** (`gsbasic.img`) par exemple, ou
   de tout autre programme du même groupe du menu (l'icône d'ordinateur) qui
   n'est pas un jeu, comme **VTERM** (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `sh3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   Pour une autre entrée, même chose avec son nom de fichier. Pour revenir en
   arrière, remettez l'ancien fichier. Rien d'autre n'est touché sur la carte.
   Pour garder plusieurs jeux 3D sur la carte, gardez chaque `.img` sous son
   propre nom dans `piZero2/` et copiez celui que vous voulez jouer à la place
   de l'entrée empruntée (les réglages de chaque jeu restent dans son propre
   `.ini`).
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou l'entrée empruntée) dans
   son menu.
4. Calage de la roue : tant qu'il n'y a pas de `sh3d.ini`, le programme reprend
   celui d'un autre jeu 3D présent sur la carte (`ss3d.ini`, `pp3d.ini`,
   `hc3d.ini` ou `nz3d.ini`) : même casque, même roue. Sinon, utilisez la mire
   ci-dessous.

Si un message reste à l'écran :

| message | signification |
|---|---|
| `NO ROM` | aucune image de *Star Hawk* trouvée dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban manque dans `piZero2/` (ou mettez la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | une ROM système a été trouvée, mais pas celle attendue |

La dernière ligne, `SEE SH3DROM.TXT`, renvoie au fichier `sh3drom.txt` écrit
sur la carte SD : il liste les fichiers lus et la raison d'un refus.

## Jouer

- La roue prend sa vitesse pendant que la page de titre de la cartouche
  s'affiche ; sa musique démarre une fois la roue stable. Puis la présentation
  (*in 3D… and in color*, signée « 3D BY J.VINCE »), puis la page PLAYER /
  GAME de la cartouche et le jeu. N'importe quel bouton passe la présentation.
- **Dans le jeu :** les commandes d'origine : joystick pour déplacer le
  viseur, **bouton 4** pour tirer.
- **Boutons 1 et 2 ensemble** (appuyez sur les deux, puis relâchez) : pause et
  menu de réglage.
- **Les quatre boutons ensemble :** retour au menu du PiTrex.
- **Sans le casque :** au bout de 4 secondes, le jeu normal démarre, en 2D.

### Couleurs

- **Paysage** (le canyon et ses crêtes) : jaune.
- **Viseur :** vert (le paysage jaune remplit le secteur rouge de la roue, le
  plus étroit : le viseur en est tenu à l'écart). Il se tient à la profondeur de
  l'espace où volent les vaisseaux ennemis à sa hauteur, au-dessus du
  paysage.
- **Vos tirs :** blancs.
- **Vaisseaux ennemis :** celui qu'on entend à son apparition (il descend du
  haut, au milieu) est **rouge**, toujours. Les autres sont bleus ou cyan (bleu ciel si un troisième
  vient en plus du rouge, ce qui est rare), jamais rouges, et **jamais
  deux vaisseaux de la même couleur à l'écran en même temps**. Chaque vaisseau prend sa couleur quand il apparaît, tirée au sort
  parmi celles qu'aucun autre vaisseau à l'écran n'a. Une explosion garde la
  couleur du vaisseau.
- **Textes :** score et temps restant en bleu ; END en bleu et vert mélangés (cyan) ; sur la
  page PLAYER / GAME, les mots en bleu et les chiffres en vert.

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
| **bouton 2** | écrit le journal `sh3dlog.txt` (les dernières secondes du calage de la roue), pour signaler un défaut de couleur |
| **bouton 4** | garder et enregistrer les réglages, reprendre |
| **bouton 1** | annuler les changements, reprendre |
| boutons **1 + 2** | rien (le menu reste ouvert) |

L'image en pause montre chaque changement aussitôt. Les réglages sont
enregistrés dans `sh3d.ini` sur la carte SD.

## Les réglages de la 3D

### Relief (0 à 10)

L'intensité de l'effet 3D. **0** = pas de relief (seulement les couleurs),
**8** = le réglage pour lequel le jeu a été mis au point, **10** = le plus
fort. **Ce qui est en bas de l'écran est plus proche que ce qui est en haut** :
le bas du paysage sort de l'écran, son haut s'enfonce un peu plus loin
derrière. **Les vaisseaux ennemis sont toujours au-dessus du paysage** (devant
le paysage qu'ils survolent), et **le zoom du jeu les avance encore** : plus un
vaisseau est dessiné grand, plus il vient près ; cette part augmente elle aussi
avec le relief. Le **viseur** se tient toujours à la profondeur de
l'espace où volent les vaisseaux ennemis à sa hauteur : au-dessus du paysage,
sur les trajectoires habituelles des vaisseaux (plus bas, plus près) ; vos
tirs partent des coins du bas, les plus proches, jusqu'à la profondeur du
viseur.

### Convergence (−5 à +5)

Avance ou recule **toute la scène d'un bloc**, sans changer le relief
lui-même. **0** : comme prévu. **Positif** (joystick en haut) : la scène
s'enfonce **derrière** l'écran, en général le plus reposant. **Négatif**
(joystick en bas) : la scène vient **vers vous**, plus spectaculaire mais plus
fatigant. Les textes restent sur la vitre. **Si vos
yeux fatiguent, essayez +2 ou +3.**

### La mire

Les couleurs doivent être tracées exactement pendant que le bon filtre passe
devant l'écran. Sinon, les traits ont des **franges colorées**. La mire permet
de le corriger à l'œil : ouvrez le menu (**boutons 1 + 2**), puis **bouton 3** ;
bouton 3 à nouveau pour en sortir.

Chaque œil voit **ses barres bleues, vertes et rouges aux bords mêmes de leur
couleur** (un groupe de trois au début de la couleur, à gauche de sa place ; une
barre à sa fin, à droite) : la moindre erreur de calage se voit aussitôt, en
trace de la couleur d'avant sur le groupe de gauche ou de la couleur d'après
sur la barre de droite.

1. **Fermez l'œil gauche.** L'œil droit lit `R x.x (CLOSE L)`. Bougez le
   joystick **haut / bas** jusqu'à ce que chaque barre soit **d'une seule
   couleur pure**, sans frange d'une autre couleur sur ses bords et sans barre
   manquante.
2. **Fermez l'œil droit.** L'œil gauche lit `L x.x (CLOSE R)`. Même chose avec
   le joystick **gauche / droite**.
3. Restez **au milieu** de la plage où les trois barres sont pures. **Bouton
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
  *Star Hawk*.
- **Madtronix** : pour avoir fait revivre le 3D Imager.
- Les auteurs des bibliothèques incluses dans le SDK de Malban, et le projet
  xPack (compilateur ARM).
- Les autres projets 3D PiTrex du même auteur (*Star Trek 3D/Star Ship 3D*,
  *Pole Position 3D*, *Hyperchase 3D*, *Fortress of Narzod 3D*), d'où viennent
  le pilote de la roue, la présentation, le menu de réglage et la signature.
- Toute la communauté Vectrex qui fait vivre cette machine.

## Droits

Un projet de fan gratuit et non commercial, **sans lien** avec GCE, Milton
Bradley ni aucun ayant droit du Vectrex ou de ses jeux. Il ne contient **ni la
ROM du jeu ni celle de la console** ; les textes de la page de titre sont lus
dans votre propre ROM. *Star Hawk* et la ROM système du Vectrex appartiennent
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
