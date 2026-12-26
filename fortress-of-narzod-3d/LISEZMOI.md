# Fortress of Narzod (in 3D)

**Un classique du Vectrex en relief et en couleurs, à partir de la cartouche
d'origine, non modifiée.**

*Read this in English: [README.md](README.md)*

> Version 0.9.4 · gratuit, non commercial · GPL v3 · fourni en l'état, sans garantie (voir [Avertissement](#avertissement))

## Présentation

*Fortress of Narzod* (GCE, 1982) est un jeu de tir en noir et blanc, sans relief.
Ce programme exécute **votre propre copie de la cartouche, sans en modifier un
seul octet**, dans un Vectrex émulé sur un PiTrex. Il en redessine
l'image pour le casque **3D Imager** : **en relief**, avec une vue différente pour
chaque œil, et **en couleurs**, y compris des teintes obtenues par mélange (bleu
ciel, jaune, violet…).

Le jeu reste le même : mêmes niveaux, mêmes commandes, même son. Seule l'image
change.

## Matériel nécessaire

- **Un Vectrex** équipé du **3D Imager**, le casque d'origine de GCE, branché sur
  la prise manette 2, et une manette sur la prise 1. Le casque doit être muni du
  **disque de couleurs de *Narrow Escape*** (filtres bleu, vert et rouge) : c'est
  le seul que ce programme sait piloter.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban, celle qui contient le menu du PiTrex et le dossier `piZero2/`.
- **La ROM de votre cartouche *Fortress of Narzod***. Elle n'est **pas fournie** :
  vous devez posséder le jeu.
- Pour la ROM système du Vectrex, vous n'avez rien à faire. Le PiTrex utilise
  celle de l'émulateur de Malban, déjà présente sur sa carte SD.

## Installation

