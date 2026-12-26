# Pole Position (in 3D)

**Un classique du Vectrex en relief et en couleurs, à partir de la cartouche
d'origine, non modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni en l'état, sans garantie (voir [Avertissement](#avertissement))

## Présentation

*Pole Position* (GCE, 1983, sous licence Namco) est un jeu de course en noir et
blanc, sans relief. Ce programme exécute **votre propre copie de la cartouche,
sans en modifier un seul octet**, dans un Vectrex émulé sur un PiTrex. Il en
redessine l'image pour le casque **3D Imager** : **en relief**, avec une vue
différente pour chaque œil, et **en couleurs**, y compris des teintes obtenues par
mélange (jaune, orange, violet, bleu ciel, rose, blanc).

Le jeu reste le même : même circuit, même vitesse, mêmes commandes, même son.
Seule l'image change.

## Matériel nécessaire

- **Un Vectrex** équipé du **3D Imager**, le casque d'origine de GCE, branché sur
  la prise manette 2, et une manette sur la prise 1. Le casque doit être muni du
  **disque de couleurs de *Narrow Escape*** (filtres bleu, vert et rouge) : c'est
  le seul que ce programme sait piloter.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban, celle qui contient le menu du PiTrex et le dossier `piZero2/`.
- **La ROM de votre cartouche *Pole Position*** (8192 octets, CRC32 `C10F37D8`).
  Elle n'est **pas fournie** : vous devez posséder le jeu.
- Pour la ROM système du Vectrex, vous n'avez rien à faire : le programme utilise
  celle de l'émulateur de Malban, déjà présente sur la carte SD.

## Installation

Téléchargez `POLEPOSITION3D_PiTrex_v0.9.3.zip` sur la page
[Releases](https://github.com/JVince13/vectrex-3D/releases). Il contient
`pp3d.img`. Ensuite :

1. Copiez la ROM de *Pole Position* dans le dossier **`vectrex`** de la carte SD.
   Vous pouvez lui donner le nom de votre choix, en `.bin` ou en `.vec`
   (`pole.bin`, par exemple) : le programme reconnaît le jeu à son contenu.
2. Le menu du PiTrex n'accepte pas de nouvelle entrée. Le jeu prend donc la place
   d'un programme existant : **GS BASIC** (`gsbasic.img`) par exemple, ou un autre
   programme du même groupe (celui de l'icône d'ordinateur), comme **VTERM**
   (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `pp3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   La marche à suivre est la même pour un autre programme. Pour revenir en
   arrière, il suffit de remettre le fichier d'origine : rien d'autre n'est
   modifié sur la carte.

   Ces programmes sont des outils, non des jeux : le travail des autres auteurs
   reste ainsi intact. Le menu continue d'afficher « GS BASIC ». Si vous avez
   plusieurs jeux 3D, gardez tous les fichiers `.img` dans `piZero2/` sous leur
   propre nom, et copiez à la place de GS BASIC celui auquel vous voulez jouer.
   Chaque jeu conserve ses réglages dans son propre fichier `.ini`.
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou le programme remplacé).
4. Si vous avez déjà réglé les couleurs dans *Hyperchase (in 3D)* (`hc3d.ini`) ou
   dans *Fortress of Narzod (in 3D)* (`nz3d.ini`), ce réglage est repris
   automatiquement la première fois. Sinon, passez par la mire, décrite plus bas.

Si un message s'affiche au lieu du jeu :

| message | signification |
|---|---|
| `NO POLE POSITION ROM` | aucune ROM de *Pole Position* dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais dans une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban est introuvable dans `piZero2/` (vous pouvez aussi placer la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | la ROM système trouvée n'est pas celle attendue |

La dernière ligne de l'écran, `SEE PP3DROM.TXT`, renvoie au fichier `pp3drom.txt`,
créé sur la carte SD. Il indique, en anglais, les fichiers examinés, et pourquoi
ils ont été refusés.

## Jouer

- La page de titre s'affiche pendant que la roue prend sa vitesse ; la musique
  démarre dès qu'elle est stable. Vient ensuite la page **DISPLAY**.
- **La page DISPLAY** permet de choisir, avant chaque partie, entre deux
  affichages :
  - **COLOR+** (par défaut) : une montagne aux flancs orange et aux neiges
    blanches, et des messages bleu ciel ;
  - **3D IMAGER BOX** : une montagne entièrement verte, comme sur la boîte du 3D
    Imager.

  Déplacez la flèche verte avec le joystick, **vers le haut ou vers le bas**, puis
  lancez la course avec le **bouton 4**. Le choix actif s'affiche en vert, l'autre
  en rouge.
- **Les commandes** sont celles d'origine : **joystick** pour diriger, **bouton
  1** pour la première, **bouton 2** pour la seconde, **bouton 3 ou 4** pour
  accélérer.
- **Après GAME OVER**, le bouton 4 relance une course, comme sur la cartouche.
- **Boutons 1 et 2 ensemble**, puis relâchés, même en accélérant : pause et menu
  des réglages. Pressé seul, le bouton 1 ou 2 garde son rôle dans le jeu ; il est
  simplement pris en compte un dixième de seconde plus tard, le temps de vérifier
  que l'autre ne suit pas.
- **Les quatre boutons ensemble** : retour au menu du PiTrex.
- **Sans le casque**, le jeu d'origine démarre en 2D au bout de 4 secondes.

### Les couleurs

| élément | couleur |
|---|---|
| route | bleu |
| horizon, collines | vert |
| montagne | orange et blanc en COLOR+, vert en 3D IMAGER BOX |
| voiture du joueur, traces de pneus, explosion | rouge |
| autres voitures | violet, orange, bleu ciel, jaune, vert, bleu ou rose, au hasard |
| drapeaux de départ | fanions rouges, mâts jaunes |
| panneaux publicitaires | vert, pieds jaunes |
| taches d'huile | orange |
| temps, vitesse | bleu |
| temps au tour, score | vert |
| rapport engagé | rouge |
| messages en COLOR+ | bleu ciel |
| messages en 3D IMAGER BOX | vert ; compte à rebours et GAME OVER en rouge |

### Le menu des réglages

```
              -  3D 8  +
                CONV 0
```

| commande | effet |
|---|---|
| joystick **gauche / droite** | règle le **relief**, de 0 à 10 |
| joystick **haut / bas** | règle la **convergence**, de −5 à +5 |
| **bouton 3** | affiche la **mire** (réglage des couleurs) |
| **bouton 2** | écrit le journal `pp3dlog.txt` (les 55 dernières secondes de fonctionnement de la roue), utile pour signaler un défaut de couleur |
| **bouton 4** | enregistre les réglages et reprend la partie |
| **bouton 1** | annule les changements et reprend la partie |
| **boutons 1 + 2** | aucun effet : le menu reste ouvert |

Le jeu, en pause derrière le menu, montre aussitôt l'effet de chaque réglage. Les
réglages sont enregistrés sur la carte SD, dans `pp3d.ini`.

## Les réglages de la 3D

### Le relief (de 0 à 10)

C'est la force de l'effet 3D : **0** pour les couleurs seules, **8** pour le
réglage conseillé, **10** pour l'effet le plus marqué. Le bas de la route et votre
voiture sortent de l'écran, tandis que l'horizon et la montagne s'enfoncent au
loin. Baissez le relief si vos yeux fatiguent ou si vous voyez double.

### La convergence (de −5 à +5)

La convergence rapproche ou éloigne **toute l'image**, sans modifier la force du
relief.

- **0** : le réglage d'origine.
- **Valeur positive** (joystick vers le haut) : l'image recule **derrière**
  l'écran. C'est en général le plus reposant pour les yeux.
- **Valeur négative** (joystick vers le bas) : l'image avance **vers vous**.
  L'effet est plus spectaculaire, mais aussi plus fatigant.

Le tableau de bord et les messages restent au niveau de l'écran. **Si vos yeux
fatiguent, essayez +2 ou +3.**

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

- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs, relief,
  page DISPLAY), le code, les essais sur la console et l'ensemble des choix.
- **Malban** : le SDK « bare metal » du PiTrex, la routine d'affichage des textes,
  l'émulateur dont la ROM système est utilisée, et de nombreux exemples.
- **OmberTech** : la carte PiTrex.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex sur lequel repose ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui a permis de comprendre
  comment piloter la roue du 3D Imager.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et *Pole
  Position*.
- **Namco** : le *Pole Position* d'origine.
- **Madtronix** : la renaissance du 3D Imager.
- Les auteurs des bibliothèques utilisées par le SDK de Malban, et le projet xPack
  (compilateur ARM).
- Mes projets 3D précédents pour le PiTrex, *Hyperchase (in 3D)*, *Fortress of
  Narzod (in 3D)* et *Star Ship (in 3D)*, d'où viennent le pilotage de la roue et
  le menu des réglages.
- Toute la communauté Vectrex, qui fait vivre cette machine.

## Droits

Ce projet de passionné est gratuit et non commercial. Il n'a **aucun lien** avec
GCE, Milton Bradley, Namco ni aucun autre détenteur de droits sur le Vectrex ou
ses jeux. Il ne contient **ni la ROM du jeu, ni celle de la console** ; les textes
de la page de titre sont lus dans votre propre ROM. *Pole Position* et la ROM
système du Vectrex appartiennent à leurs ayants droit : **ne les partagez jamais
ici.**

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
