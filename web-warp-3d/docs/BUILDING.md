# Building Web Wars (in 3D)/Web Warp (in 3D) / Compiler Web Wars (in 3D)/Web Warp (in 3D)

For developers only: players just need `ww3d.img` from the Releases page.
Cette page s'adresse aux développeurs. Pour jouer, `ww3d.img`, disponible sur la page *Releases*, suffit.

## PiTrex image / Image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC.
Prérequis : le SDK « bare metal » du PiTrex, de Malban, et le compilateur GCC
`arm-none-eabi`. Dans le fichier `Rules.mk` du SDK, mettez en commentaire
`MAKE_IMAGE` et `SERIAL_TRANSFER`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> ww3d.img
```

The checksum of each released `ww3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
La somme de contrôle de chaque `ww3d.img` publié figure dans le CHANGELOG.

## The trophy rooms / Les salles des trophées

`core/trophy_deals.h` holds the 256 rooms dealt in advance. It is written by
`tools/dealgen.c` from your own cartridge (the places of the 20 trophies):
`core/trophy_deals.h` contient les 256 dispositions calculées à l'avance. Ce fichier est généré par
`tools/dealgen.c` à partir de votre propre cartouche, où il lit la position des 20 trophées :

```
gcc -O2 -DWW_DEALGEN -o dealgen tools/dealgen.c core/ww3d.c core/intro.c core/font.c core/hle_bios.c core/font5x7.c core/vxm_vecx.c core/e6809.c -lm
./dealgen webwarp.bin bios.bin 256 2.25 > core/trophy_deals.h
```

## Layout / Organisation des dossiers

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the trophy room, the title and COLORS pages / l'émulateur (dérivé de *vecx*), la capture des tracés du jeu, leurs couleurs et leur profondeur, la salle des trophées, les pages de titre et COLORS |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the log, the SD card / le pilotage de la roue, le menu, la mire, le journal, les accès à la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / les simulateurs sur PC utilisés pour les mesures |
| `docs/ROM-MAP.md` | what the port relies on in the cartridge (drawing sites, objects) / les éléments de la cartouche sur lesquels s'appuie l'adaptation |
| `tools/` | a small 6809 disassembler, a probe of the system ROM routines and the trophy room dealer / un petit désassembleur 6809, un outil d'analyse des routines de la ROM système, et le générateur des salles des trophées |

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt, qu'il s'agisse d'un jeu ou de la console.
