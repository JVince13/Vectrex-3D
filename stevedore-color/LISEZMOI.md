# Stevedore (color)

**La couleur pour le Vectrex, à partir de la cartouche d'origine, non modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni tel quel, sans garantie (voir [Avertissement](#avertissement))

## Ce que c'est

*Stevedore* (Graham Toal, 2020) est un jeu homebrew moderne pour Vectrex : le
*Sokoban*, en noir et blanc. Le docker (stevedore) pousse les caisses jusqu'aux
emplacements marqués de l'entrepôt. Ce programme fait tourner **votre propre
copie de la cartouche, sans en modifier un seul octet**, dans un Vectrex émulé
sur un PiTrex, et redessine tout ce qu'elle affiche **en couleurs** à travers le
casque **3D Imager** (avec sa roue de couleurs de *Narrow Escape*). Il n'y a
pas de relief ici : les deux yeux voient la même image plate, en couleurs.

Le jeu lui-même ne change pas : mêmes niveaux, mêmes commandes, même son.

## Ce qu'il faut

- **Un Vectrex** avec le **3D Imager** (le casque GCE d'origine) sur le port
  manette 2, et un joystick sur le port 1. Sa **roue de couleurs est celle de
  *Narrow Escape*** : des filtres bleu, vert et rouge qui tournent devant
  l'écran. C'est la seule roue que ce programme pilote.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban (celle du menu PiTrex, dossier `piZero2/`).
- **Votre propre image de *Stevedore***. N'importe quel build convient : la
  cartouche d'origine de 32 Ko (série *Microban*, version 1.1, celle que
  produit le makefile de Graham Toal), ou une image de 64 / 128 Ko à deux
  banques commutées par PB6 (comme les images StevedoreMX, avec un menu
  *Microban* I à V). Elle n'est **pas fournie** ici.
- La ROM système du Vectrex est lue dans l'émulateur de Malban déjà présent sur
  la carte SD ; rien d'autre à ajouter.

## Installation

Téléchargez `STEVEDORECOLOR_PiTrex_v0.9.0.zip` sur la page
[Releases](https://github.com/JVince13/vectrex-3D/releases) (il contient
`stcolor.img`), puis :

1. Copiez votre image de *Stevedore* dans le dossier **`vectrex`** de la carte
   SD. N'importe quel nom convient (par exemple `stevedore.bin`) : le programme
   reconnaît le jeu à son contenu.
2. Le menu du PiTrex ne peut pas recevoir de nouvelle entrée : le jeu prend la
   place d'une entrée existante, **GS BASIC** (`gsbasic.img`) par exemple, ou
   tout autre programme du même groupe du menu (l'icône de l'ordinateur) qui
   n'est pas un jeu, comme **VTERM** (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `stcolor.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   Pour une autre entrée, faites de même avec son nom de fichier. Pour revenir
   en arrière, remettez l'ancien fichier. Rien d'autre n'est touché sur la
   carte.

   Pourquoi ces entrées ? Le menu du PiTrex ne lance un programme que sous le
   nom de fichier d'une de ses entrées, et on ne peut pas en ajouter : le jeu
   doit donc en emprunter une. GS BASIC et VTERM sont des outils, pas des
   jeux : les jeux du menu sont l'œuvre de leurs auteurs et on n'y touche pas.
   Pour garder plusieurs de ces jeux sur la carte, gardez chaque `.img` sous
   son propre nom dans `piZero2/` et copiez celui que vous voulez jouer à la
   place de l'entrée empruntée (les réglages de chaque jeu restent dans son
   propre `.ini`). L'intitulé du menu ne change pas : il affiche toujours
   « GS BASIC » (ou le nom de l'entrée empruntée).
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou l'entrée empruntée) dans
   son menu.
4. Calage de la roue : tant qu'il n'y a pas de `stcolor.ini`, le programme
   reprend celui d'un autre jeu de cette série s'il est sur la carte
   (`hc3d.ini`, `nz3d.ini`, `ss3d.ini`, `pp3d.ini`, `sh3d.ini`, `ww3d.ini`) :
   même casque, même roue. Sinon, utilisez la mire ci-dessous.

Si un message reste affiché à l'écran :

| message | signification |
|---|---|
| `STEVEDORE ROM MISSING` | aucune image de *Stevedore* trouvée dans `vectrex/` |
| `UNKNOWN ROM VERSION` | un fichier a été trouvé, mais le programme ne le reconnaît pas |
| `SYSTEM ROM MISSING` | l'émulateur de Malban manque dans `piZero2/` (ou mettez la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | une ROM système a été trouvée, mais pas celle attendue |

La dernière ligne, `SEE STCOLROM.TXT`, renvoie au fichier `stcolrom.txt` écrit
sur la carte SD : il liste les fichiers lus.

## Jouer

- La roue démarre, la page de titre de la cartouche apparaît, puis la
  présentation (*in color*) : IN, puis COLOR lettre par lettre, chaque lettre
  dans sa couleur de la roue ; les lettres se soulèvent et retombent l'une
  après l'autre, un reflet balaie le mot, puis **GAME BY G. TOAL** et **COLOR
  BY J.VINCE** s'écrivent dessous. N'importe quel bouton passe la
  présentation. Puis le jeu continue.
- **Dans le jeu :** les commandes d'origine : le **joystick** déplace le docker ;
  **bouton 1** recommence le niveau, **bouton 2** passe au suivant ;
  **boutons 3 + 4** montrent la solution. Sur une image StevedoreMX, les
  **boutons 1 + 4** ramènent à son menu.
- **Un niveau résolu** reste affiché 4,5 secondes avant WELL DONE : après
  1 seconde, ses murs extérieurs s'éteignent trois fois une demi-seconde (à
  1 s, 2 s et 3 s), puis restent allumés jusqu'à la fin.
