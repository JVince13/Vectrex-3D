# Web Wars 3D/Web Warp 3D

**Stereoscopic 3D and color for the Vectrex, from the original, unmodified cartridge.**

*Lisez-moi en français : [LISEZMOI.md](LISEZMOI.md)*

> Version 0.9 · free, non-commercial · GPL v3 · provided as is, without warranty (see [Disclaimer](#disclaimer))

## What it is

*Web Warp* (GCE, 1983) is a flat, black-and-white Vectrex game: the Hawk King
runs round the rim of a spider's web, catches the creatures that come out of
its centre and brings them home to the trophy room. This program plays **your
own copy of the cartridge, without changing a single byte**, inside an emulated
Vectrex on a PiTrex, and redraws everything it shows through the **3D Imager**
headset (with its *Narrow Escape* color wheel): **in relief**, with a different
picture for each eye, and **in color**.

The game itself is unchanged: same waves, same speed, same controls, same
sound. Only the picture is new.

## What you need

- **A Vectrex** with the **3D Imager** (the original GCE headset) on controller
  port 2, and a joystick on port 1. Its spinning **color wheel is the one of
  *Narrow Escape***: blue, green and red filters, turning in front of the
  screen. It is the only wheel this program drives.
- **A PiTrex** (OmberTech) with a **Raspberry Pi Zero 2 W** and Malban's SD card
  (the one with the PiTrex menu, folder `piZero2/`).
- **Your own image of the cartridge**, sold under two names: ***Web Wars***
  (8192 bytes, CRC32 `2EE20103`) or ***Web Warp*** (CRC32 `521107C3`). The two
  images differ by a single byte, the last letter of the title: same game,
  same 3D. It is **not provided**: you must own the game. When both are on the
  card, *Web Wars* is taken.
- The Vectrex system ROM is read from Malban's emulator already on the SD card;
  nothing else to add.

## Installation

Download `WEBWARP3D_PiTrex_v0.9.0.zip` from the
[Releases page](https://github.com/JVince13/vectrex-3D/releases) (it contains
`ww3d.img`), then:

1. Copy your *Web Wars* or *Web Warp* image into the **`vectrex`** folder of
   the SD card. Any file name will do (for example `webwars.bin`, `.bin` or
   `.vec`): the program recognises the game by its content. The title page
   shows the title read from your cartridge; `ww3drom.txt` says which one was
   taken.
2. The PiTrex menu cannot take a new entry, so the game takes the place of an
   existing one: **GS BASIC** (`gsbasic.img`), for example, or any other
   program of the same group of the menu (the computer icon) that is not a
   game, such as **VTERM** (`vterm.img`). For GS BASIC:
   - rename `piZero2/gsbasic.img` to `gsbasic.img.bak`;
   - copy `ww3d.img` into `piZero2/` and rename it `gsbasic.img`.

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
4. Wheel timing: while there is no `ww3d.ini`, the program takes the timing of
   *Hyperchase 3D* (`hc3d.ini`), else of *Pole Position 3D* (`pp3d.ini`), else
   of *Fortress of Narzod 3D* (`nz3d.ini`) if one is on the card: same headset,
   same wheel. Otherwise use the test pattern below.

If a message stays on the screen instead:

| message | meaning |
|---|---|
| `NO ROM` | no *Web Wars* or *Web Warp* image found in `vectrex/` |
| `UNKNOWN ROM VERSION` | it is the game, but a version the program does not know |
| `NO SYSTEM ROM` | Malban's emulator is missing from `piZero2/` (or put the system ROM in `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | a system ROM was found, but not the expected one |

The last line, `SEE WW3DROM.TXT`, points to the file `ww3drom.txt` written on
the SD card: it lists the files that were read and why they were rejected.

## Playing

- The wheel spins up while the cartridge's title page is shown (WEB WARP and
  its copyright line, read from your cartridge); its tune starts once the
  wheel is steady. Then the presentation: *in 3D* (the logo comes towards
  you, its back face is born at the centre and comes to its place, a red
  edging runs round the 3 and the D) and *AND IN COLOR* (the letters turn,
  with a shine and a spark).
- Any button skips the presentation.
- **The COLORS page**, once you have delivered the 20 creatures in one and the
  same game (see [Colors](#colors)): after the presentation, the number of the
  color combination and a preview: the game's web in miniature, the hawk and an enemy
  drone, the hawk and the drone as the game draws them (read from your
  cartridge).
  Joystick **up / down** to change, **button 4** to start. It shows the
  combination chosen last. Once the choice is open, any button (4 too)
  skipping the presentation leads to the COLORS page, where button 4 starts
  the game at once; and at the end of a game, after the title, the COLORS
  page comes straight away, without the presentation. The COLORS page comes
  before the game's own PLAYER page.
- **In the game:** the original controls.
- **Buttons 1 and 2 together** (press both, then release): pause and settings
  menu. A button 1 or 2 pressed alone still goes to the game (held back for
  about a tenth of a second, to see whether the other one follows).
- **All four buttons together:** back to the PiTrex menu.
- **Without the headset:** after 4 seconds the normal game starts, in 2D.

### Colors

| | combination 1 (the start) |
|---|---|
| the web | blue |
| the hawk, the creatures, the door | green |
| the enemies | red |

Shots are the color of who fires them; an explosion is the color of what
explodes. The texts at the top (score, hawks left) are the enemies' color,
SPEED the hawk's; the PLAYER page, END and GAME OVER are blue.

**Six combinations** of (web, hawk, enemies):

| | web | hawk | enemies |
|---|---|---|---|
| 1 | blue | green | red |
| 2 | green | red | blue |
| 3 | red | blue | green |
| 4 | blue | red | green |
| 5 | green | blue | red |
| 6 | red | green | blue |

The colors never change by themselves. **Deliver the 20 creatures in one and
the same game** and the choice opens, for good: 3 seconds after the 20th
trophy shows in the trophy room, it is written to `ww3d.ini` (the picture
goes black for about a tenth of a second, the game is paused there anyway),
so it is kept even if you switch off before the end of the game. As you
leave the trophy room, the game pauses on the COLORS page: choose, then
**button 4** takes the game up again where it was, in the new colors. The
COLORS page then also comes before each following game. The 20th creature
counts once it has gone through the door of the trophy room and the room
shows the 20 trophies. Once open, the choice is open for good, for every
game that follows, alone or for two, whichever player opened it. In a game for two, each player
must deliver his own 20 creatures (the two players' are not added together);
the settings (colors, relief, convergence, wheel timing) are the same for
both players.

To close the choice again (to try it once more), put `0` on the 5th line of
`ww3d.ini` (`20` there means open); the number of creatures needed cannot be
changed.

**The trophy room:** 20 trophies in 20 strong colors (the three base colors
and 17 mixtures of two of them, all round the color circle: no white, no
pastel), at full brightness. Each trophy keeps its color for the whole game;
from one game to the next they are dealt again at random among 256 rooms
worked out in advance: the mixtures near the centre of the screen, the three
base colors in the farthest corners, neighbours always of distant hues, and
each color of the wheel loaded in proportion to the time it has in a turn.
The arrival is a tunnel in rainbow colors. "TROPHY ROOM" shows in blue for the
first 3 seconds, then leaves its time to the trophies.

### The settings menu

```
              CONV 0
            -  3D 8  +
            ▮▮▮▮▮▮▮▮▯▯
```

| control | setting |
|---|---|
| joystick **left / right** | **relief**, 0 to 10 |
| joystick **up / down** | **convergence**, −5 to +5 |
| **button 3** | the **test pattern** (color timing) |
| **button 2** | write the log `ww3dlog.txt` (the last 55 seconds of the wheel's timing), to report a color problem |
| **button 4** | keep and save the settings, resume |
| **button 1** | cancel the changes, resume |
| buttons **1 + 2** | nothing (the menu stays open) |

The paused picture shows each change immediately. Settings are saved in
`ww3d.ini` on the SD card.

## The 3D settings

### Relief (0 to 10)

The strength of the 3D effect. **0** = no relief (colors only), **8** = the
setting by default, **10** = the strongest. The whole picture is
one cone: the centre of the web is the farthest, behind the screen, and the
rim comes towards you, the same in every direction; the hawk, the creatures
and the enemies lie at the depth of the part of the web they cover. Lower it
if your eyes tire or if you see double images.

### Convergence (−5 to +5)

Moves the **whole scene closer or further**, without changing the relief
itself. **0**: as designed. **Positive** (joystick up): the scene goes
**behind** the screen, usually the most comfortable. **Negative** (joystick
down): the scene comes **towards you**, more spectacular but more tiring. The
texts and the trophy room stay on the glass. **If your eyes tire, try +2 or
+3.**

### The test pattern

The colors must be drawn exactly while the right filter passes in front of the
screen. If not, lines get **colored fringes**. The test pattern lets you fix
it by eye: open the menu (**buttons 1 + 2**), then **button 3**; button 3
again to leave.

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
   joystick **up / down** until each bar is a **single pure color**, with no
   fringe of another color on its edges and no bar missing.
2. **Close your right eye.** The left eye reads `L x.x (CLOSE R)`. Same thing
   with the joystick **left / right**.
3. Stay **in the middle** of the range where all the bars are pure. **Button
   4** saves, **button 1** cancels.

It is usually done once. Do it again if the colors bleed.

## Credits

- **Jerome V. (J.Vince)**: idea, art direction (colors, relief, presentation,
  trophy room, COLORS page), code, all the tests on the console, every
  decision.
- **Malban**: the PiTrex bare-metal SDK, the text routine, the emulator whose
  system ROM is used, and many examples.
- **OmberTech**: the PiTrex hardware.
- **Valavan Manohararajah**: *vecx*, the Vectrex emulator at the heart of this
  program.
- **Fred Taft**: the disassembly of *Narrow Escape*, which explains how the
  3D Imager's wheel is driven.
- **GCE / Milton Bradley**: the Vectrex, the 3D Imager, *Narrow Escape* and
  *Web Warp*.
- **Madtronix**: for bringing the 3D Imager back.
- The authors of the libraries included in Malban's SDK, and the xPack project
  (ARM compiler).
- The same author's other PiTrex 3D projects (*Fortress of Narzod 3D*,
  *Hyperchase 3D*, *Pole Position 3D*, *Star Ship 3D*), with which the wheel
  driver, the logo animation, the settings menu, the convergence and the
  signature are shared.
- Everyone in the Vectrex community who keeps this machine alive.

## Rights

A free, non-commercial fan project, **not affiliated** with GCE, Milton
Bradley or any owner of rights in the Vectrex or its games. It contains
**neither the game's ROM nor the console's**; the texts of the title page are
read from your own ROM. *Web Warp* and the Vectrex system ROM belong to their
owners: **never share them here.**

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
