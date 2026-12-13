<!-- STAR HAWK 3D - Copyright (C) 2026 Jerome V. (J.Vince) ; GNU GPL v3 ou ulterieure. -->
# Star Hawk (1982, GCE) — what the port relies on

Cartridge image: 4096 bytes, CRC32 `4DE1F06B`. The image is never modified:
it runs as-is in the emulator. The addresses below are only *observed* (PC
values while the game draws, found with `tools/trace_sh.c`), never patched.

## Start and frame
- Header ends at `$001B`; the first instruction is at `$001C`.
- `$0022`: `Select_Game` (PLAYER / GAME page).
- Frame: main loop `$0079`–`$00BD`, `Wait_Recal` at `$00BA` (game) and `$0120`
  (GAME OVER, printed at `$00F3` over the game, which goes on).

## Drawing sites → object
| cart address (JSR) | object | colour | depth |
|---|---|---|---|
| `$05F4` | landscape: 5 lists (`Draw_VLp`, table at `$C881`) | yellow | by height, per end of each line |
| `$020B` | sight, player 1 (list `$0D6F`, at `$C8B9`) | green | the ship it aims at, else its height |
| `$0230` | sight, player 2 (list `$0DA0`, at `$C8BB`) | green | as above |
| `$026B`, `$0280` | player 1's two beams (button 4) | white | by height, the end at the sight's depth |
| `$031B`, `$0330` | player 2's beams | white | as above |
| `$04F5` | score (`Print_Str`) | blue | screen |
| `$055A` | time left (`Print_Str`, `$C8D3`) | blue | screen |
| `$00F3` | GAME OVER (`Print_Str`, `$0FAF`) | sky blue | screen |
| `$0022` | PLAYER / GAME page | words blue, numbers green | screen |

## Enemy ships
Five slots, each with its routine; the ship is drawn at the first site, its
explosion (debris list `$C8F7`, scale growing by 8 a frame) at the second.

| slot | routine | ship, explosion | position (y, x) | scale (zoom) |
|---|---|---|---|---|
| 0 | `$061B` | `$0648`, `$066A` | `$C885` | `$C888` |
| 1 | `$06B2` | `$06D9`, `$070D` | `$C88D` | `$C890` |
| 2 | `$076E` | `$0795`, `$07BD` | `$C894` | `$C899` |
| 3 | `$0832` | `$085B`, `$088B` | `$C89E` | `$C8A8` |
| 4 | `$0963` | `$098C`, `$09CA` | `$C8AA` | `$C8B1` |

The scale of a ship goes from 0 to about 38 as it comes nearer. At most three
ships are drawn at once. Slot 0 (the ship heard when it appears: its routine
starts the sound `$C873` at `$06A1`, then it comes down from `$78`, centred) is
always red; the others blue or cyan (sky
blue for a third besides the red one), never red. A
ship that was not drawn for more than 3 frames, or that exploded, is a new
ship and takes a colour no other ship drawn in the last 3 frames has. The
explosion keeps the ship's colour and its last zoom.

## Depth
disparity = 3600 × y / 20000 above the centre (behind the screen),
3000 × y / 20000 below it (in front); for a ship: that of where it stands,
− 600, − 1800 × scale / 38, and never behind the landscape at its lowest
point minus 600 (clamped ±3800). GAME OVER (END) is printed once, at full
brightness. The sight stands at the depth of the
ships' flight space at its height: that of a ship there with the zoom ships
usually have at that height (14 − y / 1000, measured over whole games: about
4 near the top, 12 in the middle, 32 at the bottom), never behind the
landscape minus 600;
the end of a beam at the sight takes the sight's depth. The program jumping
back to the console's start (`$F000`–`$F0FF`, GAME OVER goes to `$F06C`) is
a first start again: title page, presentation. The convergence of the menu
(−5..+5, 300 a step) moves all of the game but the texts by the same amount;
the relief level (0..10, 8 = as above) scales everything, the zoom's share
included.

## Buttons
`$C80F` bit 3 = button 4 (fire, player 1); bit 7 = player 2's.

## The wheel
Narrow Escape wheel as Vide models it: per eye blue 60°, green 64°, red 56°,
then 180° black (`core/wheels.c`).
