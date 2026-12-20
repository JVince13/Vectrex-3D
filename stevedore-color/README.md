# Stevedore (color)

**Color for the Vectrex, from the original, unmodified cartridge.**

*Lisez-moi en français : [LISEZMOI.md](LISEZMOI.md)*

> Version 0.9 · free, non-commercial · GPL v3 · provided as is, without warranty (see [Disclaimer](#disclaimer))

## What it is

*Stevedore* (Graham Toal, 2020) is a modern homebrew Vectrex game: *Sokoban*
in black and white. The stevedore pushes the crates onto the marked
places of the warehouse. This program plays **your own copy of the cartridge,
without changing a single byte**, inside an emulated Vectrex on a PiTrex, and
redraws everything it shows **in color** through the **3D Imager** headset (with
its *Narrow Escape* color wheel). There is no relief here: both eyes see the
same flat picture, in color.

The game itself is unchanged: same levels, same controls, same sound.

## What you need

- **A Vectrex** with the **3D Imager** (the original GCE headset) on controller
  port 2, and a joystick on port 1. Its spinning **color wheel is the one of
  *Narrow Escape***: blue, green and red filters, turning in front of the
  screen. It is the only wheel this program drives.
- **A PiTrex** (OmberTech) with a **Raspberry Pi Zero 2 W** and Malban's SD card
  (the one with the PiTrex menu, folder `piZero2/`).
- **Your own image of *Stevedore***. Any build will do: the original 32K
  cartridge (*Microban* set, version 1.1, the one built by Graham Toal's
  makefile), or a 64K / 128K image with two banks switched by PB6 (such as the
  StevedoreMX images, with a *Microban* I to V menu). It is **not provided**
  here.
- The Vectrex system ROM is read from Malban's emulator already on the SD card;
  nothing else to add.

## Installation

Download `STEVEDORECOLOR_PiTrex_v0.9.0.zip` from the
[Releases page](https://github.com/JVince13/vectrex-3D/releases) (it contains
`stcolor.img`), then:

1. Copy your *Stevedore* image into the **`vectrex`** folder of the SD card.
   Any file name will do (for example `stevedore.bin`): the program recognises
   the game by its content.
2. The PiTrex menu cannot take a new entry, so the game takes the place of an
   existing one: **GS BASIC** (`gsbasic.img`), for example, or any other
   program of the same group of the menu (the computer icon) that is not a
   game, such as **VTERM** (`vterm.img`). For GS BASIC:
   - rename `piZero2/gsbasic.img` to `gsbasic.img.bak`;
   - copy `stcolor.img` into `piZero2/` and rename it `gsbasic.img`.

   For another entry, do the same with its file name. To go back, put the old
   file back. Nothing else on the card is touched.

   Why these entries? The PiTrex menu only starts programs under the file
   name of one of its entries, and none can be added, so the game must borrow
   one. GS BASIC and VTERM are tools, not games: the games of the menu are
   their authors' work and are left alone. To keep several of these games on
   the card, keep each `.img` under its own name in `piZero2/` and copy the one
   you want to play over the borrowed entry (the settings of each game stay
   in its own `.ini`). The menu label does not change: it still reads
   "GS BASIC" (or the name of the entry borrowed).
3. Start the PiTrex and choose **GS BASIC** (or the entry borrowed) in its
   menu.
4. Wheel timing: while there is no `stcolor.ini`, the program takes the timing
   of another game of this series if it is on the card (`hc3d.ini`,
   `nz3d.ini`, `ss3d.ini`, `pp3d.ini`, `sh3d.ini`, `ww3d.ini`): same headset,
   same wheel. Otherwise use the test pattern below.

If a message stays on the screen instead:

| message | meaning |
|---|---|
| `STEVEDORE ROM MISSING` | no *Stevedore* image found in `vectrex/` |
| `UNKNOWN ROM VERSION` | a file was found, but the program does not recognise it |
| `SYSTEM ROM MISSING` | Malban's emulator is missing from `piZero2/` (or put the system ROM in `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | a system ROM was found, but not the expected one |

The last line, `SEE STCOLROM.TXT`, points to the file `stcolrom.txt` written
on the SD card: it lists the files that were read.

## Playing

- The wheel spins up, the cartridge's title page appears, then the
  presentation (*in color*): IN, then COLOR letter by letter, each letter in
  its own color of the wheel; the letters rise and fall back one after the
  other, a shine sweeps the word, then **GAME BY G. TOAL** and **COLOR BY
  J.VINCE** are written under it. Any button skips the presentation. Then the
  game goes on.
- **In the game:** the original controls: the **joystick** moves the stevedore;
  **button 1** restarts the level, **button 2** goes to the next one;
  **buttons 3 + 4** show the solution. On a StevedoreMX image, **buttons
  1 + 4** go back to its menu.
- **A solved level** stays on the screen 4.5 seconds before WELL DONE: after
  1 second, its outer walls go off three times for half a second (at 1 s, 2 s
  and 3 s), then stay on to the end.
- **Buttons 1 and 2 together** (press both, then release): pause and settings
  menu. A button 1 or 2 pressed alone still goes to the game (it is held back
  for a tenth of a second, to see whether the other one follows).
- **All four buttons together:** back to the PiTrex menu.
- **Without the headset:** after 4 seconds the normal game starts, in 2D.

### Colors

The Stevedore cross red; crates blue; the crosses on the floor (where the crates go)
green; a crate on its cross turns green; walls yellow; texts spread over red,
green and blue.

### The settings menu

| control | setting |
|---|---|
| **button 3** | the **test pattern** (color timing) |
| **button 4** | keep and save the settings, resume |
| **button 1** | cancel the changes, resume |
| buttons **1 + 2** | nothing (the menu stays open) |

Settings are saved in `stcolor.ini` on the SD card.

### The test pattern

The colors must be drawn exactly while the right filter passes in front of the
screen. If not, lines get **colored fringes**. The test pattern lets you fix it
by eye: open the menu (**buttons 1 + 2**), then **button 3**; button 3 again to
leave.

Each eye sees **three groups of 2 x 3 bars**: for each of its colors (blue,
green, red), a group of three bars at the very **start** of the color and a
group of three at its very **end**, side by side. Drawn at the very edges of
their color, any timing error shows at once: a trace of the color before on
the first group, of the color after on the second. This is also why they
change color as soon as you move your head up or down: the edge between two
filters crosses the screen progressively. Adjust with your head in your usual
playing position; in the game, no line is drawn that close to the edges.

The test pattern runs at **the game's own wheel speed**.

1. **Close your left eye.** The right eye reads `R x.x (CLOSE L)`. Move the
   joystick **up / down** until each bar is a **single pure color**, with no
   fringe of another color on its edges and no bar missing.
2. **Close your right eye.** The left eye reads `L x.x (CLOSE R)`. Same thing
   with the joystick **left / right**.
3. Stay **in the middle** of the range where all the bars are pure. **Button
   4** saves, **button 1** cancels.

It is usually done once. Do it again if the colors bleed.

## Credits

- **Graham Toal**: *Stevedore*, the game. This color version is published with
  his agreement.
- **David W. Skinner**: the *Microban* levels.
- **Hiroyuki Imabayashi**: *Sokoban* (Thinking Rabbit, 1982), the original
  game.
- **Jerome V. (J.Vince)**: idea, art direction (colors, presentation), code,
  every decision.
- **Malban**: the PiTrex bare-metal SDK, the text routine, the emulator whose
  system ROM is used, and many examples.
- **OmberTech**: the PiTrex hardware.
- **Valavan Manohararajah**: *vecx*, the Vectrex emulator at the heart of this
  program.
- **Fred Taft**: the disassembly of *Narrow Escape*, which explains how the
  3D Imager's wheel is driven.
- **GCE / Milton Bradley**: the Vectrex, the 3D Imager and *Narrow Escape*.
- **Madtronix**: for bringing the 3D Imager back.
- The authors of the libraries included in Malban's SDK, and the xPack project
  (ARM compiler).
- The same author's earlier PiTrex 3D projects (*Hyperchase (in 3D)* and the
  others of this series), from which the wheel driver, the presentation and
  the settings menu come.
- Everyone in the Vectrex community who keeps this machine alive.

## Rights

A free, non-commercial fan project, made **with Graham Toal's agreement**;
**not affiliated** with GCE, Milton Bradley or any owner of rights in the
Vectrex or its games. It contains
**neither the game's ROM nor the console's**. *Stevedore* belongs to its
author and the Vectrex system ROM to its owners: **never share them here.**

Code: Copyright © 2026 Jerome V. (J.Vince), **GNU GPL version 3 or later**
([LICENSE](../LICENSE)). The emulator core comes from *vecx* (GPL v3). To build
the program yourself: [docs/BUILDING.md](docs/BUILDING.md).

## Disclaimer

This program is provided **“as is”, without warranty of any kind**, express or
implied, including but not limited to the warranties of merchantability,
fitness for a particular purpose and non-infringement. It may still contain
bugs. **You use it at your own risk.** In no event shall the author or the
contributors be liable for any claim, damage or other liability, including any
damage to your console, your 3D Imager, your PiTrex, your SD card or its data,
arising from the use of this program or the inability to use it. See sections
15 and 16 of the [GNU GPL](../LICENSE).
