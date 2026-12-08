<!-- STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince) ; GNU GPL v3 ou ulterieure. -->
# Star Ship (1982, GCE) — what the port relies on

Cartridge image: 4096 bytes, CRC32 `7967A8CB`. The image is never modified:
it runs as-is in the emulator. The addresses below are only *observed* (PC
values while the game draws, found with `tools/trace_ss.c`), never patched.

## Start and frame
- Header ends at `$001B`; the first instruction is at `$001C`.
- `$0042`: `Select_Game` (PLAYER / GAME page).
- Frame: `$0441` → `Wait_Recal`; the game's display list starts at `$0310`.
- `$0129`: `LBNE $0049` — a new game goes back to `$0049`; `$0133`:
  `LBEQ $F000` — the cartridge restarts the console (the port shows its
  presentation again).

## Drawing sites → object
| cart address (JSR) | object | colour | depth |
|---|---|---|---|
| `$032D` | stars, one dot each (table `$C971`) | white | the farthest (+3600), a third (every third star) at +3100 |
| `$034F` | lasers, button 4 (list `$0E67`) | white | corners (−3000) → centre far behind (+1600) |
| `$0364` | beam of button 2 (list `$0E46`, scale `$C88B`) | yellow | by its scale |
| `$037A` | sight (list `$0EF0`; brighter with the shield) | yellow | the nearest of all (−3300) |
| `$03A4` | score (`Print_Str_yx`) | green | screen |
| `$03CA` | ships left (`Print_Ships`) | blue | screen |
| `$03E3` | two energy bars (brightness `$C8A0`, `$C8A1`, full = `$FF`) | blue; yellow ≤ `$7F`; red ≤ `$3F` | screen |
| `$0414` | broken screen when the ship is hit (`$C88E` counts down) | white | as the sight (−3300) |
| `$0CB9`…`$0CD8` | black hole, leading to the flagship: concentric squares (`$C8D8`) | sky blue | flat, on the screen plane |
| `$00E1`, `$0147`, `$015B`, `$020F`, `$0462` | messages (READY CAPTAIN, SECTOR, REPLAY, PAUSE), printed, every turn | sky blue (printed in the blue and the green sectors) | screen |
| `$0042` | PLAYER / GAME page (`Select_Game`) | words blue, numbers green | screen |

`Print_Ships` builds its string on the stack and the calls before
`Print_Str` overwrite it: the port takes it at `$F393` (A = symbol,
B = count).

## Objects
Table `$C8E4`–`$C967`, 12 bytes per object, walked at `$0568`; byte 0 ≠ 0:
in use (bit 7: exploding). Byte 1 = type, dispatched at `$0581`
(`JSR [B,X]`, table `$0D53`); `4,Y`/`5,Y` position, `7,Y` size (the scale of
its lists: the picture grows linearly with it, so it is 1/distance),
`9,Y` brightness.

| type | routine | object | colour |
|---|---|---|---|
| 0 | `$0B4B` | enemy ship (51 strokes) | drawn per sector |
| 1 | `$0ADD` | flagship: 6 lists of 6 strokes from its centre (`$0F34`, @`$0B0E`), then 4 turned copies of `$0F7C` (@`$0B43`) | lists 0–1 (the reactor's circle) and the turned lines (its star) yellow; strokes 2.1, 4.1 (central triangle), 2.4, 3.2–3.4, 4.4, 5.2–5.4 (wing triangles) white; the rest (base) in a colour drawn at random when it is made (@`$07CC`: red, blue, magenta or cyan, not the last one; drawn again only after a flagship was shot down — bit 7 of byte 0 — or at a new game, `$0049`) |
| 2 | `$0B4B` | enemy ship (30 strokes) | drawn per sector, not as type 0 |
| 3 | `$0BB9` | supply ship (size fixed): beams while refuelling (`$0BCF`–`$0C07`, brightness `$C88C`), hull (`$0C1D`, list `$0EF8` ×4), door moving over 9 places (`$0C3E`–`$0C54`, table `$0D6F`, list `$0F28`) | hull green, door yellow, beams yellow |
| 4 | `$0B85` | enemy shot (rotating list `$0E51`) | as its shooter |
| 5 | `$0C57` | enemy shot (drawn at a quarter of its size) | as its shooter |

Shots are made at `$06C2`, at the shooter's place (Y = shooter, X = new
slot; `STA 1,X` at `$06DE`): type 4 from a type 0, type 5 from the others,
4 or 5 at random from the boss. The port keeps the shooter's type per
slot. Enemy colours: when a sector begins (`$C8AE`, round `$C8B5`), a pair drawn
at random (mixed with the console's time) from red, green, blue, magenta,
cyan, sharing no sector of the disc (red / green, red / blue, red / cyan,
green / blue, green / magenta). Shots take their shooter's colour; the
flagship's mines each get a strong colour drawn when they are made (red,
green, blue, yellow, magenta, cyan, white).

