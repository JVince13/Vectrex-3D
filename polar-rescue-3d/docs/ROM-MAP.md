<!-- POLAR RESCUE 3D - Copyright (C) 2026 Jerome V. (J.Vince) ; GNU GPL v3 ou ulterieure. -->
# Polar Rescue (1983, GCE) — what the port relies on

Cartridge image: 8192 bytes, two versions known. The image is never modified:
it runs as-is in the emulator. The addresses below are only *observed* (PC
values while the game draws, found with `tools/trace_pr.c`), never patched.

| | POLAR RESCUE | POLAR RESCUE RED ALERT (`[a1]`) |
|---|---|---|
| CRC32 | `A7471784` | `AD844645` |
| messages | BATTLE MODE, DOCKING MODE, SUBMARINE READY FOR LAUNCH | RED ALERT, DOCKING, SUBMARINE READY CAPTAIN |
| first instruction | `$001F` | `$001F` |
| end of a picture | `$097B` (its own wait for timer 2, `$097E`–`$0982`) | `$F192` (`Wait_Recal`, at `$089F`) |
| object loop: update, draw, next | `$0773`, `$077B`, `$077D` (17-byte slots `$C8F1`–`$CA88`) | `$070C`, `$0710`, `$0712` (16-byte slots `$C900`–`$C9EF`) |
| object type, explosion counter | slot +7, slot +14 | slot +7, slot +13 |
| rescue base (drawing call) | `$07F8` | `$0787` |
| text printer (U = string) | `$1055` | `$1033` |
| damage, oxygen (BCD), sonar on | `$C8D7`, `$C8B0`, `$C8C2` | `$C8C1`, `$C8C0`, `$C8D2` |

## Drawing calls → object

A *marker* is the cartridge instruction (a JSR) that leads to a drawing:
every line drawn until that call returns (the stack back where it was) is
that object's. A weak marker (w) counts only when no other is active.

| object | POLAR RESCUE | RED ALERT | colour | depth |
|---|---|---|---|---|
| tunnel | `$01E9` | `$01ED` | cyan | each frame by its size (small = far) |
| hull + window line (dotted hexagon = dial) | `$09A3` | `$08BC` | green (dial yellow) | dashboard |
| needles | `$09D7`, `$09E2` | `$08EF`, `$08FA` | red | dashboard |
| gauges | `$0AB9`, `$0AD6`, `$0B17` | `$09CC`, `$09E9` | green | dashboard |
| gauge triangle left / right | `$0AC7` / `$0AF9` | `$09DA` / `$0A0C` | as damage / oxygen | dashboard |
| counter damage (left) / oxygen (right) | `$0A8F` / `$0AA2` | `$09A7` / `$09BA` | by value | dashboard |
| arrow to the base | `$0A79` | `$0991` | cyan | dashboard |
| score | `$0BF1` | `$0A64`, `$0A78` | blue | dashboard |
| lives | `$0BC2` | `$0A49` | green | dashboard |
| messages | `$0BFF`, `$0C0D`, `$0C3E`, `$1041` (w) | `$0A86`, `$0AC0`, `$101F` (w) | by text: ALERT/BATTLE red, DOCK cyan, the launch message rows green and blue by turns, others blue | screen |
| sea surface | `$059D` | `$0584` | blue | far |
| bubbles | `$0C9D` | `$11F5` (w) | blue | by size |
| explosion (lines from the centre) | `$0509`, `$0510` | `$04E4`, `$04EB` | blue | by size |
| maelstrom swirl | `$072A` | `$06C1` | blue | far |
| ice bursting on the window | `$1453` | `$1447` | white | on the window |
| sonar dot | `$0B7A` | (objects drawn as dots, sonar on) | red | screen |

## Objects of the object table (by type)

| type | created at (POLAR RESCUE) | object | colour |
|---|---|---|---|
| 0 | `$030B` (button 4) | your torpedo | magenta |
| 1 | `$188F` (by an enemy lined up on you) | enemy torpedo | brown |
| 2 | `$0636` | maelstrom | blue |
| 3 | `$05D6` | enemy boat (9 views by heading, lists `$1CCA`…) | brown |
| 4 | `$0640` | drifting ice (animated, lists from `$1C51`) | white |

An exploding object (its counter not 0) is drawn in blue, the ice staying
white. An object's depth comes from the size it is drawn at: from the far
end (size 0) to just behind the window (9000 beam units and more).

## Depth
Dashboard −2600 (in front), the window −1900, the nearest world object −1500,
the tunnel's mouth −1200, the maelstrom +2200, the sea surface +2600, the
farthest +3600; the square root of the size gives the near objects more room.
The relief level (0..10, 8 = as above) scales everything; the convergence
(−5..+5, 300 a step) moves all of it.

## Buttons
Button 1: sonar; 2 and 3: speed; 4: fire. The program jumping back to the
console's start (`$F000`–`$F0FF`) is a first start again: title page,
presentation.

## The wheel
Narrow Escape wheel as Vide models it: per eye blue 60°, green 64°, red 56°,
then 180° black (`core/wheels.c`).
