# Building Web Wars (in 3D)/Web Warp (in 3D) / Compiler Web Wars (in 3D)/Web Warp (in 3D)

For developers only: players just need `ww3d.img` from the Releases page.
Réservé aux développeurs : les joueurs n'ont besoin que de `ww3d.img` (page *Releases*).

## PiTrex image / image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC.
Il faut le SDK bare-metal du PiTrex de Malban et un GCC `arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> ww3d.img
```

The checksum of each released `ww3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
L'empreinte de chaque `ww3d.img` publié est dans le CHANGELOG.

## The trophy rooms / les salles des trophées

`core/trophy_deals.h` holds the 256 rooms dealt in advance. It is written by
`tools/dealgen.c` from your own cartridge (the places of the 20 trophies):
`core/trophy_deals.h` contient les 256 salles calculées à l'avance, écrites par
`tools/dealgen.c` à partir de votre cartouche :

```
gcc -O2 -DWW_DEALGEN -o dealgen tools/dealgen.c core/ww3d.c core/intro.c core/font.c core/hle_bios.c core/font5x7.c core/vxm_vecx.c core/e6809.c -lm
./dealgen webwarp.bin bios.bin 256 2.25 > core/trophy_deals.h
```

## Layout / organisation

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the trophy room, the title and COLORS pages / l'émulateur, la capture, couleurs et relief, la salle des trophées, les pages de titre et COLORS |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the log, the SD card / le pilote de la roue, le menu, la mire, le journal, la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / simulateurs PC |
| `docs/ROM-MAP.md` | what the port relies on in the cartridge (drawing sites, objects) / ce que le portage utilise dans la cartouche |
| `tools/` | a small 6809 disassembler, a probe of the system ROM routines and the trophy room dealer / un petit désassembleur 6809, une sonde des routines de la ROM système et le tirage des salles |

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt.
