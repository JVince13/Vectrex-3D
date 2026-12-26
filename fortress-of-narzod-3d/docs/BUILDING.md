# Building Fortress of Narzod (in 3D) / Compiler Fortress of Narzod (in 3D)

For developers only: players just need `nz3d.img` from the Releases page.
Cette page s'adresse aux développeurs. Pour jouer, `nz3d.img`, disponible sur la page *Releases*, suffit.

## PiTrex image / Image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal)) and an
`arm-none-eabi` GCC (xPack 14.2 was used).
Prérequis : le SDK « bare metal » du PiTrex, de Malban, et le compilateur GCC
`arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal      # -> nz3d.img
```

The checksum of each released `nz3d.img` is in [CHANGELOG.md](../CHANGELOG.md).
La somme de contrôle de chaque `nz3d.img` publié figure dans le CHANGELOG.

## Layout / Organisation des dossiers

| folder | content |
|---|---|
| `core/` | the emulator (from *vecx*), the capture of the game's vectors, colors and depth, the title page / l'émulateur (dérivé de *vecx*), la capture des tracés du jeu, leurs couleurs et leur profondeur, la page de titre |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the SD card / le pilotage de la roue, le menu, la mire, les accès à la carte SD |
| `host/` | PC simulators used for the measurements (see [host/README.md](../host/README.md)) / les simulateurs sur PC utilisés pour les mesures |


Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt, qu'il s'agisse d'un jeu ou de la console.
