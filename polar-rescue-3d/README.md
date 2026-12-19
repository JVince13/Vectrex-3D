# Polar Rescue 3D

**Stereoscopic relief and colors for the Vectrex, from the original, unmodified cartridge.**

*Lisez-moi en français : [LISEZMOI.md](LISEZMOI.md)*

> Version 0.9 · free, non-commercial · GPL v3 · provided as is, without warranty (see [Disclaimer](#disclaimer))

## What it is

*Polar Rescue* (GCE, 1983) is a black-and-white, flat Vectrex submarine game:
from the cockpit of your submarine you leave a tunnel, dive under the polar
sea, steer by the dial and the sonar towards the survivors' rescue base,
dodge the drifting ice, the maelstrom and the enemy boats, fire your
torpedoes, and watch your oxygen and your damage. This program plays **your
own copy of the cartridge, without changing a single byte**, in a Vectrex
emulated on a PiTrex, and draws everything it shows again through the **3D
Imager** headset (with its *Narrow Escape* color wheel): **in relief**, with
a different picture for each eye, and **in color**, mixed colors included
(cyan, yellow, orange, magenta, brown, white).

The game itself is unchanged: same speed, same controls, same sound. Only the
picture is new.

## What you need

- **A Vectrex** with the **3D Imager** (the original GCE headset) in
  controller port 2, and a controller in port 1. Its **color wheel is the one
  of *Narrow Escape***: blue, green and red filters spinning in front of the
  screen. It is the only wheel this program drives.
- **A PiTrex** (OmberTech) with a **Raspberry Pi Zero 2 W** and Malban's SD card
  (the one with the PiTrex menu, folder `piZero2/`).
- **Your own image of the cartridge** (8192 bytes). Two versions are known
  and both are played: CRC32 `AD844645` (messages RED ALERT / DOCKING) and
  `A7471784` (messages BATTLE MODE / DOCKING MODE); if both are on the card,
  the RED ALERT one is used. It is **not provided**: you must own the game.
- The Vectrex system ROM is read from Malban's emulator already on the SD card;
  nothing else to add.

## Installation

Take `pr3d.img` from the zip, then:

1. Copy your image into the **`vectrex`** folder of the SD card. Its name
   does not matter (for example `polar.bin`, `.bin` or `.vec`): the program
   recognizes the game by its content; `pr3drom.txt` names the file used.
2. The PiTrex menu cannot take a new entry, so the game takes the place of an
   existing one: **GS BASIC** (`gsbasic.img`), for example, or any other
   program of the same group of the menu (the computer icon) that is not a
   game, such as **VTERM** (`vterm.img`). For GS BASIC:
   - rename `piZero2/gsbasic.img` to `gsbasic.img.bak`;
   - copy `pr3d.img` into `piZero2/` and rename it `gsbasic.img`.

   For another entry, do the same with its file name. To go back, put the old
   file back. Nothing else on the card is touched. To keep several 3D games on
   the card, keep each `.img` under its own name in `piZero2/` and copy the one
   you want to play over the borrowed entry (the settings of each game stay
   in its own `.ini`).
3. Start the PiTrex and choose **GS BASIC** (or the entry borrowed) in its
   menu.
4. Wheel timing: as long as there is no `pr3d.ini`, the program takes the one
   of another 3D game on the card (`pr3d.ini`, `ss3d.ini`, `pp3d.ini`,
   `hc3d.ini` or `nz3d.ini`): same headset, same wheel. Otherwise, use the test pattern
   below.

If a message stays on the screen:

| message | meaning |
|---|---|
| `NO ROM` | no *Polar Rescue* image found in `vectrex/` |
| `UNKNOWN ROM VERSION` | it is the game, but a version the program does not know |
| `NO SYSTEM ROM` | Malban's emulator is missing from `piZero2/` (or put the system ROM in `vectrex/bios.bin`) |
| `UNKNOWN SYSTEM ROM` | a system ROM was found, but not the expected one |

The last line, `SEE PR3DROM.TXT`, points to the file `pr3drom.txt` written on
the SD card: it lists the files read and why they were refused.

## Playing

- The wheel comes up to speed while the cartridge's title page is shown; its
  tune starts once the wheel is steady. Then the presentation (*in 3D… and in
  color*, signed "3D BY J.VINCE"), then the cartridge's PLAYER / GAME page and
  the game. Any button skips the presentation.
- **In the game:** the original controls: joystick to steer and dive,
  **button 1** pause, **buttons 2 and 3** reverse and forward thrust, **button 4** to
  fire. A button 1, 2 or 3 pressed alone reaches the game 0.12 s late (the
  time to tell it from the menu's gesture).
- **Buttons 1, 2 and 3 together** (press all three, then let go): pause and settings
  menu.
- **All four buttons together:** back to the PiTrex menu.
- **Without the headset:** after 4 seconds, the normal game starts, in 2D.

### Colors

- **Tunnel** you leave at the start: its walls and ceiling alternate green
  and blue from one frame to the next, its floor dark orange (the floors of
  the nearest frames are left out, to keep within the wheel's time). The
  **launch message** (SUBMARINE / READY FOR LAUNCH or READY CAPTAIN) is drawn
  in blue stroke letters at the far end of the tunnel, and fades as you dive.
- **Your submarine** (its hull and the line of its window, at the top of the
  screen): green, in the foreground like all the dashboard.
- **Sonar** (the central dial): red, drawn as six full lines (the game dots
  it: 90 dots did not fit in the wheel's time), its needles red; the
  **arrow** giving where the rescue base lies: cyan. Its **dots**: your
  torpedoes magenta, the enemy torpedoes brown, the mines red, the enemy
  boats green, the ice white.
- **Gauges** (the two horizontal frames): green. **Left digits** (torpedoes
  left): yellow at 6 and more, orange from 2 to 5, red at 0 and 1. **Left
  gauge's arrow** (oxygen, 100 % at the right, 0 at the left): yellow from
  100 to 50 %, orange from 49 to 20 %, red below 20 %. **Right digits**
  (damage): yellow up to 50, orange up to 80, red above 80. **Right gauge's
  arrow** (speed): orange going forward, yellow stopped, magenta in reverse.
- **Score:** blue; the second player's score is never shown with the
  first's. **Lives** (the small submarines): red.
- **Sea surface:** blue. **Bubbles:** blue, at several depths.
- **Drifting ice:** white, up to 40 % brighter as it nears your submarine,
  and white too when it bursts on your window.
- **Enemy boats:** green; their torpedoes brown. **Your torpedoes:** magenta.
  A target's explosion is drawn at the target's own depth.
- **Mines** (stars held by a long cable): dark orange, the cable blue.
  **Maelstrom:** blue, spread over the whole depth of the scene.
- **Final explosion:** blue lines, deep and wide, coming out of the screen.
- **Rescue base:** cyan, its central piece yellow; the **docking ramp**
  yellow, its dotted middle line dimmer and hidden under the vehicle; the
  **vehicle** coming out of the base: magenta, from the base's plane up to
  the dashboard's. The approach square: cyan; the approach cross and the
  **small central aiming cross:** yellow.
- **Messages:** BATTLE MODE (RED ALERT) and GAME OVER red, in stroke letters
  over the sonar for the first; DOCKING MODE (DOCKING) cyan; NEXT PLAYER
  READY green; the others (PAUSE, REPLAY…) blue; on the PLAYER / GAME page,
  the words blue and the numbers green.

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
| **button 2** | writes the log `pr3dlog.txt` (the last seconds of the wheel timing), to report a color fault |
| **button 4** | keep and save the settings, resume |
| **button 1** | cancel the changes, resume |
| buttons **1 + 2 + 3** | nothing (the menu stays open) |

The paused picture shows each change at once. The settings are saved in
`pr3d.ini` on the SD card.

## The 3D settings

### Relief (0 to 10)

The strength of the 3D effect. **0** = no relief (colors only), **8** = the
setting the game was tuned for, **10** = the strongest. **The whole dashboard
of the submarine** (hull, window line, dial, needles, gauges, counters, score,
lives) is the nearest plane, out of the screen; **the sea is seen through the
window, behind it**. The **tunnel** goes deep: each of its frames at the depth
of its size, the smallest at the far end. In the sea, **what is small (far)
goes back and what grows as it comes nearer comes forward** (ice, boats,
torpedoes, base, explosions), the nearest just behind the window; the
**bubbles** in the same way, by their size; the surface of the sea far ahead.
The ice bursting on the window is on the window. The launch message is at the
far end of the tunnel; the other messages stay on the glass.

The wheel turns at a steady 22 turns a second. The dashboard is drawn first in
each color: on the launch screen, the heaviest, only the tunnel may lose a few
lines, never the dashboard.

### Convergence (−5 to +5)

Moves **the whole scene at once**, forward or back, without changing the
relief itself. **0**: as designed. **Positive** (joystick up): the scene goes
**behind** the screen, usually the most restful. **Negative** (joystick down):
the scene comes **towards you**, more spectacular but more tiring. The texts
stay on the glass. **If your eyes tire, try +2 or +3.**

### The test pattern

Colors must be drawn exactly while the right filter is in front of the screen.
Otherwise, lines get **colored fringes**. The test pattern lets you correct it
by eye: open the menu (**buttons 1 + 2 + 3**), then **button 3**; button 3 again to
leave it.

Each eye sees **its blue, green and red bars at the very edges of their color**
(a group of three at the start of the color, on the left of its place; one bar
at its end, on the right): any timing error shows at once, as a trace of the
color before on the left group or of the color after on the right bar.

1. **Close your left eye.** The right eye reads `R x.x (CLOSE L)`. Move the
   joystick **up / down** until each bar is **a single pure color**, with no
   fringe of another color on its edges and no bar missing.
2. **Close your right eye.** The left eye reads `L x.x (CLOSE R)`. The same
   with the joystick **left / right**.
3. Stay **in the middle** of the range where the three bars are pure.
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
  *Polar Rescue*.
- **Madtronix**: for bringing the 3D Imager back to life.
- The authors of the libraries included in Malban's SDK, and the xPack project
  (ARM compiler).
- The same author's other PiTrex 3D projects (*Star Hawk 3D*, *Star Trek 3D/Star
  Ship 3D*, *Pole Position 3D*, *Hyperchase 3D*, *Fortress of Narzod 3D*), where the
  wheel driver, the presentation, the settings menu and the signature come
  from.
- The whole Vectrex community that keeps this machine alive.

## Rights

A free, non-commercial fan project, **not affiliated** with GCE, Milton Bradley
or any rights holder of the Vectrex or its games. It holds **neither the game
ROM nor the console's**; the title page's texts are read from your own ROM.
*Polar Rescue* and the Vectrex system ROM belong to their rights holders: **never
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
