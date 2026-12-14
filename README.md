# DANA-doom

Doom for the AlphaSmart Dana, running without Palm OS: it boots like EmuTOS
and [DANAboy](https://github.com/SamDelorean/DANAboy) (Palm OS -> DanaRun ->
takeover). The game engine is
[Doom8088: Motorola 68000 Edition](https://github.com/FrenkelS/Doom8088ST) by
Frenkel Smeijers, in [`third_party/doom8088`](third_party/doom8088) with a few
small changes listed there. DANA-doom provides the Dana platform code: LCD,
keyboard, SD card, sound, the 35 Hz clock and the status display.

**Status: first port. In the `dana-diag` emulator E1M1 is playable at about
14 FPS, with sound; not yet tested on a physical Dana.** See
[docs/HANDOFF.md](docs/HANDOFF.md).

![Screen](docs/screen_3x.png)

## Screen
LCD 560x160, 4 grays, in three bands like DANAboy:

| Band | Pixels | Content |
| --- | --- | --- |
| Left | x 0-159 | Ammo of the current weapon, health and armor |
| Centre | x 160-399 | 3D view at full height, 240x160 (120 columns, 2 pixels each); menus and intermissions |
| Right | x 400-559 | Face, owned weapons (2-7), keys and the ammo table |

The status figures are Doom's own status bar graphics, drawn at twice their
size. The pen is not used: the game is played with the keyboard.

## Keyboard
The classic PC Doom keys:

| Action | Keys |
| --- | --- |
| Walk and turn | Arrow keys |
| Fire | Ctrl (or Caps Lock) |
| Use / open doors | Space or Enter |
| Strafe | Alt + arrows, or `,` and `.` |
| Run | Shift |
| Automap | Tab (`-` and `=` zoom) |
| Pick a weapon | `1` to `7` |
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

## Author
DANA-doom is a project by Samuel Corona ([samuelcorona.ing](https://samuelcorona.ing/en/index.html),
GitHub [@SamDelorean](https://github.com/SamDelorean)). Its background and
development are described in the article
[DANA-doom: Doom on an AlphaSmart Dana](https://samuelcorona.ing/en/dana-doom.html)
([Spanish version](https://samuelcorona.ing/dana-doom.html)).

## Licence
GPL version 3 or later ([COPYING](COPYING)). The Doom8088 engine is GPL
version 2 or later ([third_party/doom8088/LICENSE](third_party/doom8088/LICENSE));
the boot, LCD, keyboard and SD card code comes from DANAboy, adapted from EmuTOS
(GPL version 2 or later). Doom is a trademark of id Software; DANA-doom is not
affiliated with id Software.
