# Building Fortress of Narzod 3D / Compiler Fortress of Narzod 3D

For developers only: players just need `nz3d.img` from the Releases page.
Réservé aux développeurs : les joueurs n'ont besoin que de `nz3d.img` (page *Releases*).

## PiTrex image / image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal)) and an
`arm-none-eabi` GCC (xPack 14.2 was used).
Il faut le SDK bare-metal du PiTrex de Malban et un GCC `arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> nz3d.img
```

The checksum of each released `nz3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
L'empreinte de chaque `nz3d.img` publié est dans le CHANGELOG.

## Layout / organisation

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the presentation / l'émulateur, la capture, couleurs et relief, la présentation |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the SD card / le pilote de la roue, le menu, la mire, la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / simulateurs PC |
| `docs/notes-techniques.fr.txt` | detailed development log (French) / journal de développement détaillé |
| `docs/alt-logos/` | the two other “3D” logo animations, to put in place of `core/intro.c` / les deux autres logos 3D |

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt.
