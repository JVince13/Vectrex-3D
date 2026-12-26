# Vectrex 3D / Color

### A new way to play your classic Vectrex games

*Lisez-moi en français : [LISEZMOI.md](LISEZMOI.md)*

The Vectrex 3D Imager (1983) only ever had a handful of games. **Vectrex 3D**
brings it to the classics: **your own copy of an original cartridge**, run
**without changing a single byte**, is shown through the 3D Imager **in relief
and in color**.

## How it works

The cartridge runs inside an emulated Vectrex, on a **PiTrex** (a Raspberry Pi
plugged into your Vectrex). Each line the game draws is caught, given a depth and a
color, and drawn again on your real Vectrex, once for each eye and for each
color of the 3D Imager's spinning wheel. The game itself is unchanged: same
levels, same controls, same sound. Only the picture is new.

## The games

| Vectrex game | version | original game | conversion | download<br>(PiTrex) | download<br>(UVMC2) | instructions |
|---|---|:---:|:---:|---|:---:|---|
| **Fortress of Narzod&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.4 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download nz3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/narzod-v0.9.4) | <sub><i>in progress</i></sub> | [English](fortress-of-narzod-3d/README.md) · [français](fortress-of-narzod-3d/LISEZMOI.md) |
| **Hyperchase&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.3 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download hc3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/hyperchase-v0.9.3) | <sub><i>in progress</i></sub> | [English](hyperchase-3d/README.md) · [français](hyperchase-3d/LISEZMOI.md) |
| **Polar Rescue&nbsp;(in&nbsp;3D)** (GCE, 1983) | 0.9.2 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download pr3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/polar-rescue-v0.9.2) | <sub><i>in progress</i></sub> | [English](polar-rescue-3d/README.md) · [français](polar-rescue-3d/LISEZMOI.md) |
| **Pole Position&nbsp;(in&nbsp;3D)** (GCE, 1983) | 0.9.3 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download pp3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/pole-position-v0.9.3) | <sub><i>in progress</i></sub> | [English](pole-position-3d/README.md) · [français](pole-position-3d/LISEZMOI.md) |
| **Star Hawk&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.1 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download sh3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/star-hawk-v0.9.1) | <sub><i>in progress</i></sub> | [English](star-hawk-3d/README.md) · [français](star-hawk-3d/LISEZMOI.md) |
| **Star Ship&nbsp;(in&nbsp;3D)** (GCE, 1982) | 0.9.3 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download ss3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/star-ship-v0.9.3) | <sub><i>in progress</i></sub> | [English](star-ship-3d/README.md) · [français](star-ship-3d/LISEZMOI.md) |
| **Stevedore&nbsp;(in&nbsp;color)** (Graham Toal, 2020) | 0.9 | Vectrex (modern homebrew) | <sub>BW<br>to<br>Color</sub> | [**Download stcolor.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/stevedore-color-v0.9.0) | <sub><i>in progress</i></sub> | [English](stevedore-color/README.md) · [français](stevedore-color/LISEZMOI.md) |
| **Web Wars&nbsp;(in&nbsp;3D)/Web Warp&nbsp;(in&nbsp;3D)** (GCE, 1983) | 0.9.2 | Vectrex (classic) | <sub>BW&nbsp;/&nbsp;Pseudo&nbsp;3D<br>to<br>Color&nbsp;/&nbsp;True&nbsp;3D</sub> | [**Download ww3d.img (zip)**](https://github.com/JVince13/vectrex-3D/releases/tag/web-warp-v0.9.2) | <sub><i>in progress</i></sub> | [English](web-warp-3d/README.md) · [français](web-warp-3d/LISEZMOI.md) |

The ready-to-use files (`nz3d.img`, `hc3d.img`, `pp3d.img`, `pr3d.img`, `sh3d.img`, `ss3d.img`, `stcolor.img`, `ww3d.img`) are **not** among the source files of this
page: they are in the zip attached to each game's **Release** (link above, then
*Assets*). You also need your own copy of the game cartridge.

More games will follow.

## What you need

- a **Vectrex** with the **3D Imager** (GCE); its color wheel is the one of
  *Narrow Escape*, the only wheel these programs drive;
- a **PiTrex** with a **Raspberry Pi Zero 2 W** and Malban's SD card;
- **your own image of each cartridge**: no game ROM is provided here, and none
  ever will be.

Each game's page explains its installation, its controls and its 3D settings.
On the PiTrex, each game takes the place of **GS BASIC**, for example, or of any
other program of the same group of the menu that is not a game, such as
**VTERM**: no other author's game is replaced. 
Downloads are on the [Releases page](https://github.com/JVince13/vectrex-3D/releases).

## Rights and disclaimer

This project is a free, open-source, non-commercial software tool designed for hardware preservation and stereoscopic display experimentation on Vectrex hardware via PiTrex. No copyrighted ROMs, BIOS files, or commercial game assets are included in this repository or its releases. Users must supply their own legally obtained game dumps.

All product names, trademarks, and registered trademarks are the property of their respective owners (including Neo Retro, Bandai Namco Entertainment, and others) and are used strictly for identification and compatibility purposes. This project is not affiliated with, endorsed by, or sponsored by any of these entities. The games and the Vectrex
system ROM belong to their owners: **never share them here.** Code under the
**GNU GPL version 3 or later** ([LICENSE](LICENSE)).

Everything here is provided **“as is”, without warranty of any kind**. The
programs may still contain bugs; **you use them at your own risk**, and the
author accepts no liability for any damage to your hardware or data. See each
game's *Disclaimer* and sections 15–16 of the [GNU GPL](LICENSE).

## Credits

- **Jerome V. (J.Vince)**: idea, art direction, all the tests on the console,
  every decision.
- **Malban**: the PiTrex bare-metal SDK, the text routine, the emulator whose
  system ROM is used, and many examples.
- **Graham Toal** and **Kevin Koster** (**OmberTech**): the PiTrex, from the idea
  to the board.
- **Valavan Manohararajah**: *vecx*, the Vectrex emulator at the heart of these
  programs.
- **Fred Taft**: the disassembly of *Narrow Escape*, which explains how the 3D
  Imager's wheel is driven.
- **GCE / Milton Bradley**: the Vectrex, the 3D Imager, *Narrow Escape* and the
  games.
- **Graham Toal**: *Stevedore* (Stevedore (color) is published with his agreement).
- **Madtronix**: for bringing the 3D Imager back.
- The authors of the libraries included in Malban's SDK, and the xPack project
  (ARM compiler).
- **James Watt** and **Jon Day**: their experiments with the 3D Imager.
- Everyone in the Vectrex community who keeps this machine alive.

Each game's own page lists its credits in full.