Téléchargez `NARZOD3D_PiTrex_v0.9.4.zip` sur la page
[Releases](https://github.com/JVince13/vectrex-3D/releases). Il contient
`nz3d.img`. Ensuite :

1. Copiez la ROM de *Fortress of Narzod* dans le dossier **`vectrex`** de la carte
   SD. Vous pouvez lui donner le nom de votre choix (`narzod.bin`, par exemple) :
   le programme reconnaît le jeu à son contenu.
2. Le menu du PiTrex n'accepte pas de nouvelle entrée. Le jeu prend donc la place
   d'un programme existant : **GS BASIC** (`gsbasic.img`) par exemple, ou un autre
   programme du même groupe (celui de l'icône d'ordinateur), comme **VTERM**
   (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `nz3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   La marche à suivre est la même pour un autre programme. Pour revenir en
   arrière, il suffit de remettre le fichier d'origine : rien d'autre n'est
   modifié sur la carte.

   Ces programmes sont des outils, non des jeux : le travail des autres auteurs
   reste ainsi intact. Le menu continue d'afficher « GS BASIC ». Si vous avez
   plusieurs jeux 3D, gardez tous les fichiers `.img` dans `piZero2/` sous leur
   propre nom, et copiez à la place de GS BASIC celui auquel vous voulez jouer.
   Chaque jeu conserve ses réglages dans son propre fichier `.ini`.
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou le programme remplacé).

Si un message s'affiche au lieu du jeu :

| message | signification |
|---|---|
| `NO NARZOD ROM` | aucune ROM de *Fortress of Narzod* dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais dans une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban est introuvable dans `piZero2/` (vous pouvez aussi placer la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | la ROM système trouvée n'est pas celle attendue |

La dernière ligne de l'écran, `SEE NZ3DROM.TXT`, renvoie au fichier `nz3drom.txt`,
créé sur la carte SD. Il indique, en anglais, les fichiers examinés, et pourquoi
ils ont été refusés.

## Jouer

- La roue prend sa vitesse, la page de titre et sa musique apparaissent, puis
  vient la page **PLAYER / GAME** : appuyez sur le **bouton 4** pour commencer.
- **Les commandes** sont celles d'origine : **joystick** pour diriger, **bouton
  4** pour tirer.
- **Boutons 1 et 2 ensemble**, puis relâchés : pause et menu des réglages. Pressé
  seul, le bouton 1 ou 2 garde son rôle dans le jeu ; il est simplement pris en
  compte un dixième de seconde plus tard, le temps de vérifier que l'autre ne suit
  pas.
- **Les quatre boutons ensemble** : retour au menu du PiTrex.
- **Sans le casque**, le jeu d'origine démarre en 2D au bout de 4 secondes.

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
| **bouton 4** | enregistre les réglages et reprend la partie |
| **bouton 1** | annule les changements et reprend la partie |
| **boutons 1 + 2** | aucun effet : le menu reste ouvert |

Le jeu, en pause derrière le menu, montre aussitôt l'effet de chaque réglage. Les
réglages sont enregistrés sur la carte SD, dans `nz3d.ini`.

## Les réglages de la 3D

### Le relief (de 0 à 10)

C'est la force de l'effet 3D : **0** pour les couleurs seules, **8** pour le
réglage conseillé, **10** pour l'effet le plus marqué. Votre vaisseau, en bas de
l'image, sort de l'écran ; les montagnes, en haut, s'enfoncent au loin. Baissez le
relief si vos yeux fatiguent ou si vous voyez double.

### La convergence (de −5 à +5)

La convergence rapproche ou éloigne **toute l'image**, sans modifier la force du
relief.

- **0** : le réglage d'origine.
- **Valeur positive** (joystick vers le haut) : l'image recule **derrière**
  l'écran. C'est en général le plus reposant pour les yeux.
- **Valeur négative** (joystick vers le bas) : l'image avance **vers vous**.
  L'effet est plus spectaculaire, mais aussi plus fatigant.

Aucun filtre n'est parfait : chaque œil perçoit un peu de l'image destinée à
l'autre, d'où de légers dédoublements. Ils sont nuls au niveau de l'écran et
d'autant plus visibles qu'un objet s'en éloigne, vers l'avant comme vers
l'arrière. La convergence permet donc de placer à ce niveau la partie de l'image
que vous regardez le plus. **Si vos yeux fatiguent, essayez +2 ou +3.**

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

## Signaler un problème

Appuyez sur le **bouton 1** pendant la musique du titre, avant
le début de la partie. Une cinquantaine de secondes après le début du jeu, le
programme écrit `nz3dlog.txt` sur la carte SD ; l'image s'interrompt un instant.

Joignez ce fichier à votre message, dans la rubrique *Issues* de cette page.

## Crédits

- **Jerome V. (J.Vince)** : l'idée, la direction artistique (couleurs et relief),
  les essais sur la console et l'ensemble des choix.
- **Malban** : le SDK « bare metal » du PiTrex, la routine d'affichage des textes,
  l'émulateur dont la ROM système est utilisée, et de nombreux exemples.
- **Graham Toal** et **Kevin Koster** (**OmberTech**) : le PiTrex, de l'idée à la
  carte.
- **Valavan Manohararajah** : *vecx*, l'émulateur Vectrex sur lequel repose ce
  programme.
- **Fred Taft** : le désassemblage de *Narrow Escape*, qui a permis de comprendre
  comment piloter la roue du 3D Imager.
- **GCE / Milton Bradley** : le Vectrex, le 3D Imager, *Narrow Escape* et
  *Fortress of Narzod*.
- **Madtronix** : la renaissance du 3D Imager.
- Les auteurs des bibliothèques utilisées par le SDK de Malban, et le projet xPack (compilateur ARM).
- Mes projets 3D précédents pour le PiTrex, *Star Ship (in 3D)* et *Pole Position
  (in 3D)*, d'où vient le réglage de la convergence.
- **James Watt** et **Jon Day** : leurs expérimentations avec le 3D Imager.
- Toute la communauté Vectrex, qui fait vivre cette machine.

## Droits

Ce projet de passionné est gratuit et non commercial. Il n'a **aucun lien** avec
GCE, Milton Bradley ni aucun autre détenteur de droits sur le Vectrex ou ses jeux.
Il ne contient **ni la ROM du jeu, ni celle de la console**. *Fortress of Narzod*
et la ROM système du Vectrex appartiennent à leurs ayants droit : **ne les
partagez jamais ici.**

Code : Copyright © 2026 Jerome V. (J.Vince), sous licence **GNU GPL version 3 ou
ultérieure** ([LICENSE](../LICENSE)). L'émulateur est dérivé de *vecx* (GPL v3).
Pour compiler le programme vous-même, voir [docs/BUILDING.md](docs/BUILDING.md).

## Avertissement

Ce programme est fourni **« en l'état », sans aucune garantie**, expresse ou
implicite, notamment de qualité marchande, d'adéquation à un usage particulier ou
d'absence de contrefaçon. Il peut encore contenir des bogues. **Vous l'utilisez à
vos risques et périls.** L'auteur et les contributeurs ne pourront en aucun cas
être tenus responsables d'un quelconque dommage, notamment à votre console, à
votre 3D Imager, à votre PiTrex, à votre carte SD ou aux données
qu'elle contient, lié à l'utilisation de ce programme ou à l'impossibilité de
l'utiliser. Voir les articles 15 et 16 de la [licence GNU GPL](../LICENSE).
