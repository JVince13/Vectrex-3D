# Building Stevedore (color) / Compiler Stevedore (color)

For developers only: players just need `stcolor.img`.
Réservé aux développeurs : les joueurs n'ont besoin que de `stcolor.img`.

## PiTrex image / image PiTrex

Needs Malban's PiTrex bare-metal SDK
([pitrex-baremetal](https://github.com/malbanGit/pitrex-baremetal), with
`MAKE_IMAGE` and `SERIAL_TRANSFER` commented out in its `Rules.mk`) and an
`arm-none-eabi` GCC (xPack 14.2 was used).
Il faut le SDK bare-metal du PiTrex de Malban et un GCC `arm-none-eabi`.

```
cd platform/pitrex
make PITREX_SDK=/path/to/pitrex-baremetal BUILD_FOR=zero2     # -> stcolor.img (solved level: outer walls blink)
make PITREX_SDK=/path/to/pitrex-baremetal BUILD_FOR=zero2 FX=-DSOLVED_FX=0   # solved level: just held 3 s
make PITREX_SDK=/path/to/pitrex-baremetal BUILD_FOR=zero2 FX=-DSOLVED_FX=1   # solved level: a sparkler runs along the outer walls
```

## Layout / organisation

| folder | content |
|---|---|
| `core/` | `intro.c`: the "in COLOR" page; the emulator (from *vecx*), the capture and colouring of the game's vectors / l'émulateur, la capture et la coloration |
| `platform/pitrex/` | the wheel driver, the menu, the test pattern, the SD card / le pilote de la roue, le menu, la mire, la carte SD |
| `host/` | PC simulators used for the measurements / simulateurs PC |

## How the objects are recognised / reconnaissance des objets

Nothing depends on addresses inside the cartridge, so any build of the game
works: the four shape tables (player cross, box, target cross, wall square)
are found by their bytes; each time the game reads the first byte of one of
them, the next vectors belong to that kind of object. Strings come from the
system ROM's `Print_Str`. A box whose square holds a target's centre is
"home" and turns green. 64K / 128K images switch their two 32K halves with
the VIA's PB6 line, as on a VecFever / VecMulti.

Never add a ROM (game or console) to the repository. / N'ajoutez jamais de ROM au dépôt.
