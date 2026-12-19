# Polar Rescue 3D

**Le relief stéréoscopique et la couleur sur Vectrex, à partir de la cartouche d'origine, non modifiée.**

*Read me in English: [README.md](README.md)*

> Version 0.9 · gratuit, non commercial · GPL v3 · fourni tel quel, sans garantie (voir [Avertissement](#avertissement))

## Ce que c'est

*Polar Rescue* (GCE, 1983) est un jeu de sous-marin Vectrex en noir et blanc
et à plat : depuis le poste de pilotage, vous sortez d'un tunnel, plongez sous
la mer polaire, vous guidez au cadran et au sonar jusqu'à la base de sauvetage
des naufragés, évitez la glace qui dérive, le maelström et les bateaux
ennemis, tirez vos torpilles et surveillez votre oxygène et vos dégâts. Ce
programme fait tourner **votre propre copie de la cartouche, sans en changer un
seul octet**, dans un Vectrex émulé sur un PiTrex, et retrace tout ce qu'elle
affiche à travers le casque **3D Imager** (avec la roue de couleurs de *Narrow
Escape*) : **en relief**, avec une image différente pour chaque œil, et **en
couleur**, couleurs mélangées comprises (cyan, jaune, orange, magenta,
marron, blanc).

Le jeu lui-même ne change pas : même vitesse, mêmes commandes, même son. Seule
l'image est nouvelle.

## Ce qu'il faut

- **Un Vectrex** avec le **3D Imager** (le casque GCE d'origine) dans le port
  manette 2, et une manette dans le port 1. Sa **roue de couleurs est celle de
  *Narrow Escape*** : des filtres bleu, vert et rouge qui tournent devant
  l'écran. C'est la seule roue que ce programme pilote.
- **Un PiTrex** (OmberTech) avec un **Raspberry Pi Zero 2 W** et la carte SD de
  Malban (celle du menu PiTrex, dossier `piZero2/`).
- **Votre propre image de la cartouche** (8192 octets). Deux versions sont
  connues et toutes deux jouables : CRC32 `AD844645` (messages RED ALERT /
  DOCKING) et `A7471784` (messages BATTLE MODE / DOCKING MODE) ; si les deux
  sont sur la carte, c'est celle de RED ALERT qui est prise. Elle **n'est pas
  fournie** : vous devez posséder le jeu.
- La ROM système du Vectrex est lue dans l'émulateur de Malban déjà présent sur
  la carte SD ; rien d'autre à ajouter.

## Installation

Prenez `pr3d.img` dans le zip, puis :

1. Copiez votre image dans le dossier **`vectrex`** de la carte SD. Son nom
   n'a pas d'importance (par exemple `polar.bin`, `.bin` ou `.vec`) : le
   programme reconnaît le jeu à son contenu ; `pr3drom.txt` donne le fichier
   utilisé.
2. Le menu du PiTrex n'accepte pas de nouvelle entrée : le jeu prend donc la
   place d'une entrée existante, **GS BASIC** (`gsbasic.img`) par exemple, ou
   de tout autre programme du même groupe du menu (l'icône d'ordinateur) qui
   n'est pas un jeu, comme **VTERM** (`vterm.img`). Pour GS BASIC :
   - renommez `piZero2/gsbasic.img` en `gsbasic.img.bak` ;
   - copiez `pr3d.img` dans `piZero2/` et renommez-le `gsbasic.img`.

   Pour une autre entrée, même chose avec son nom de fichier. Pour revenir en
   arrière, remettez l'ancien fichier. Rien d'autre n'est touché sur la carte.
   Pour garder plusieurs jeux 3D sur la carte, gardez chaque `.img` sous son
   propre nom dans `piZero2/` et copiez celui que vous voulez jouer à la place
   de l'entrée empruntée (les réglages de chaque jeu restent dans son propre
   `.ini`).
3. Démarrez le PiTrex et choisissez **GS BASIC** (ou l'entrée empruntée) dans
   son menu.
4. Calage de la roue : tant qu'il n'y a pas de `pr3d.ini`, le programme reprend
   celui d'un autre jeu 3D présent sur la carte (`sh3d.ini`, `ss3d.ini`, `pp3d.ini`,
   `hc3d.ini` ou `nz3d.ini`) : même casque, même roue. Sinon, utilisez la mire
   ci-dessous.

Si un message reste à l'écran :

| message | signification |
|---|---|
| `NO ROM` | aucune image de *Polar Rescue* trouvée dans `vectrex/` |
| `UNKNOWN ROM VERSION` | c'est bien le jeu, mais une version que le programme ne connaît pas |
| `NO SYSTEM ROM` | l'émulateur de Malban manque dans `piZero2/` (ou mettez la ROM système dans `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | une ROM système a été trouvée, mais pas celle attendue |

La dernière ligne, `SEE PR3DROM.TXT`, renvoie au fichier `pr3drom.txt` écrit
sur la carte SD : il liste les fichiers lus et la raison d'un refus.

## Jouer

- La roue prend sa vitesse pendant que la page de titre de la cartouche
  s'affiche ; sa musique démarre une fois la roue stable. Puis la présentation
  (*in 3D… and in color*, signée « 3D BY J.VINCE »), puis la page PLAYER /
  GAME de la cartouche et le jeu. N'importe quel bouton passe la présentation.
- **Dans le jeu :** les commandes d'origine : joystick pour diriger et
  plonger, **bouton 1** la pause, **boutons 2 et 3** la marche arrière et la poussée avant, **bouton 4**
  pour tirer. Un bouton 1, 2 ou 3 appuyé seul arrive au jeu avec 0,12 s de retard
  (le temps de le distinguer du geste du menu).
- **Boutons 1, 2 et 3 ensemble** (appuyez sur les trois, puis relâchez) : pause et
  menu de réglage.
- **Les quatre boutons ensemble :** retour au menu du PiTrex.
- **Sans le casque :** au bout de 4 secondes, le jeu normal démarre, en 2D.

### Couleurs

- **Tunnel** d'où l'on sort au départ : murs et plafond alternent vert et
  bleu d'un cadre à l'autre, le sol orange foncé (les sols des cadres les
  plus proches sont retirés, pour tenir dans le temps de la roue). Le
  **message de lancement** (SUBMARINE / READY FOR LAUNCH ou READY CAPTAIN)
  est tracé en lettres bleues au fond du tunnel et s'estompe pendant la
  plongée.
- **Votre sous-marin** (sa coque et la ligne de sa vitre, en haut de
  l'écran) : vert, au premier plan comme tout le tableau de bord.
- **Sonar** (le cadran central) : rouge, tracé en six lignes pleines (le jeu
  le dessine en pointillés : 90 points ne tenaient pas dans le temps de la
  roue), ses aiguilles rouges ; la **flèche** indiquant la base de sauvetage :
  cyan. Ses **points** : vos torpilles magenta, les torpilles ennemies
  marron, les mines rouges, les bateaux ennemis verts, la glace blanche.
- **Jauges** (les deux cadres horizontaux) : vertes. **Chiffres de gauche**
  (torpilles restantes) : jaunes à partir de 6, orange de 2 à 5, rouges à 0
  et 1. **Flèche de la jauge de gauche** (oxygène, 100 % à droite, 0 à
  gauche) : jaune de 100 à 50 %, orange de 49 à 20 %, rouge sous 20 %.
  **Chiffres de droite** (dégâts) : jaunes jusqu'à 50, orange jusqu'à 80,
  rouges au-delà. **Flèche de la jauge de droite** (vitesse) : orange en
  marche avant, jaune à l'arrêt, magenta en marche arrière.
- **Score** : bleu ; le score du second joueur n'est jamais affiché avec
  celui du premier. **Vies** (les petits sous-marins) : rouges.
- **Surface de la mer** : bleue. **Bulles** : bleues, à plusieurs
  profondeurs.
- **Glace dérivante** : blanche, jusqu'à 40 % plus lumineuse en approchant
  de votre sous-marin, et blanche aussi quand elle éclate sur la vitre.
- **Bateaux ennemis** : verts ; leurs torpilles marron. **Vos torpilles** :
  magenta. L'explosion d'une cible est dessinée à la profondeur de la cible.
- **Mines** (étoiles retenues par un long câble) : orange foncé, le câble
  bleu. **Maelström** : bleu, réparti sur toute la profondeur de la scène.
- **Explosion finale** : traits bleus, profonds et larges, sortant de
  l'écran.
- **Base de sauvetage** : cyan, sa pièce centrale jaune ; la **rampe
  d'amarrage** jaune, sa ligne centrale en pointillés plus discrète et
  effacée sous le véhicule ; le **véhicule** qui sort de la base : magenta,
  du plan de la base jusqu'à celui du tableau de bord. Le carré d'approche :
  cyan ; la croix d'approche et la **petite croix de visée centrale** :
  jaunes.
- **Messages** : BATTLE MODE (RED ALERT) et GAME OVER rouges, le premier en
  lettres tracées sur le sonar ; DOCKING MODE (DOCKING) cyan ; NEXT PLAYER
  READY vert ; les autres (PAUSE, REPLAY…) bleus ; sur la page PLAYER /
  GAME, les mots bleus et les chiffres verts.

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
| **bouton 2** | écrit le journal `pr3dlog.txt` (les dernières secondes du calage de la roue), pour signaler un défaut de couleur |
| **bouton 4** | garder et enregistrer les réglages, reprendre |
| **bouton 1** | annuler les changements, reprendre |
| boutons **1 + 2 + 3** | rien (le menu reste ouvert) |

L'image en pause montre chaque changement aussitôt. Les réglages sont
enregistrés dans `pr3d.ini` sur la carte SD.

## Les réglages de la 3D

### Relief (0 à 10)

L'intensité de l'effet 3D. **0** = pas de relief (seulement les couleurs),
**8** = le réglage pour lequel le jeu a été mis au point, **10** = le plus
fort. **Tout le tableau de bord du sous-marin** (coque, ligne de la vitre,
cadran, aiguilles, cadrans horizontaux, compteurs, score, vies) est le plan le
plus proche, hors de l'écran ; **la mer se voit à travers la vitre, derrière
lui**. Le **tunnel** s'enfonce : chacun de ses cadres à la profondeur de sa
taille, le plus petit tout au fond. Dans la mer, **ce qui est petit (loin)
recule et ce qui grandit en approchant avance** (glace, bateaux, torpilles,
base, explosions), le plus proche juste derrière la vitre ; les **bulles** de
même, selon leur taille ; la surface de la mer loin devant. La glace qui
éclate sur la vitre est sur la vitre. Le message de lancement est au fond
du tunnel ; les autres messages restent sur l'écran.

La roue tourne à 22 tours par seconde, fixe. Le tableau de bord est tracé en
premier dans chaque couleur : sur l'écran de lancement, le plus chargé, seul le
tunnel peut perdre quelques traits, jamais le tableau de bord.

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
de le corriger à l'œil : ouvrez le menu (**boutons 1 + 2 + 3**), puis **bouton 3** ;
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
  *Polar Rescue*.
- **Madtronix** : pour avoir fait revivre le 3D Imager.
- Les auteurs des bibliothèques incluses dans le SDK de Malban, et le projet
  xPack (compilateur ARM).
- Les autres projets 3D PiTrex du même auteur (*Star Hawk 3D*, *Star Trek 3D/Star
  Ship 3D*, *Pole Position 3D*, *Hyperchase 3D*, *Fortress of Narzod 3D*), d'où viennent
  le pilote de la roue, la présentation, le menu de réglage et la signature.
- Toute la communauté Vectrex qui fait vivre cette machine.

## Droits

Un projet de fan gratuit et non commercial, **sans lien** avec GCE, Milton
Bradley ni aucun ayant droit du Vectrex ou de ses jeux. Il ne contient **ni la
ROM du jeu ni celle de la console** ; les textes de la page de titre sont lus
dans votre propre ROM. *Polar Rescue* et la ROM système du Vectrex appartiennent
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
