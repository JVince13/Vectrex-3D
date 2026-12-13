# Star Trek 3D/Star Ship 3D

**Stereoscopic relief and colors for the Vectrex, from the original, unmodified cartridge.**

*Lisez-moi en français : [LISEZMOI.md](LISEZMOI.md)*

> Version 0.9 · free, non-commercial · GPL v3 · provided as is, without warranty (see [Disclaimer](#disclaimer))

## What it is

*Star Ship* (GCE, 1982) is a black-and-white, flat Vectrex space combat game
seen from the cockpit. The same game was also sold as *Star Trek: The Motion
Picture*: this program plays either cartridge (see below). This program plays **your own copy of the cartridge,
without changing a single byte**, in a Vectrex emulated on a PiTrex, and draws
everything it shows again through the **3D Imager** headset (with its *Narrow
Escape* color wheel): **in relief**, with a different picture for each eye,
and **in color**, mixed colors included (yellow, magenta, cyan, sky blue,
white).

The game itself is unchanged: same sectors, same speed, same controls, same
sound. Only the picture is new.

## What you need

- **A Vectrex** with the **3D Imager** (the original GCE headset) in
  controller port 2, and a controller in port 1. Its **color wheel is the one
  of *Narrow Escape***: blue, green and red filters spinning in front of the
  screen. It is the only wheel this program drives.
- **A PiTrex** (OmberTech) with a **Raspberry Pi Zero 2 W** and Malban's SD card
  (the one with the PiTrex menu, folder `piZero2/`).
- **Your own image of the cartridge**, in one of the three versions the
  program knows (4096 bytes each). It is **not provided**: you must own the
  game.

  | version | title on the console | CRC32 |
  |---|---|---|
  | *Star Trek: The Motion Picture* (the usual image) | STAR TREK - THE GAME | `3768D8C3` |
  | *Star Trek: The Motion Picture* (the other image, "[a1]") | STAR TREK | `563F846B` |
  | *Star Ship* | STAR SHIP | `7967A8CB` |

  The usual *Star Trek* image is another build of the program (the same game,
  its code moved): it has its own map of addresses in the port. The "[a1]"
  image is *Star Ship*'s program under another title. Other images found
  under that name (an over-dump damaged by a text transfer, a bad dump, a
  controller hack) are not accepted.
- The Vectrex system ROM is read from Malban's emulator already on the SD card;
  nothing else to add.

## Installation

Download `STARTREK3D_STARSHIP3D_PiTrex_v0.9.0.zip` from the
[Releases](https://github.com/JVince13/vectrex-3D/releases) page (it holds
`ss3d.img`), then:

1. Copy your image into the **`vectrex`** folder of the SD card. Its name
   does not matter (for example `starship.bin` or `startrek.bin`, `.bin` or
   `.vec`): the program recognizes the game and its version by its content.
   If several versions are there, it takes **Star Trek** first (the usual
   image, then the "[a1]" one), then *Star Ship*. The presentation and the
   title page show the title of the cartridge used; `ss3drom.txt` names it.
2. The PiTrex menu cannot take a new entry, so the game takes the place of an
   existing one: **GS BASIC** (`gsbasic.img`), for example, or any other
   program of the same group of the menu (the computer icon) that is not a
   game, such as **VTERM** (`vterm.img`). For GS BASIC:
   - rename `piZero2/gsbasic.img` to `gsbasic.img.bak`;
   - copy `ss3d.img` into `piZero2/` and rename it `gsbasic.img`.

   For another entry, do the same with its file name. To go back, put the old
   file back. Nothing else on the card is touched.

   Why these entries? The PiTrex menu only starts programs under the file
   name of one of its entries, and none can be added, so the game must borrow
   one. GS BASIC and VTERM are tools, not games: the games of the menu are
   their authors' work and are left alone. To keep several 3D games on the
   card, keep each `.img` under its own name in `piZero2/` and copy the one
   you want to play over the borrowed entry (the settings of each game stay
   in its own `.ini`). The menu label does not change: it still reads
   "GS BASIC" (or the name of the entry borrowed).
3. Start the PiTrex and choose **GS BASIC** (or the entry borrowed) in its
   menu.
4. Wheel timing: as long as there is no `ss3d.ini`, the program takes the one
   of *Pole Position 3D* (`pp3d.ini`), else *Hyperchase 3D* (`hc3d.ini`)
   or *Fortress of Narzod 3D* (`nz3d.ini`) if it is on the card: same headset, same wheel. Otherwise, use the test pattern
   below.

If a message stays on the screen:

| message | meaning |
|---|---|
| `NO ROM` | no *Star Ship* or *Star Trek* image found in `vectrex/` |
| `UNKNOWN ROM VERSION` | it is the game, but a version the program does not know |
| `NO SYSTEM ROM` | Malban's emulator is missing from `piZero2/` (or put the system ROM in `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | a system ROM was found, but not the expected one |

The last line, `SEE SS3DROM.TXT`, points to the file `ss3drom.txt` written on
the SD card: it lists the files read and why they were refused.

## Playing

- The wheel comes up to speed while the cartridge's title page is shown; its
  tune starts once the wheel is steady. Then the presentation (*in 3D… and in
  color*, signed "3D BY J.VINCE"), then the cartridge's PLAYER / GAME page and
  the game. Any button skips the presentation.
- **In the game:** the original controls: joystick to steer, **button 1**
  pause (*Star Ship* and the "[a1]" image only: the usual *Star Trek* image
  has no pause, button 1 does nothing there), **button 2** docking with the supply ship, **button 3** shield,
  **button 4** lasers.
- **Buttons 1 and 2 together** (press both, then let go), even with the shield
  or the lasers held: pause and settings menu. Button 1 or 2 alone always goes
  to the game (held back about a tenth of a second, to see whether the other
  follows). The shield and the lasers are never held back.
- **All four buttons together:** back to the PiTrex menu.
- **Without the headset:** after 4 seconds, the normal game starts, in 2D.

### Colors

- **Stars:** white, at the back; about a third on a plane a little forward.
- **Your ship:** sight yellow; lasers white; broken screen when you are hit,
  white; docking beam yellow.
- **Energy gauges** (shield, fire): blue, yellow from half, red from a
  quarter.
- **Enemy ships:** one color per shape and per sector, **drawn at random when
  each sector begins** among red, green, blue, magenta and cyan. In a sector,
  all ships of the same shape have the same color, and the two shapes **never
  share a color of the wheel** (red / green, red / blue, red / cyan,
  green / blue, green / magenta). Their **missiles always have the color of
  the ship that fired them**.
- **Supply ship:** green; its moving door and the refuelling beams, yellow.
- **Black hole** (the concentric squares leading to the flagship): sky blue,
  flat on a single plane, as in 2D.
- **Enemy flagship:** its base takes a strong color **drawn at random** (red,
  blue, magenta or cyan), which it **keeps until it is shot down** in the
  current game; the next one takes another color; its three isosceles triangles (one central, one on each wing)
  stay white; its rear reactor (the circle and the turning star lines) stays
  yellow. **Its mines**: each in a strong color drawn at random (red, green,
  blue, yellow, magenta, cyan or white).
- An explosion keeps the color of what explodes.
- **Texts:** score green; ships left blue; READY CAPTAIN, SECTOR, REPLAY and
  PAUSE printed as the console prints them, in **sky blue**: they are thus
  printed in the blue sector and in the green one, twice per turn instead of
  once (in blue alone they looked switched off), the wheel held at 22 turns a
  second while they are alone on the screen; on the PLAYER / GAME page, the
  words blue and the numbers green.

### The settings menu

```
              -  3D 8  +
                CONV 0
```

| control | setting |
|---|---|
| joystick **left / right** | **relief**, 0 to 10 |
| joystick **up / down** | **convergence**, −5 to +5 |
| **button 3** | the **test pattern** (color timing) |
| **button 2** | writes the log `ss3dlog.txt` (the last seconds of the wheel timing), to report a color fault |
| **button 4** | keep and save the settings, resume |
| **button 1** | cancel the changes, resume |
| buttons **1 + 2** | nothing (the menu stays open) |

The paused picture shows each change at once. The settings are saved in
`ss3d.ini` on the SD card.

## The 3D settings

### Relief (0 to 10)

The strength of the 3D effect, set to that of *Fortress of Narzod 3D*.
**0** = no relief (colors only), **8** = the setting the game was tuned for,
**10** = the strongest. The relief comes from the game's zooms: an enemy grows
as it comes nearer, which gives its depth. It appears far back, crosses the
screen halfway through its approach and comes out of it when it rushes at
you. The **sight**, on the cockpit window, is always the nearest thing; the
**stars** are at the very back (a third a little forward).

### Convergence (−5 to +5)

Moves **the whole scene at once**, forward or back, without changing the
relief itself. **0**: as designed. **Positive** (joystick up): the scene goes
**behind** the screen, usually the most restful. **Negative** (joystick down):
the scene comes **towards you**, more spectacular but more tiring. The panel
and the messages stay on the glass. **If your eyes tire, try +2 or +3.**

### The test pattern

Colors must be drawn exactly while the right filter is in front of the screen.
Otherwise, lines get **colored fringes**. The test pattern lets you correct it
by eye: open the menu (**buttons 1 + 2**), then **button 3**; button 3 again to
leave it.

Each eye sees **three groups of 2 x 3 bars**: for each of its colors (blue,
green, red), a group of three bars at the very **start** of the color and a
group of three at its very **end**, side by side.

**Why more bars than before:** the bars used to be drawn in the middle of
their color, where there is a wide margin: they stayed pure even with the
timing well off, so the test pattern could not show a small error. Drawn at
the very edges of their color, any error shows at once: a trace of the color
before on the first group, of the color after on the second. This is also
why they change color as soon as you move your head up or down: the edge
between two filters crosses the screen progressively. Adjust with your head
in your usual playing position; in the game, no line is drawn that close to
the edges, so moving your head does not change the game's colors.

The test pattern now runs at **the game's own wheel speed**: the timing is an
angle of the wheel, but the delays it makes up for are times, so a setting
found at another speed did not fit the game.

1. **Close your left eye.** The right eye reads `R x.x (CLOSE L)`. Move the
   joystick **up / down** until each bar is **a single pure color**, with no
   fringe of another color on its edges and no bar missing.
2. **Close your right eye.** The left eye reads `L x.x (CLOSE R)`. The same
   with the joystick **left / right**.
3. Stay **in the middle** of the range where all the bars are pure.
   **Button 4** saves, **button 1** cancels.

Usually this is done once. Do it again if colors bleed.

## Credits

- **Jerome V. (J.Vince)**: the idea, the art direction (colors, relief,
  presentation), the code, all the tests on the console, every decision.
- **Malban**: the PiTrex bare-metal SDK, the text routine, the emulator the
  system ROM is taken from, and many examples.
- **OmberTech**: the PiTrex hardware.
- **Valavan Manohararajah**: *vecx*, the Vectrex emulator at the heart of this
  program.
- **Fred Taft**: the disassembly of *Narrow Escape*, which explains how the 3D
  Imager wheel is driven.
- **GCE / Milton Bradley**: the Vectrex, the 3D Imager, *Narrow Escape* and
  *Star Ship*.
- **Madtronix**: for bringing the 3D Imager back to life.
- The authors of the libraries included in Malban's SDK, and the xPack project
  (ARM compiler).
- The same author's other PiTrex 3D projects (*Pole Position 3D*, *Hyperchase
  3D*, *Fortress of Narzod 3D*), where the wheel driver, the
  presentation, the settings menu and the signature come from.
- The whole Vectrex community that keeps this machine alive.

## Rights

A free, non-commercial fan project, **not affiliated** with GCE, Milton Bradley,
Paramount or any rights holder of the Vectrex or its games. It holds **neither the game
ROM nor the console's**; the title page's texts are read from your own ROM.
*Star Ship*, *Star Trek: The Motion Picture* and the Vectrex system ROM belong to their rights holders: **never
share them here.**

Code: Copyright © 2026 Jerome V. (J.Vince), **GNU GPL version 3 or later**
([LICENSE](../LICENSE)). The emulator's core comes from *vecx* (GPL v3). To
build the program yourself: [docs/BUILDING.md](docs/BUILDING.md).

## Disclaimer

This program is provided **"as is", without warranty of any kind**, express or
implied, including the warranties of merchantability, fitness for a particular
purpose and non-infringement. It may still contain faults. **You use it at
your own risk.** In no event shall the author or contributors be liable for
any claim, damage or other liability, including damage to your console, your
3D Imager, your PiTrex, your SD card or its data, arising from the use of or
inability to use this program. See sections 15 and 16 of the
[GNU GPL](../LICENSE).