An explosion keeps the colour and the depth of what explodes.

## Depth
disparity = 3200 × (1 − size / 40), never nearer than −3000: size 0 far
behind the screen (+3200), size 40 on it, bigger in front (Narzod's
strength). The sight (−3300, Narzod's limit) stays the nearest thing; the
lasers go from the corners (−3000) to +1600; the supply ship (fixed size)
at +1200. The convergence of the menu (−5..+5, 300 a step) moves all of
the game but the bars by the same amount; the relief level (0..10, 8 = as
above) scales everything.

## Buttons
`$C812`…`$C815` = buttons 1…4: 1 pause (`$0451`), 2 the beam (`$02E0`),
3 shield (`$02C9`, energy `$C8A0`), 4 lasers (`$02A3`, energy `$C8A1`).

## The wheel
Narrow Escape wheel as Vide models it: per eye blue 60°, green 64°, red 56°,
then 180° black (`core/wheels.c`).

## The other versions of the cartridge

The same game was also sold as *Star Trek: The Motion Picture*. The port
recognises three images by their CRC32 (`core/ww3d.c`, table `VERSIONS`) and,
when several are on the card, takes them in this order:

| image | title (header) | CRC32 | map |
|---|---|---|---|
| *Star Trek*, usual image | STAR TREK - THE GAME (letters `$40` wide) | `3768D8C3` | its own, below |
| *Star Trek*, "[a1]" image | STAR TREK | `563F846B` | *Star Ship*'s (only the 4 title bytes `$0016`–`$0019` differ) |
| *Star Ship* | STAR SHIP (letters `$50` wide) | `7967A8CB` | above |

### STAR TREK - THE GAME

Another build of the same program: the routines are the same, moved by
−36 to +36 bytes; its variables are elsewhere (the object table 11 bytes
further); it has no PAUSE (button 1 is not read) and no hidden credit.
Each address was found by aligning the two disassemblies (`tools/dis09.py`)
and checked in the emulator (every hook counted over several minutes of
play, the flagship forced with `$C8B9`).

| what | *Star Ship* | *Star Trek - The Game* |
|---|---|---|
| first instruction | `$001C` | `$0027` |
| a game begins | `$0049` | `$0054` |
| PLAYER / GAME page | `$0042` | `$0051` |
| object loop: `JSR [B,X]`, back | `$0581`, `$0583` | `$0585`, `$0587` |
| type table | `$0D53` | `$0D7E` (same order of types) |
| a shot is made (`STA 1,X`) | `$06DE` | `$06DA` |
| the flagship is made / another ship | `$07CC` / `$075F` | `$07CC` / `$075B` |
| flagship: 6 lists, one list, star lines | `$0AFE`, `$0B0E`, `$0B15` | `$0B16`, `$0B27`, `$0B2F` |
| black hole, back from it | `$0CB9`, `$0319` / `$01A4` | `$0CDD`, `$0323` / `$0188` |
| stars (one dot: `$032D`) | `$0323`–`$0336` | `$0333`–`$0346` (`$033D`) |
| lasers | `$0344`–`$0353` | `$035B`–`$036C` |
| beam of button 2 | `$035B`–`$0367` | `$0373`–`$037F` |
| sight | `$0372`–`$0380` | `$038B`–`$0399` |
| energy bars (level: `$03E3`) | `$03D1`–`$03EA` | `$03E6`–`$0400` (`$03F8`) |
| broken screen | `$0407`–`$041B` | `$041F`–`$0436` |
| supply ship: beams, hull, door | `$0BCF`, `$0C08`, `$0C24`–`$0C57` | `$0BEB`, `$0C29`, `$0C47`–`$0C7B` |
| score, ships left | `$03A4`, `$03CA` | `$03B8`, `$03DE` |
| READY CAPTAIN, SECTOR, REPLAY | `$00E1`, `$020F`, `$0147` | `$00F8`, `$020A` (NEXT SECTOR), `$015A` (ANY KEY FOR REPLAY) |
| hidden credit, PAUSE | `$015B`, `$0462` | — |
| object table | `$C8E4`–`$C967` | `$C8EF`–`$C972` |
| sector, round | `$C8AE`, `$C8B5` | `$C8B4`, `$C8A8` |
| flagship due (after the black hole) | `$C8B3` | `$C8B9` |
