# Pole Position (1983, GCE) — what the port relies on

Cartridge image: 8192 bytes, CRC32 `C10F37D8`. The image is never modified:
it runs as-is in the emulator. The addresses below are only *observed* (PC
values while the game draws, found with `tools/trace_pp.c`), never patched.

## Start and frame
- Header ends at `$004E`; the first instruction is at `$004F`.
- Main loop: `JSR Wait_Recal` at `$00BD`, loop `$00C0`–`$0143`; other
  `Wait_Recal` calls at `$0F74` and `$160A`. About 39 game frames per second
  in a race (frames of one or two 20 ms ticks).
- `$0140`: `LDA $C880 / LBNE $004F` — a new game (button 4 after GAME OVER)
  restarts at `$004F`; the cartridge never goes back to the console's cold
  start.

## Drawing sites → object
| cart address (JSR) | object | colour |
|---|---|---|
| `$0427` (curves), `$0436`/`$0438` (straight), `$052D` | road edges | blue |
| `$048F`…`$051A` | centre-line dashes, one per site | blue |
| `$053B` | horizon (4 strokes, horizontal: gives the horizon's y) | green (as on the box) |
| `$0599` | hills | green |
| `$05E5` | the mountain's outline | COLOR+: flanks orange up to the snow, white above; 3D IMAGER BOX: green |
| `$05FD` | the snow line (zigzag and streaks) | COLOR+: white; 3D IMAGER BOX: green |
| `$0776` (list `5,U`), `$077E` (list `7,U`) | roadside objects, descriptor `U` | see below |
| `$0813` | other cars (lists `$1F52`, `$1F9B`, `$1EEE`: ahead, turning) | violet / orange / sky blue / yellow / green / blue / rose, drawn at random among the colours the wheel has room for |
| `$09E9`, `$09F9` | the player's car blown up, debris | red |
| `$0A5D` | tyre marks of the spinning wheels | red |
| `$0A6D`, `$0A7E`, `$0A8F` | the player's car: body, left and right wheel | red |
| `$0D54` | scrolling message (PREPARE TO QUALIFY / RACE) | COLOR+: sky blue; 3D IMAGER BOX: green |
| `$0D99` | countdown | COLOR+: sky blue; 3D IMAGER BOX: red |
| `$0DF7` | GAME OVER | COLOR+: sky blue; 3D IMAGER BOX: red |
| `$0B45`, `$0B51`, `$0B5D` | end of lap: BONUS, the seconds left, X 50 (one string on screen) | as the scrolling message |
| `$0DD2` | panel, top centre: the time | blue (vector digits) |
| `$0DAE` | panel, right, second line: the speed | blue (vector digits) |
| `$0DC6` | panel, top right: the lap time | green (vector digits) |
| `$0DE4` | panel, left, second line: the score (large digits) | green (vector digits) |
| `$0DBA` | panel, top left: the gear, `$C8A5` = '1' or '2' | red (vector digits) |

Texts are all printed by the system's `Print_Str` (`$F495`) from RAM
strings ended by `$80`; the port turns each one back into one raster text.

## Buttons
`$C812`…`$C815` = buttons 1…4 (Read_Btns): 1 low gear, 2 high gear
(`$0205`/`$020F`), 3 or 4 the accelerator (`$0221`); 2, 3 or 4 after GAME OVER
starts a new game (`$0E02`).

## Objects on the course
Table `$C914`–`$C946`, 5 bytes per slot, walked at `$06D3`:
- byte 0 > 0: roadside object, drawn by `$06EC` (X = slot + 1); `2,X` is its
  descriptor `U` (read at `$0707`): `0..3,U` bounds, `4,U` side, `5,U` and
  `7,U` its two vector lists.
- byte 0 < 0: a car, drawn by `$0795` (X = slot + 1); `3,X` its model.
- `$06E4`: back in the loop.

Descriptors (table at `$14E6`, 9 bytes each):
| descriptor | object | colours |
|---|---|---|
| `$14E6`, `$14EF` | billboards: board (`5,U`), legs (`7,U`) | board green, legs yellow |
| `$14F8`, `$1501` | start flags, right and left: pole and pennant in `5,U` | pennant red, pole yellow (the upright strokes reaching the lower half) |
| `$150A` | oil slick: a flat hexagon (`$1513`); driven over, no crash: the car skids (`$071D`, `$C856` = `$0D`) | orange |

## End of lap bonus
`$0171`: while `$C886` (seconds left) > 0, every 4 frames (`$C8BA`) one
second is taken off and 50 points added (`JSR $F87C`); `$0B16` prints the
three strings.

## Depth
The ground is projected towards the horizon line (`$053B`): a ground point
at screen distance h below it is at depth ~1/h, its disparity linear in h
(HYPERCHASE (IN 3D)'s model). Road: point by point. Cars, flags, billboards:
the depth of their lowest point (for a billboard, board and legs together;
for the player, body, wheels, marks and explosion together). Mountains and
horizon: the farthest depth. Texts: on the screen.

## Drawing order in a sector
The player's car first, then the panel (vector digits), the road, then the
horizon and the mountain, then the rest from
flat to deep: a short turn never cuts the road.

## The wheel
Narrow Escape wheel as Vide models it: per eye blue 60°, green 64°, red 56°,
then 180° black (`core/wheels.c`).
