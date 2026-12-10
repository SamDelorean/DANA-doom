# DANA-doom handoff

Start here if you pick up this project.

## State (2026-12-10)
- Branch `doom8088-port`: the full port. Built with `gcc-m68k-linux-gnu`
  (GCC 13) on Debian/Ubuntu: `make` gives `build/dana-doom.bin` (~170 KB).
- Tested only in the `dana-diag` emulator (MAME-based, Palm OS UK 1.5 ROM,
  DanaRun from the SD card). Not yet tested on a physical Dana.
- What works there: boot through DanaRun, WAD from the SD card, title
  screen and demos, menus, sound effects through PWM1, E1M1 playable with the
  keyboard, status in the side bands.
- Speed (33 MHz VZ, emulated): about 14 FPS walking around E1M1 (capped at
  35); `TIMEDEMO=1` build playing demo 1 uncapped: about 10.8 FPS.

## Layout of the code
- `src/start.S`, `src/dana_hw.c`, `src/sdcard.c`, `src/panel.c`: boot, LCD,
  SD card and panel background, from DANAboy.
- `src/i_dana.c`: system layer for Doom8088 (zone memory, keyboard, 35 Hz
  timer, sound, WAD reading).
- `src/i_danav.c`: video, 2 bpp, 240x160 view copied into the centre band.
- `src/i_danast.c`: status in the side bands, drawn with the WAD's own
  status bar patches at 2x. Layout constants come from `tools/genpanel.py`
  (`src/panel_assets.h`).
- `third_party/doom8088`: the engine; every change is listed in its
  `README.DANA-doom.md`.
- `tools/jwadutil`: our changes to jWadUtil to build `DOOMDANA.WAD`
  (4 grays, big-endian). See `tools/README.md`. No WAD is ever committed.
- `tools/diag`: `run-dana-doom-diag.sh` and `dana_doom.lua`, the scripted
  run in `dana-diag` (keys, screenshots, `STATS` lines with FPS).

## Traps found so far
- Palm OS leaves junk in RAM: the zone is cleared in `I_ZoneBase`, or the
  sound channels start with garbage and the game hangs.
- GCC 13 for m68k reads members of packed structs with word/long moves
  even with `-mstrict-align`, an address error at odd addresses on the
  68000. The 15-byte linedef and 7-byte sidedef records are copied to an
  aligned buffer first (`p_setup.c`). Check any new packed struct.
- In 4 grays the small yellow status digits only read well when just their
  light pixels are drawn (`patch2x` tone argument).

## Binaries for testing without a compiler
Branch `binaries` holds `dana-doom.bin` and `dana-doom-timedemo.bin` built
from `doom8088-port`, so a test machine with only `dana-diag` can run them.

## Open items
- Test on a physical Dana (keyboard ghosting with several keys held, sound
  level, speed).
- Speed: profile the renderer; ideas are assembly column/span drawers and
  a lower detail mode.
- Episodes 2-4 need a registered `doom.wad` and the WAD tool to accept it.
- Music, saving and the pen are not supported.
