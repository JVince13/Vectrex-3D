# Pole Position 3D

**Stereoscopic 3D and color for the Vectrex, from the original, unmodified cartridge.**

*Lisez-moi en français : [LISEZMOI.md](LISEZMOI.md)*

> Version 0.9 · free, non-commercial · GPL v3 · provided as is, without warranty (see [Disclaimer](#disclaimer))

## What it is

*Pole Position* (GCE, 1983, under license from Namco) is a flat,
black-and-white Vectrex racing game. This program plays **your own copy of the
cartridge, without changing a single byte**, inside an emulated Vectrex on a
PiTrex, and redraws everything it shows through the **3D Imager** headset
(with its *Narrow Escape* color wheel): **in relief**, with a different picture
for each eye, and **in color**, including mixed colors (yellow, orange, violet,
sky blue, rose, white).

The game itself is unchanged: same circuit, same speed, same controls, same
sound. Only the picture is new.

## What you need

- **A Vectrex** with the **3D Imager** (the original GCE headset) on controller
  port 2, and a joystick on port 1. Its spinning **color wheel is the one of
  *Narrow Escape***: blue, green and red filters, turning in front of the
  screen. It is the only wheel this program drives.
- **A PiTrex** (OmberTech) with a **Raspberry Pi Zero 2 W** and Malban's SD card
  (the one with the PiTrex menu, folder `piZero2/`).
- **Your own image of the *Pole Position* cartridge** (8192 bytes, CRC32
  `C10F37D8`). It is **not provided**: you must own the game.
- The Vectrex system ROM is read from Malban's emulator already on the SD card;
  nothing else to add.

## Installation

Download `POLEPOSITION3D_PiTrex_v0.9.1.zip` from the
[Releases page](https://github.com/JVince13/vectrex-3D/releases) (it contains
`pp3d.img`), then:

1. Copy your *Pole Position* image into the **`vectrex`** folder of the SD
   card. Any file name will do (for example `pole.bin`, `.bin` or `.vec`): the
   program recognises the game by its content.
2. The PiTrex menu cannot take a new entry, so the game takes the place of an
   existing one: **GS BASIC** (`gsbasic.img`), for example, or any other
   program of the same group of the menu (the computer icon) that is not a
   game, such as **VTERM** (`vterm.img`). For GS BASIC:
   - rename `piZero2/gsbasic.img` to `gsbasic.img.bak`;
   - copy `pp3d.img` into `piZero2/` and rename it `gsbasic.img`.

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
4. Wheel timing: while there is no `pp3d.ini`, the program takes the timing of
   *Hyperchase 3D* (`hc3d.ini`), else of *Fortress of Narzod 3D* (`nz3d.ini`)
   if one is on the card: same headset, same wheel. Otherwise use the test
   pattern below.

If a message stays on the screen instead:

| message | meaning |
|---|---|
| `NO POLE POSITION ROM` | no *Pole Position* image found in `vectrex/` |
| `UNKNOWN ROM VERSION` | it is the game, but a version the program does not know |
| `NO SYSTEM ROM` | Malban's emulator is missing from `piZero2/` (or put the system ROM in `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | a system ROM was found, but not the expected one |

The last line, `SEE PP3DROM.TXT`, points to the file `pp3drom.txt` written
on the SD card: it lists the files that were read and why they were rejected.

## Playing

- The wheel spins up while the cartridge's title page is shown; its music
  starts once the wheel is steady. Then the presentation (*in 3D… and in
  color*), then the **DISPLAY** page.
- **The DISPLAY page** offers two displays; a green arrow shows the choice,
  and the chosen line turns green (the other is red):
  - **COLOR+** (the default): the snowy mountain, orange flanks and white snow;
    messages in sky blue;
  - **3D IMAGER BOX**: the whole mountain green, as on the 3D Imager's box.

  Joystick **up / down** to change, **button 4** to start the race. Button 4
  also starts the race straight away during the presentation, with COLOR+;
  any other button jumps to the DISPLAY page. The display is chosen there
  only, before each game.
- **In the game:** the original controls: joystick to steer, **button 1** low
  gear, **button 2** high gear, **button 3 or 4** accelerate.
- **Buttons 1 and 2 together** (press both, then release), even while
  accelerating: pause and settings menu. A button 1 or 2 pressed alone still
  goes to the game (held back for about a tenth of a second, to see whether
  the other one follows).
- After GAME OVER, button 4 starts a new race, as on the cartridge.
- **All four buttons together:** back to the PiTrex menu.
- **Without the headset:** after 4 seconds the normal game starts, in 2D.

### Colors

Road blue; horizon and hills green; your car red (its tyre marks and its
explosion too); start flags with red pennants on yellow poles; billboards
green on yellow legs; oil slicks orange. The other cars are violet, orange,
sky blue, yellow, green, blue or rose (never plain red, the color of your
car): each new car draws its color at random among those the wheel can still
draw at that moment, never the same as the car before. The panel's digits:
time and speed blue, lap time and score green, gear red.

Messages: in COLOR+, sky blue (the scrolling PREPARE TO QUALIFY / RACE, the
countdown, GAME OVER, the end-of-lap BONUS); in 3D IMAGER BOX, green, with
the countdown and GAME OVER in red.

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
| **button 2** | write the log `pp3dlog.txt` (the last 55 seconds of the wheel's timing), to report a color problem |
| **button 4** | keep and save the settings, resume |
| **button 1** | cancel the changes, resume |
| buttons **1 + 2** | nothing (the menu stays open) |

The paused picture shows each change immediately. Settings are saved in
`pp3d.ini` on the SD card.

## The 3D settings

### Relief (0 to 10)

The strength of the 3D effect. **0** = no relief (colors only), **8** = the
setting the game was tuned for, **10** = the strongest. The bottom of the road
and your car come out of the screen, the horizon and the mountain go deep into
it. Lower it if your eyes tire or if you see double images.

### Convergence (−5 to +5)

Moves the **whole scene closer or further**, without changing the relief
itself. **0**: as designed. **Positive** (joystick up): the scene goes
**behind** the screen, usually the most comfortable. **Negative** (joystick
down): the scene comes **towards you**, more spectacular but more tiring. The
panel and the messages stay on the glass. **If your eyes tire, try +2 or +3.**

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
  DISPLAY page), code, all the tests on the console, every decision.
- **Malban**: the PiTrex bare-metal SDK, the text routine, the emulator whose
  system ROM is used, and many examples.
- **OmberTech**: the PiTrex hardware.
- **Valavan Manohararajah**: *vecx*, the Vectrex emulator at the heart of this
  program.
- **Fred Taft**: the disassembly of *Narrow Escape*, which explains how the
  3D Imager's wheel is driven.
- **GCE / Milton Bradley**: the Vectrex, the 3D Imager, *Narrow Escape* and
  *Pole Position*; **Namco**: the original *Pole Position*.
- **Madtronix**: for bringing the 3D Imager back.
- The authors of the libraries included in Malban's SDK, and the xPack project
  (ARM compiler).
- The same author's earlier PiTrex 3D projects (*Hyperchase 3D*, *Fortress of
  Narzod 3D*, *Star Trek 3D/Star Ship 3D*), from which the wheel driver,
  the logo animation, the settings menu and the signature come.
- Everyone in the Vectrex community who keeps this machine alive.

## Rights

A free, non-commercial fan project, **not affiliated** with GCE, Milton
Bradley, Namco or any owner of rights in the Vectrex or its games. It contains
**neither the game's ROM nor the console's**; the texts of the title page are
read from your own ROM. *Pole Position* and the Vectrex system ROM belong to
their owners: **never share them here.**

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
