# Building Polar Rescue (in 3D) — Compiler Polar Rescue (in 3D)

For developers only: players just need `pr3d.img` from the Releases page.
Cette page s'adresse aux développeurs. Pour jouer, `pr3d.img`, disponible sur la page *Releases*, suffit.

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
make PITREX_SDK=/path/to/pitrex-baremetal      # -> pr3d.img
```

The checksum of each released `pr3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
La somme de contrôle de chaque `pr3d.img` publié figure dans le CHANGELOG.

## Layout / Organisation des dossiers

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the title page / l'émulateur (dérivé de *vecx*), la capture des tracés du jeu, leurs couleurs et leur profondeur, la page de titre |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the log, the SD card / le pilotage de la roue, le menu, la mire, le journal, les accès à la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / les simulateurs sur PC utilisés pour les mesures |
| `docs/ROM-MAP.md` | what the port relies on in the cartridge (drawing sites, objects) / les éléments de la cartouche sur lesquels s'appuie l'adaptation |
| `tools/` | a small 6809 disassembler, a probe of the system ROM routines and a tracer that links each vector to the cartridge address that drew it / un petit désassembleur 6809, un outil d'analyse des routines de la ROM système, et un autre qui associe chaque trait à l'instruction qui le dessine |

The common parts (driver, renderer) are those of *Star Hawk (in 3D)*
0.9 (themselves *Star Ship (in 3D)* 0.9's); only the game-specific part of `core/ww3d.c` differs.
Le pilotage de la roue et le rendu sont ceux de *Star Hawk (in 3D)* 0.9 ; seule la partie de
`core/ww3d.c` propre au jeu est différente.

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt, qu'il s'agisse d'un jeu ou de la console.
