# DANA-doom

Doom for the AlphaSmart Dana, running without Palm OS: it boots like EmuTOS
and [DANAboy](https://github.com/SamDelorean/DANAboy) (Palm OS -> DanaRun ->
takeover). The game engine is
[Doom8088: Motorola 68000 Edition](https://github.com/FrenkelS/Doom8088ST) by
Frenkel Smeijers, unmodified, in [`third_party/doom8088`](third_party/doom8088).
DANA-doom provides the Dana platform code: LCD, keyboard, touch, SD card,
sound and the 35 Hz clock.

**Status: first port, not yet tested on a physical Dana.**

![Screen](docs/screen_3x.png)

## Screen
LCD 560x160, 4 grays, in three bands like DANAboy:

| Band | Pixels | Content |
| --- | --- | --- |
| Left | x 0-159 | Title and touch D-pad (move and turn) |
| Centre | x 160-399 | Doom8088's screen, 240x160: 3D view 240x128 (60 columns, 4 pixels each) and status bar 240x32 |
| Right | x 400-559 | Key reminder and touch USE / FIRE buttons |

## Keyboard
| Action | Keys |
| --- | --- |
| Walk and turn | Arrow keys |
| Fire | Ctrl (or Caps Lock) |
| Use / open doors | Space or Enter |
| Strafe | Alt + arrows, or `,` and `.` |
| Run | Shift |
| Automap | Tab (`-` and `=` zoom) |
| Weapon down / up | `[` and `]` |
| Menu | Esc |

Doom8088's cheats work too (IDDQD, IDKFA, IDRATE for the frame rate...).

## What is supported
As in Doom8088: Doom 1 Episode 1 only (shareware WAD), digital sound effects
(one channel, through PWM1), no music, no saving, flat floors and ceilings,
no light diminishing.

## Quick start
1. Build `DOOMDANA.WAD` from your own `doom1.wad` (see
   [tools/README.md](tools/README.md)). No WAD is distributed here.
2. `make` (needs `gcc-m68k-linux-gnu`) produces `build/dana-doom.bin`.
3. On a FAT SD card, copy `build/dana-doom.bin` as `/KERNEL.IMG`,
   `DOOMDANA.WAD` to the root and DanaRun (`danarun.prc`, from
   [its source](https://github.com/davidgiven/emutos/tree/dana/tools/danarun))
   to `/PALM/LAUNCHER/`. Or `make sd DANA_EMU=../DANA-emu WAD=DOOMDANA.WAD`.
4. On the Dana, open DanaRun from the Palm OS launcher. To quit, reset the Dana.

## Licence
GPL version 3 or later ([COPYING](COPYING)). The Doom8088 engine is GPL
version 2 or later ([third_party/doom8088/LICENSE](third_party/doom8088/LICENSE));
the boot, LCD, keyboard and SD card code comes from DANAboy, adapted from EmuTOS
(GPL version 2 or later). Doom is a trademark of id Software; DANA-doom is not
affiliated with id Software.
