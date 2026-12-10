# Doom8088: Motorola 68000 Edition (engine)

Copied from https://github.com/FrenkelS/Doom8088ST at commit
`1b359d393c3cb51251e36e817ea349c0b7f33630` (2026-08-09): the portable engine
sources and `LICENSE` (GPL version 2). The platform files of the other
machines (`i_ast*`, `i_mac*`, `i_ql*`, `i_3b1*`, `i_ibm.c`, `i_vcgabw.c`,
`i_dummy*`) and the build scripts are left out. The Dana platform files are in
`src/i_dana.c` and `src/i_danav.c`; the video one is based on `i_vcga.c` of
https://github.com/FrenkelS/Doom8088.

## Changes for DANA-doom
All are inside `#if defined DANA_DOOM` (or `VIEWWINDOWHEIGHT < SCREENHEIGHT`),
so the other platforms build as before:

- `doomdef.h`, `g_game.c`: keys `KEYD_WEAPON1`..`KEYD_WEAPON1 + 6` select a
  weapon directly, as the number keys 1-7 do in PC Doom (1 picks the chainsaw
  when it is owned and not in hand).
- `r_draw.c`: the weapon sprite keeps the screen's vertical scale (160/200)
  when the view is as tall as the screen (`VIEWWINDOWHEIGHT=160`).
- `d_main.c`, `i_system.h`, `i_video.h`: with a full-height view the status
  bar is not drawn over it; `I_DrawStatus()` (in `src/i_danast.c`) shows the
  status in the side bands instead.
- `st_stuff.c`, `st_stuff.h`: `ST_FaceLump()` returns the face to show.
- `p_setup.c`: each 15-byte linedef and 7-byte sidedef record is copied to an aligned buffer
  before use; GCC 13 reads the `vertex16_t` inside the packed struct with
  word moves, an address error on a 68000 at odd addresses.
