# Stevedore (color)

**Le jeu de Graham Toal en couleurs, à partir de la cartouche d'origine, non
modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni en l'état, sans garantie (voir [Avertissement](#avertissement))

## Présentation

*Stevedore* (Graham Toal, 2020) est une adaptation de *Sokoban* pour Vectrex, en
noir et blanc : un docker pousse des caisses jusqu'à leur emplacement dans un
entrepôt.

Ce programme exécute **votre propre copie de la cartouche, sans en modifier un
seul octet**, dans un Vectrex émulé sur un PiTrex. Il en redessine l'image **en
couleurs** pour le casque **3D Imager**. Le jeu n'est pas en relief : les deux
yeux voient la même image.

Le jeu reste le même : mêmes niveaux, mêmes commandes, même son.

## Matériel nécessaire

- **Un Vectrex** équipé du **3D Imager**, le casque d'origine de GCE, branché sur
  la prise manette 2, et une manette sur la prise 1. Le casque doit être muni du
  **disque de couleurs de *Narrow Escape*** (filtres bleu, vert et rouge) : c'est
  le seul que ce programme sait piloter.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban, celle qui contient le menu du PiTrex et le dossier `piZero2/`.
- **Votre propre ROM de *Stevedore***, dans l'une ou l'autre de ses versions : la
  cartouche d'origine de 32 Ko (niveaux *Microban*, version 1.1, telle que la
  produit le makefile de Graham Toal), ou une image de 64 ou 128 Ko à deux
  banques, commutées par PB6 (comme StevedoreMX et son menu *Microban* I à V).
  Elle n'est **pas fournie**.
- Pour la ROM système du Vectrex, vous n'avez rien à faire : le programme utilise
  celle de l'émulateur de Malban, déjà présente sur la carte SD.

## Installation

