# Hyperchase (1982, GCE) — what the port relies on

Cartridge image: 4096 bytes, CRC32 `4BB13472`, MD5 `7580926ee22f06fd2ccde4b65184715f`
(`Hyperchase (1982).vec`). The `[b1]` dump (4121 bytes, 25 bytes inserted at `$00AC`)
is bad and refused. The image is never modified.

## Frame
- Drawing routine `$0C3A`, starts with `JSR Wait_Recal`. About 32 game frames per second.

## Drawing sites
| cart address | system routine | object |
|---|---|---|
| `$07BA` (in `$07A9`, called from `$0C89`) | `$F3D6` | the player's car blown up (8 pieces, lists `$0A39`…) |
| `$0CB7` | `$F410`, list `$C911` (RAM) | the player's car |
| `$0CD9` | Draw_Line_d `$F3DF` | road edge, right (`$C8A4`) |
| `$0CFB` | Draw_Line_d | road edge, left (`$C8A2`) |
| `$0D2B` | Draw_Line_d, 4 per frame | centre-line dashes (scales `$C8B7`, step 2) |
| `$0D7B` | `$F410`, list from table `$081B` | scenery (object type `0,U & $3F`, scale `4,U`, side `2,U`) |
| `$0DB1` | `$F3DA`, list from `$0F34` (RAM `$C951`…) | other cars (object type `0,U` ≥ 0, scale `4,U`) |
| `$0DC9`, `$0DE5` | Draw_Line_d | gauges at the bottom |
| `$0DF7`, `$0E6D`/`$0E76`, `$0E95`/`$0E9E` | `$F37A` | texts and scores |
| `$0E81`/`$0E8C` | `$F393` | numbers |
| `$0E28`, `$0E4F` | Draw_Line_d | horizon, right and left |

Objects on the road: linked list from `$C905` (next = `7,U`), `0,U` = type
(negative: scenery, `& $3F` = shape; positive: car), `3,U` < 0 = hidden,
`4,U` = scale (grows as the object comes near) — the depth comes from it.

## Scenery shapes (table `$081B`, 13 entries)
| type | list | shape |
|---|---|---|
| 0, 1 | `$0927`, `$094C` | fir trees |
| 2, 3 | `$09A5`, `$09BE` | street lamps (left, right) |
| 4, 5 | `$08FE`, `$08E8` | tunnel, right and left halves |
| 6, 7 | `$087F`, `$08A7` | grass |
| 8 | `$0914` | telegraph pole |
| 9 | `$08CC` | barrier (a post, two rails) |
| 10, 11 | `$0835`, `$085A` | rocks |
| 12 | `$0971` | round tree with a straight trunk, in rows among the fir trees |

## Course data
One lap of the course: records from `$03E0` to `$06A4` (pointer `$C901`, read at `$02EF`;
at the end it starts again at `$03E0`). A step: 2 bytes, the low nibble of the second =
number of objects; then per object a type byte (negative: scenery, `& $3F` = shape, then
2 bytes; positive: a car, then 3 bytes). A scenery object is created at `$032D`
(`STA 0,X`, U = record + 1): HYPERCHASE (IN 3D) notes the record of each object there.
Telegraph poles: `$03FC`-`$0405`, `$041D`/`$0423` (among fir trees), `$048A`-`$0493`,
`$056E`-`$058D` (the last series of the lap).