- **Boutons 1 et 2 ensemble** (appuyez sur les deux, puis relâchez) : pause et
  menu de réglage. Un bouton 1 ou 2 pressé seul va bien au jeu (il est retenu
  un dixième de seconde, le temps de voir si l'autre suit).
- **Les quatre boutons ensemble :** retour au menu du PiTrex.
- **Sans le casque :** après 4 secondes, le jeu normal démarre, en 2D.

### Les couleurs

La croix Stevedore rouge ; les caisses bleues ; les croix au sol (où vont les
caisses) vertes ; une caisse posée sur sa croix devient verte ; les murs
jaunes ; les textes répartis sur le rouge, le vert et le bleu.

### Le menu de réglage

| commande | réglage |
|---|---|
| **bouton 3** | la **mire** (calage des couleurs) |
| **bouton 4** | garder et enregistrer les réglages, reprendre |
| **bouton 1** | annuler les changements, reprendre |
| boutons **1 + 2** | rien (le menu reste ouvert) |

Les réglages sont enregistrés dans `stcolor.ini` sur la carte SD.

### La mire

Les couleurs doivent être tracées exactement pendant que le bon filtre passe
devant l'écran. Sinon, les traits ont des **franges colorées**. La mire permet
de corriger cela à l'œil : ouvrez le menu (**boutons 1 + 2**), puis **bouton
3** ; bouton 3 à nouveau pour sortir.

Chaque œil voit **trois groupes de 2 x 3 barres** : pour chacune de ses
couleurs (bleu, vert, rouge), un groupe de trois barres tout au **début** de la
couleur et un groupe de trois tout à sa **fin**, côte à côte. Dessinées tout au
bord de leur couleur, la moindre erreur de calage se voit aussitôt : une trace
de la couleur d'avant sur le premier groupe, de la couleur d'après sur le
second. C'est aussi pourquoi elles changent de couleur dès que vous bougez la
tête vers le haut ou le bas : le bord entre deux filtres traverse l'écran
progressivement. Réglez la tête dans votre position de jeu habituelle ; dans
le jeu, aucun trait n'est dessiné aussi près des bords.

La mire tourne **à la vitesse de la roue pendant le jeu**.

1. **Fermez l'œil gauche.** L'œil droit lit `R x.x (CLOSE L)`. Déplacez le
   joystick **haut / bas** jusqu'à ce que chaque barre soit **d'une seule
   couleur pure**, sans frange d'une autre couleur sur ses bords et sans barre
   manquante.
2. **Fermez l'œil droit.** L'œil gauche lit `L x.x (CLOSE R)`. Même chose avec
   le joystick **gauche / droite**.
3. Restez **au milieu** de la plage où toutes les barres sont pures. Le
   **bouton 4** enregistre, le **bouton 1** annule.

On le fait en général une fois. À refaire si les couleurs bavent.

## Crédits

- **Graham Toal** : *Stevedore*, le jeu. Cette version couleur est publiée
  avec son accord.
- **David W. Skinner** : les niveaux *Microban*.
- **Hiroyuki Imabayashi** : *Sokoban* (Thinking Rabbit, 1982), le jeu
  d'origine.
- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs,
  présentation), le code, chaque décision.
- **Malban** : le SDK bare-metal du PiTrex, la routine de texte, l'émulateur
  dont la ROM système est utilisée, et de nombreux exemples.
- **OmberTech** : le matériel PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex au cœur de ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui explique comment la
  roue du 3D Imager est pilotée.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager et *Narrow Escape*.
- **Madtronix** : pour avoir fait revivre le 3D Imager.
- Les auteurs des bibliothèques du SDK de Malban, et le projet xPack
  (compilateur ARM).
- Les précédents projets 3D du même auteur pour le PiTrex (*Hyperchase (in 3D)* et
  les autres jeux de cette série), d'où viennent le pilote de la roue, la
  présentation et le menu de réglage.
- Toute la communauté Vectrex qui fait vivre cette machine.

## Droits

Projet de fan gratuit et non commercial, réalisé **avec l'accord de Graham
Toal** ; **sans lien** avec GCE, Milton Bradley ni aucun titulaire de droits
sur le Vectrex ou ses jeux. Il ne
contient **ni la ROM du jeu ni celle de la console**. *Stevedore* appartient à
son auteur et la ROM système du Vectrex à ses ayants droit : **ne les partagez
jamais ici.**

Code : Copyright © 2026 Jerome V. (J.Vince), **GNU GPL version 3 ou ultérieure**
([LICENSE](../LICENSE)). Le cœur de l'émulateur vient de *vecx* (GPL v3). Pour
compiler le programme vous-même : [docs/BUILDING.md](docs/BUILDING.md).

## Avertissement

Ce programme est fourni **« tel quel », sans garantie d'aucune sorte**, expresse
ou implicite, notamment de qualité marchande, d'adéquation à un usage
particulier et d'absence de contrefaçon. Il peut encore contenir des bogues.
**Vous l'utilisez à vos risques.** En aucun cas l'auteur ou les contributeurs ne
pourront être tenus responsables d'une réclamation, d'un dommage ou d'une autre
responsabilité, y compris tout dommage à votre console, votre 3D Imager, votre
PiTrex, votre carte SD ou ses données, résultant de l'utilisation de ce
programme ou de l'impossibilité de l'utiliser. Voir les articles 15 et 16 de la
[GNU GPL](../LICENSE).
