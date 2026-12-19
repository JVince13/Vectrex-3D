# Building Polar Rescue 3D — Compiler Polar Rescue 3D

For developers only: players just need `pr3d.img` from the Releases page.
Réservé aux développeurs : les joueurs n'ont besoin que de `pr3d.img` (page *Releases*).

## PiTrex image / image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC.
Il faut le SDK bare-metal du PiTrex de Malban et un GCC `arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> pr3d.img
```

The checksum of each released `pr3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
L'empreinte de chaque `pr3d.img` publié est dans le CHANGELOG.

## Layout / organisation

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the presentation / l'émulateur, la capture, couleurs et relief, la présentation |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the log, the SD card / le pilote de la roue, le menu, la mire, le journal, la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / simulateurs PC |
| `docs/ROM-MAP.md` | what the port relies on in the cartridge (drawing sites, objects) / ce que le portage utilise dans la cartouche |
| `tools/` | a small 6809 disassembler, a probe of the system ROM routines and a tracer that links each vector to the cartridge address that drew it / un petit désassembleur 6809, une sonde des routines de la ROM système et un traceur |

The common parts (driver, presentation, renderer) are those of *Star Hawk 3D*
0.9 (themselves *Star Trek 3D/Star Ship 3D* 0.9's); only the game-specific part of `core/ww3d.c` differs.
Les parties communes (pilote, présentation, rendu) sont celles de *Star Hawk 3D*
0.9 ; seule la partie propre au jeu de `core/ww3d.c` diffère.

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt.
