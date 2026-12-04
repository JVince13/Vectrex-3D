# Building Pole Position 3D / Compiler Pole Position 3D

For developers only: players just need `pp3d.img` from the Releases page.
Réservé aux développeurs : les joueurs n'ont besoin que de `pp3d.img` (page *Releases*).

## PiTrex image / image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC.
Il faut le SDK bare-metal du PiTrex de Malban et un GCC `arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> pp3d.img
```

The checksum of each released `pp3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
L'empreinte de chaque `pp3d.img` publié est dans le CHANGELOG.

## Layout / organisation

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the panel's digits, the presentation and the DISPLAY page / l'émulateur, la capture, couleurs et relief, les chiffres du tableau de bord, la présentation et la page DISPLAY |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the log, the SD card / le pilote de la roue, le menu, la mire, le journal, la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / simulateurs PC |
| `docs/ROM-MAP.md` | what the port relies on in the cartridge (drawing sites, objects) / ce que le portage utilise dans la cartouche |
| `tools/` | a small 6809 disassembler, a probe of the system ROM routines and a tracer that links each vector to the cartridge address that drew it / un petit désassembleur 6809, une sonde des routines de la ROM système et un traceur |

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt.
