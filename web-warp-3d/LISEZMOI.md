# Web Wars 3D/Web Warp 3D

**Relief stéréoscopique et couleurs pour le Vectrex, à partir de la cartouche d'origine, non modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni tel quel, sans garantie (voir [Avertissement](#avertissement))

## Ce que c'est

*Web Warp* (GCE, 1983) est un jeu Vectrex en noir et blanc, à plat : le Roi
Faucon court sur le bord d'une toile d'araignée, attrape les créatures qui
sortent de son centre et les ramène dans la salle des trophées. Ce programme
joue **votre propre copie de la cartouche, sans en modifier un seul octet**,
dans un Vectrex émulé sur un PiTrex, et redessine tout ce qu'elle affiche à
travers le casque du **3D Imager** (avec sa roue de couleurs de *Narrow
Escape*) : **en relief**, avec une image différente pour chaque œil, et **en
couleurs**.

Le jeu lui-même ne change pas : mêmes vagues, même vitesse, mêmes commandes,
même son. Seule l'image est nouvelle.

## Ce qu'il faut

- **Un Vectrex** avec le **3D Imager** (le casque GCE d'origine) sur la prise de
  manette 2, et une manette sur la prise 1. Sa **roue de couleurs est celle de
  *Narrow Escape*** : filtres bleu, vert et rouge qui tournent devant l'écran.
  C'est la seule roue que ce programme pilote.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban (celle du menu PiTrex, dossier `piZero2/`).
- **Votre propre image de la cartouche**, vendue sous deux noms : ***Web
  Wars*** (8192 octets, CRC32 `2EE20103`) ou ***Web Warp*** (CRC32
  `521107C3`). Les deux images ne diffèrent que d'un octet, la dernière lettre
  du titre : même jeu, même 3D. Elle n'est **pas fournie** : vous devez
  posséder le jeu. Si les deux sont sur la carte, *Web Wars* est pris.
- La ROM système du Vectrex est lue dans l'émulateur de Malban déjà présent sur
  la carte SD ; rien d'autre à ajouter.

## Installation

Téléchargez `WEBWARP3D_PiTrex_v0.9.0.zip` sur la page
[Releases](https://github.com/JVince13/vectrex-3D/releases) (il contient
`ww3d.img`), puis :

1. Copiez votre image de *Web Wars* ou de *Web Warp* dans le dossier
   **`vectrex`** de la carte SD. Le nom importe peu (par exemple `webwars.bin`,
   en `.bin` ou `.vec`) : le programme reconnaît le jeu à son contenu. La page
   de titre affiche le titre lu dans votre cartouche ; `ww3drom.txt` indique
   laquelle a été prise.
2. Le menu du PiTrex ne peut pas recevoir de nouvelle entrée : le jeu prend la
   place d'une entrée existante, **GS BASIC** (`gsbasic.img`) par exemple, ou
   tout autre programme du même groupe du menu (l'icône de l'ordinateur) qui
   n'est pas un jeu, comme **VTERM** (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `ww3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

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
4. Calage de la roue : tant qu'il n'y a pas de `ww3d.ini`, le programme reprend
   le calage d'*Hyperchase 3D* (`hc3d.ini`), sinon de *Pole Position 3D*
   (`pp3d.ini`), sinon de *Fortress of Narzod 3D* (`nz3d.ini`) s'il y en a un
   sur la carte : même casque, même roue. Sinon, utilisez la mire ci-dessous.

Si un message reste à l'écran à la place :

| message | signification |
|---|---|
| `NO ROM` | aucune image de *Web Wars* ni de *Web Warp* trouvée dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban manque dans `piZero2/` (ou mettez la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | une ROM système a été trouvée, mais pas celle attendue |

La dernière ligne, `SEE WW3DROM.TXT`, renvoie au fichier `ww3drom.txt` écrit
sur la carte SD : il liste les fichiers lus et la raison de leur refus.

## Jouer

- La roue se lance pendant que la page de titre de la cartouche s'affiche
  (WEB WARP et sa ligne de copyright, lus dans votre cartouche) ; sa musique
  démarre quand la roue est stable. Puis la présentation : *in 3D* (le logo
  vient vers vous, sa face arrière naît au centre et vient à sa place, un
  liseré rouge fait le tour du 3 et du D) et *AND IN COLOR* (les lettres
  tournent, avec un reflet et une étincelle).
- N'importe quel bouton passe la présentation.
- **La page COLORS**, une fois les 20 créatures livrées dans une même partie
  (voir [Couleurs](#couleurs)) : après la présentation, le numéro de la
  combinaison de couleurs et un aperçu : la toile du jeu en miniature, le faucon et un
  drone ennemi, le faucon et le drone tels que le jeu les dessine (lus dans
  votre cartouche). Joystick **haut / bas** pour changer, **bouton 4** pour lancer la
  partie. Elle montre la dernière combinaison choisie. Une fois le choix
  ouvert, tout bouton (le 4 aussi) qui passe la présentation mène à la page
  COLORS, où le bouton 4 lance aussitôt la partie ; et à la fin d'une partie,
  après le titre, la page COLORS vient tout de suite, sans la présentation.
  La page COLORS vient avant la page PLAYER du jeu.
- **En jeu :** les commandes d'origine.
- **Boutons 1 et 2 ensemble** (appuyez sur les deux, puis relâchez) : pause et
  menu de réglage. Un bouton 1 ou 2 appuyé seul va toujours au jeu (retenu un
  dixième de seconde environ, le temps de voir si l'autre suit).
- **Les quatre boutons ensemble :** retour au menu du PiTrex.
- **Sans casque :** au bout de 4 secondes, le jeu normal démarre, en 2D.

### Couleurs

| | combinaison 1 (au départ) |
|---|---|
| la toile | bleue |
| le faucon, les créatures, la porte | verts |
| les ennemis | rouges |

Les tirs ont la couleur de celui qui tire ; une explosion, celle de ce qui
explose. Les textes du haut (score, faucons restants) ont la couleur des
ennemis, SPEED celle du faucon ; la page PLAYER, END et GAME OVER sont en bleu.

**Six combinaisons** (toile, faucon, ennemis) :

| | toile | faucon | ennemis |
|---|---|---|---|
| 1 | bleu | vert | rouge |
| 2 | vert | rouge | bleu |
| 3 | rouge | bleu | vert |
| 4 | bleu | rouge | vert |
| 5 | vert | bleu | rouge |
| 6 | rouge | vert | bleu |

Les couleurs ne changent jamais d'elles-mêmes. **Livrez les 20 créatures dans
une même partie** et le choix s'ouvre, définitivement : 3 secondes après
l'apparition du 20ᵉ trophée dans la salle des trophées, il est écrit dans
`ww3d.ini` (l'image s'éteint un dixième de seconde environ, le jeu y est de
toute façon en pause) ; il est donc gardé même si vous éteignez avant la fin
de la partie. En sortant de la salle des trophées, le jeu se met en pause sur
la page COLORS : choisissez, puis le **bouton 4** reprend la partie là où elle
était, dans les nouvelles couleurs. La page COLORS vient ensuite aussi avant
chaque partie suivante. La 20ᵉ créature compte une fois passée la porte de la
salle des trophées, quand la salle montre les 20 trophées. Une fois ouvert,
le choix l'est définitivement, pour toutes les parties suivantes, seul ou à
deux, quel que soit le joueur qui l'a ouvert. Dans
une partie à deux, chaque joueur doit livrer ses propres 20 créatures (celles
des deux joueurs ne s'additionnent pas) ; les réglages (couleurs, relief,
convergence, calage de la roue) sont les mêmes pour les deux joueurs.

Pour refermer le choix (pour le retenter), mettez `0` sur la 5ᵉ ligne de
`ww3d.ini` (`20` à cet endroit veut dire ouvert) ; le nombre de créatures
demandé ne se règle pas.

**La salle des trophées :** 20 trophées en 20 couleurs franches (les trois
couleurs de base et 17 mélanges de deux d'entre elles, tout autour du cercle
des couleurs : ni blanc ni pastel), à pleine intensité. Chaque trophée garde sa
couleur pendant toute la partie ; d'une partie à l'autre elles sont tirées à
nouveau au hasard parmi 256 salles calculées à l'avance : les mélanges près du
centre de l'écran, les trois couleurs de base dans les coins les plus
éloignés, des voisins toujours de teintes éloignées, et chaque couleur de la
roue chargée selon le temps qu'elle a à chaque tour. L'arrivée est un tunnel
aux couleurs de l'arc-en-ciel. « TROPHY ROOM » s'affiche en bleu pendant les 3
premières secondes, puis laisse son temps aux trophées.

### Le menu de réglage

```
              CONV 0
            -  3D 8  +
            ▮▮▮▮▮▮▮▮▯▯
```

| commande | réglage |
|---|---|
| joystick **gauche / droite** | **relief**, de 0 à 10 |
| joystick **haut / bas** | **convergence**, de −5 à +5 |
| **bouton 3** | la **mire** (calage des couleurs) |
| **bouton 2** | écrit le journal `ww3dlog.txt` (les 55 dernières secondes du calage de la roue), pour signaler un défaut de couleur |
| **bouton 4** | garde et enregistre les réglages, reprend la partie |
| **bouton 1** | annule les changements, reprend la partie |
| boutons **1 + 2** | rien (le menu reste ouvert) |

L'image en pause montre chaque changement aussitôt. Les réglages sont
enregistrés dans `ww3d.ini` sur la carte SD.

## Les réglages 3D

### Relief (0 à 10)

La force de l'effet 3D. **0** = pas de relief (les couleurs seules), **8** = le
réglage par défaut, **10** = le plus fort. Toute
l'image forme un seul cône : le centre de la toile est le plus loin, derrière
l'écran, et le bord vient vers vous, de la même façon dans toutes les
directions ; le faucon, les créatures et les ennemis sont à la profondeur de la
partie de toile qu'ils couvrent. Baissez-le si vos yeux fatiguent ou si vous
voyez double.

### Convergence (−5 à +5)

Avance ou recule **toute la scène**, sans changer le relief lui-même. **0** :
comme prévu. **Positive** (joystick vers le haut) : la scène passe **derrière**
l'écran, en général le plus reposant. **Négative** (joystick vers le bas) : la
scène vient **vers vous**, plus spectaculaire mais plus fatigant. Les textes et
la salle des trophées restent sur la vitre. **Si vos yeux fatiguent, essayez
+2 ou +3.**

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

1. **Fermez l'œil gauche.** L'œil droit lit `R x.x (CLOSE L)`. Poussez le
   joystick **en haut / en bas** jusqu'à ce que chaque barre soit **d'une seule
   couleur pure**, sans frange d'une autre couleur sur ses bords et sans barre
   manquante.
2. **Fermez l'œil droit.** L'œil gauche lit `L x.x (CLOSE R)`. Même chose avec
   le joystick **gauche / droite**.
3. Restez **au milieu** de la plage où toutes les barres sont pures. **Bouton
   4** enregistre, **bouton 1** annule.

En général, on le fait une fois. Recommencez si les couleurs bavent.

## Crédits

- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs, relief,
  présentation, salle des trophées, page COLORS), le code, tous les essais sur
  la console, toutes les décisions.
- **Malban** : le SDK bare-metal du PiTrex, la routine des textes, l'émulateur
  dont la ROM système est utilisée, et de nombreux exemples.
- **OmberTech** : le matériel du PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex au cœur de ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui explique comment est
  pilotée la roue du 3D Imager.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et *Web
  Warp*.
- **Madtronix** : pour avoir fait revivre le 3D Imager.
- Les auteurs des bibliothèques incluses dans le SDK de Malban, et le projet
  xPack (compilateur ARM).
- Les autres projets 3D PiTrex du même auteur (*Fortress of Narzod 3D*,
  *Hyperchase 3D*, *Pole Position 3D*, *Star Ship 3D*), avec lesquels sont
  partagés le pilote de la roue, l'animation du logo, le menu de réglage, la
  convergence et la signature.
- Tous ceux qui, dans la communauté Vectrex, font vivre cette machine.

## Droits

Projet d'amateur gratuit et non commercial, **sans lien** avec GCE, Milton
Bradley ni aucun ayant droit du Vectrex ou de ses jeux. Il ne contient **ni la
ROM du jeu ni celle de la console** ; les textes de la page de titre sont lus
dans votre propre ROM. *Web Warp* et la ROM système du Vectrex appartiennent à
leurs propriétaires : **ne les partagez jamais ici.**

Code : Copyright © 2026 Jerome V. (J.Vince), **GNU GPL version 3 ou
ultérieure** ([LICENSE](../LICENSE)). Le cœur de l'émulateur vient de *vecx*
(GPL v3). Pour compiler le programme vous-même :
[docs/BUILDING.md](docs/BUILDING.md).

## Avertissement

Ce programme est fourni **« tel quel », sans garantie d'aucune sorte**,
expresse ou implicite, y compris, sans s'y limiter, les garanties de qualité
marchande, d'adéquation à un usage particulier et d'absence de contrefaçon. Il
peut encore contenir des bogues. **Vous l'utilisez à vos propres risques.** En
aucun cas l'auteur ou les contributeurs ne pourront être tenus responsables
d'une réclamation, d'un dommage ou d'une autre responsabilité, y compris tout
dommage à votre console, à votre 3D Imager, à votre PiTrex, à votre carte SD ou
à ses données, découlant de l'utilisation de ce programme ou de l'impossibilité
de l'utiliser. Voir les articles 15 et 16 de la [GNU GPL](../LICENSE).