Téléchargez `STEVEDORECOLOR_PiTrex_v0.9.0.zip` sur la page
[Releases](https://github.com/JVince13/vectrex-3D/releases). Il contient
`stcolor.img`. Ensuite :

1. Copiez la ROM de *Stevedore* dans le dossier **`vectrex`** de la carte SD. Vous
   pouvez lui donner le nom de votre choix (`stevedore.bin`, par exemple) : le
   programme reconnaît le jeu à son contenu.
2. Le menu du PiTrex n'accepte pas de nouvelle entrée. Le jeu prend donc la place
   d'un programme existant : **GS BASIC** (`gsbasic.img`) par exemple, ou un autre
   programme du même groupe (celui de l'icône d'ordinateur), comme **VTERM**
   (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `stcolor.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   La marche à suivre est la même pour un autre programme. Pour revenir en
   arrière, il suffit de remettre le fichier d'origine : rien d'autre n'est
   modifié sur la carte.

   Ces programmes sont des outils, non des jeux : le travail des autres auteurs
   reste ainsi intact. Le menu continue d'afficher « GS BASIC ». Si vous avez
   plusieurs jeux de la série, gardez tous les fichiers `.img` dans `piZero2/`
   sous leur propre nom, et copiez à la place de GS BASIC celui auquel vous voulez
   jouer. Chaque jeu conserve ses réglages dans son propre fichier `.ini`.
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou le programme remplacé).
4. Si vous avez déjà réglé les couleurs dans un autre jeu de la série (`hc3d.ini`,
   `nz3d.ini`, `ss3d.ini`, `pp3d.ini`, `sh3d.ini` ou `ww3d.ini`), ce réglage est
   repris automatiquement la première fois. Sinon, passez par la mire, décrite
   plus bas.

Si un message s'affiche au lieu du jeu :

| message | signification |
|---|---|
| `STEVEDORE ROM MISSING` | aucune ROM de *Stevedore* dans `vectrex/` |
| `UNKNOWN ROM VERSION` | un fichier a été trouvé, mais le programme ne le reconnaît pas |
| `SYSTEM ROM MISSING` | l'émulateur de Malban est introuvable dans `piZero2/` (vous pouvez aussi placer la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | la ROM système trouvée n'est pas celle attendue |

La dernière ligne de l'écran, `SEE STCOLROM.TXT`, renvoie au fichier
`stcolrom.txt`, créé sur la carte SD. Il indique, en anglais, les fichiers
examinés.

## Jouer

- La page de titre apparaît pendant que la roue prend sa vitesse. Elle est suivie
  de la présentation *in color*, signée **GAME BY G. TOAL** et **COLOR BY
  J.VINCE**, que n'importe quel bouton permet de passer.
- **Les commandes** sont celles d'origine : **joystick** pour se déplacer,
  **bouton 1** pour recommencer le niveau, **bouton 2** pour passer au suivant,
  **boutons 3 + 4** pour voir la solution. Avec StevedoreMX, les **boutons 1 + 4**
  ramènent au menu.
- **Lorsqu'un niveau est résolu**, il reste affiché 4,5 secondes, pendant
  lesquelles ses murs extérieurs clignotent trois fois, avant le message WELL
  DONE.
- **Boutons 1 et 2 ensemble**, puis relâchés : pause et menu des réglages. Pressé
  seul, le bouton 1 ou 2 garde son rôle dans le jeu ; il est simplement pris en
  compte un dixième de seconde plus tard, le temps de vérifier que l'autre ne suit
  pas.
- **Les quatre boutons ensemble** : retour au menu du PiTrex.
- **Sans le casque**, le jeu d'origine démarre en 2D au bout de 4 secondes.

### Les couleurs

| élément | couleur |
|---|---|
| personnage (la croix Stevedore) | rouge |
| caisses | bleu, puis vert une fois en place |
| emplacements | vert |
| murs | jaune |
| textes | rouge, vert et bleu |

### Le menu des réglages

| commande | effet |
|---|---|
| **bouton 3** | affiche la **mire** (réglage des couleurs) |
| **bouton 4** | enregistre les réglages et reprend la partie |
| **bouton 1** | annule les changements et reprend la partie |
| **boutons 1 + 2** | aucun effet : le menu reste ouvert |

Les réglages sont enregistrés sur la carte SD, dans `stcolor.ini`.

### La mire

Chaque couleur doit être tracée au moment précis où son filtre passe devant
l'écran. Si le réglage est décalé, les traits se bordent de **franges colorées**.
La mire permet de corriger ce décalage à l'œil. Pour l'afficher, ouvrez le menu
(**boutons 1 + 2**), puis appuyez sur le **bouton 3** ; le même bouton permet d'en
sortir.

Chaque œil voit trois groupes de six barres : un bleu, un vert et un rouge. Dans
chaque groupe, les trois premières barres sont tracées au tout **début** du
passage du filtre, les trois autres à la toute **fin**. Le moindre décalage est
donc immédiatement visible : les premières prennent un peu de la couleur
précédente, ou les dernières un peu de la suivante.

1. **Fermez l'œil gauche.** L'œil droit lit `R x.x (CLOSE L)`. Avec le joystick,
   **vers le haut ou vers le bas**, cherchez la position où toutes les barres sont
   visibles et **d'une couleur bien pure**, sans frange.
2. **Fermez l'œil droit.** L'œil gauche lit `L x.x (CLOSE R)`. Recommencez, cette
   fois **vers la gauche ou vers la droite**.
3. Si plusieurs positions conviennent, choisissez celle **du milieu**. Le **bouton
   4** enregistre, le **bouton 1** annule.

Gardez la tête dans votre position de jeu : si vous la levez ou la baissez, les
barres changent de couleur. C'est normal, car elles sont tracées à la limite des
filtres. Dans le jeu, aucun trait n'en est aussi proche.

Ce réglage se fait en principe une fois pour toutes. Refaites-le si les couleurs
se mettent à baver.

## Crédits

- **Graham Toal** : *Stevedore*, le jeu. Cette version en couleurs est publiée
  avec son accord.
- **David W. Skinner** : les niveaux *Microban*.
- **Hiroyuki Imabayashi** : *Sokoban* (Thinking Rabbit, 1982), dont le jeu est
  inspiré.
- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs et
  présentation), le code et l'ensemble des choix.
- **Malban** : le SDK « bare metal » du PiTrex, la routine d'affichage des textes,
  l'émulateur dont la ROM système est utilisée, et de nombreux exemples.
- **OmberTech** : la carte PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex sur lequel repose ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui a permis de comprendre
  comment piloter la roue du 3D Imager.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager et *Narrow Escape*.
- **Madtronix** : la renaissance du 3D Imager.
- Les auteurs des bibliothèques utilisées par le SDK de Malban, et le projet xPack
  (compilateur ARM).
- Mes projets précédents pour le PiTrex, *Hyperchase (in 3D)* et les autres jeux
  de la série, d'où viennent le pilotage de la roue, la présentation et le menu
  des réglages.
- Toute la communauté Vectrex, qui fait vivre cette machine.

## Droits

Ce projet de passionné est gratuit et non commercial. Il est publié **avec
l'accord de Graham Toal** et n'a **aucun lien** avec GCE, Milton Bradley ni aucun
autre détenteur de droits sur le Vectrex ou ses jeux. Il ne contient **ni la ROM
du jeu, ni celle de la console**. *Stevedore* appartient à son auteur, et la ROM
système du Vectrex à ses ayants droit : **ne les partagez jamais ici.**

Code : Copyright © 2026 Jerome V. (J.Vince), sous licence **GNU GPL version 3 ou
ultérieure** ([LICENSE](../LICENSE)). L'émulateur est dérivé de *vecx* (GPL v3).
Pour compiler le programme vous-même, voir [docs/BUILDING.md](docs/BUILDING.md).

## Avertissement

Ce programme est fourni **« en l'état », sans aucune garantie**, expresse ou
implicite, notamment de qualité marchande, d'adéquation à un usage particulier ou
d'absence de contrefaçon. Il peut encore contenir des bogues. **Vous l'utilisez à
vos risques et périls.** L'auteur et les contributeurs ne pourront en aucun cas
être tenus responsables d'un quelconque dommage, notamment à votre console, à
votre 3D Imager, à votre PiTrex, à votre carte SD ou aux données qu'elle contient,
lié à l'utilisation de ce programme ou à l'impossibilité de l'utiliser. Voir les
articles 15 et 16 de la [licence GNU GPL](../LICENSE).
