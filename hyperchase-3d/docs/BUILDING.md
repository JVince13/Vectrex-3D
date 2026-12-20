# Building Hyperchase (in 3D) / Compiler Hyperchase (in 3D)

For developers only: players just need `hc3d.img` from the Releases page.
Réservé aux développeurs : les joueurs n'ont besoin que de `hc3d.img` (page *Releases*).

## PiTrex image / image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC (xPack 14.2 was used).
Il faut le SDK bare-metal du PiTrex de Malban et un GCC `arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> hc3d.img
```

The checksum of each released `hc3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
L'empreinte de chaque `hc3d.img` publié est dans le CHANGELOG.

## Layout / organisation

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the title page / l'émulateur, la capture, couleurs et relief, la page de titre |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the SD card / le pilote de la roue, le menu, la mire, la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / simulateurs PC |
| `docs/ROM-MAP.md` | what the port relies on in the cartridge (drawing sites, shapes) / ce que le portage utilise dans la cartouche |
| `tools/` | a small 6809 disassembler and a probe of the system ROM routines / un petit désassembleur 6809 et une sonde des routines de la ROM système |

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt.
