# Building Stevedore (color) / Compiler Stevedore (color)

For developers only: players just need `stcolor.img`.
Cette page s'adresse aux développeurs. Pour jouer, `stcolor.img` suffit.

## PiTrex image / Image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC (xPack 14.2 was used).
Prérequis : le SDK « bare metal » du PiTrex, de Malban, et le compilateur GCC
`arm-none-eabi`. Dans le fichier `Rules.mk` du SDK, mettez en commentaire
`MAKE_IMAGE` et `SERIAL_TRANSFER`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal BUILD_FOR=zero2     # -> stcolor.img (solved level: outer walls blink)
make PITREX_SDK=/path/to/pitrex-baremetal BUILD_FOR=zero2 FX=-DSOLVED_FX=0   # solved level: just held 3 s
make PITREX_SDK=/path/to/pitrex-baremetal BUILD_FOR=zero2 FX=-DSOLVED_FX=1   # solved level: a sparkler runs along the outer walls
```

## Layout / Organisation des dossiers

| folder | content |
|---|---|
| `core/` | `intro.c`: the "in COLOR" page; the emulator (from *vecx*), the capture and colouring of the game's vectors / `intro.c` : la page « in COLOR » ; l'émulateur (dérivé de *vecx*), la capture des tracés du jeu et leur mise en couleurs |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the SD card / le pilotage de la roue, le menu, la mire, les accès à la carte SD |
| `host/` | PC simulators used for the measurements / les simulateurs sur PC utilisés pour les mesures |

## How the objects are recognised / Reconnaissance des objets

Nothing depends on addresses inside the cartridge, so any build of the game
works: the four shape tables (player cross, box, target cross, wall square)
are found by their bytes; each time the game reads the first byte of one of
them, the next vectors belong to that kind of object. Strings come from the
system ROM's `Print_Str`. A box whose square holds a target's centre is
"home" and turns green. 64K / 128K images switch their two 32K halves with
the VIA's PB6 line, as on a VecFever / VecMulti.

La reconnaissance ne dépend d'aucune adresse de la cartouche : elle fonctionne donc avec
toutes les versions du jeu. Les quatre tables de formes (personnage, caisse, emplacement,
mur) sont repérées par leur contenu. Dès que le jeu lit le premier octet de l'une d'elles,
les traits suivants sont attribués à l'objet correspondant. Les textes sont relevés dans
la routine `Print_Str` de la ROM système. Une caisse dont le carré contient le centre d'un
emplacement est considérée comme en place et devient verte. Les images de 64 et 128 Ko
alternent leurs deux moitiés de 32 Ko par la ligne PB6 du VIA, comme sur une VecFever ou
une VecMulti.

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt, qu'il s'agisse d'un jeu ou de la console.
