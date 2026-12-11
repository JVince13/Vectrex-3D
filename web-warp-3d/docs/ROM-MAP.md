# Web Warp (1983, GCE) — what the port relies on

Cartridge image: 8192 bytes, CRC32 `521107C3`, MD5 `a3e0f44454d4100b18493f1bd2485d8b`.

The same game was also sold as *Web Wars*: CRC32 `2EE20103`, MD5
`a398c18b4ce87929471b559b2bc7e79f`. The two images differ by one byte, at
`$0018`, the last letter of the title in the header (`S` instead of `P`), so
every address below holds for both. The port accepts the two CRCs
(`core/ww3d.c`, `ww3d_init`); the PiTrex driver looks for *Web Wars* first,
then *Web Warp* (`platform/pitrex/main.c`, `ROMS`).
The image is never modified: it runs as-is in the emulator. The addresses
below are only *observed* (PC values while the game draws), never patched.

## Frame
- One main loop, a single `JSR Wait_Recal` at `$004C` → one game frame = 50 Hz.
- The core treats every entry into `Wait_Recal` (`$F192`) after the cartridge
  has started (`$001D`) as the end of a frame.

## Drawing sites → object kind
| cart address | how it draws | object | colour |
|---|---|---|---|
| `$0681` | Draw_VLp, lists `$CABC`–`$CACE` (7 rings) | web rings | web |
| `$0900`–`$095F` | the game's own VIA code | web spokes (also give the vanishing point) | web |
| `$0489`/`$048C`, `$04C2` | Mov_Draw_VL / Draw_VLp, list `$CB44` (rotated `$1986`) | the Hawk King, object `$C9DE` | hawk |
| `$04AD` | Draw_VL_mode `$1CAE`, animated by `$C830` (set at `$1065`) | the hawk blown up by the dragon's fireball | hawk (what explodes) |
| `$0516` | Draw_Line_d, while `$C833` ≠ 0 (button 3) | capture rod | hawk |
| `$0624` | lists `$C9F6`… (RAM) | drone blaster shots | hawk |
| `$07DF` | Dot_List `$1145`… | explosions of web objects | enemies: only drones explode (`$C82F` = 0) |
| `$07E4` | Draw_VLp `$112C` while `$C82E` (= `$C9F0`, captured) | the creature's capture animation (a creature is never destroyed) | hawk (trophy) |
| `$07E4` | Draw_VLp `$11B9`/`$11BC` | drones (4-branch stars), objects `$C94F`+`$12`·n | enemies |
| `$07E4` | Draw_VLp `$1275`…`$1887` (the 20 pictures of `$1BF7`) | creatures to capture | hawk (trophy) |
| `$087E`/`$0881`/`$0887` | Mov_Draw_VL, Draw_VLp `$111C` | portal to the trophy room, object `$CB22` | hawk |
| `$058A` | lists `$1AC1`…`$1BC6` (flapping wings, table `$1AAE`) | Cosmic Dragon, object `$C9CD` | enemies |
| `$05AA` | Draw_VLp `$CB44` (= `$1BCA` rotated) | Cosmic Dragon's body | enemies |
| `$0557`/`$055A`/`$0563` | Mov_Draw_VL, list `$1BD7` (8-point star) | the dragon's fireball, object `$C8CD` | enemies |
| `$09D0` | Mov_Draw_VL_ab `$1BE9`, 6 per frame, index in `$C882` | arrival animation (while the music plays, `$C856` ≠ 0) | rainbow |
| `$09FB` | Draw_VLp_b, table `$1BF7` (7 bytes per creature) | trophy-room exhibits, `$C8BE & $7F` of them | 20 colours |
| `$0893`, `$08C6`, `$08CC` | Print_Str | score, speed, ships | hawk |
| `$03A7`, `$03B4` | Print_Str_hwyx, `$18C2`/`$18CA`/`$18D7`, `$18E4` | "END", "PLAYER 1/2", "GAME OVER" | hawk |
| `$0A25`/`$0A33` | Print_Str with U = `$0A36` / `$0A44` | "TROPHY ROOM" / "TROPHY ROOM 2" | white |
| `$0189` | Select_Game (system ROM) | game select screen | hawk |

## Game flow
- `$0E1B`: the hawk touches the portal `$CB22` → `INC $C8BE` (one more
  creature), the dragon and the portal are cleared, the arrival music starts and
  the trophy room `$099F` is shown from the loop at `$0E51` until button 1/2 or
  a time-out. The port advances to the next colour combination when it ends.
- `$012E`/`$0137`: at the end of a game the trophy room is shown again, then
  `$00F1` jumps to the console's cold start. The port does not count this
  room as a round; at the cold start it plays the title screens again while
  the console boots behind them, as at power-on.
- A portal or creature that reaches the rim (`$E0`) is a missed chance
  (`INC $C8CC`); at the second one the Cosmic Dragon `$C9CD` appears.

## RAM (partial)
- `$C8BD` ships left; `$C8BE` creatures delivered (the "TROPHY ROOM 2" test
  at `$0104` is `CMPA #$20`, i.e. 32); `$CB40`/`$CB42` trophy-room title
  pointers; `$C9DE` the hawk; `$CB22` the portal; `$C9CD` the Cosmic Dragon;
  `$C8CD` its fireball; `$C94F`… objects on the web (`$12` bytes each);
  `$C882` arrival-animation index; `$C856` music playing.

## Depth
- `$0976`/`$0979` returns in A the distance of a web object from the centre,
  `0` (vanishing point) … `$E0` (rim); it is read after the calls at `$0748`,
  `$0754` (objects `$C94F`…) and `$0846` (portal). Measured against the web,
  `A / $E0` equals the object's scale on the web (r / spoke length) within 2 %.
- The web itself gets its depth from the same scale: distance to the vanishing
  point divided by the length of the spoke in that direction, so a whole ring
  has a single depth even though the web is not round.

## The wheel
Narrow Escape wheel as Vide models it (Imager3dDevice / WheelData): per eye
blue 60°, green 64°, red 56°, then 180° black. After the index edge the
sectors pass in the order right blue, green, red, left blue, green, red,
starting at 0, 60, 124, 180, 240, 304 degrees (`WW_SECTOR_DEG` in ww3d.h).
Both host simulations check every line drawn against that lookup.
