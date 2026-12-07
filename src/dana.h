/* dana.h - shared between the Dana platform code (src/) and the Doom8088
 * platform files i_dana.c and i_danav.c.
 *
 * Copyright (C) 2026 DANA-doom. GPLv3 or later (see COPYING).
 */
#ifndef DANA_H
#define DANA_H
#include <stdint.h>

/* Screen: three bands, 160 | 240 | 160 pixels (see README.md). */
#define DANA_FB_STRIDE   140                /* 560 pixels, 2 bpp */
#define LEFT_BAND_X      0
#define DOOM_BAND_X      160                /* Doom8088 screen, 240x160 */
#define RIGHT_BAND_X     400
#define BAND_W_SIDE      160

/* Memory map (everything below 4 MiB, like EmuTOS and DANAboy):
 * program at 0x2140, stack below 1 MiB, Doom zone 1-2 MiB,
 * WAD file 2 MiB-4 MiB. */
#define ZONE_START       0x100000ul
#define ZONE_END         0x200000ul
#define WAD_START        0x200000ul
#define WAD_MAX          0x1f0000ul

/* Test statistics at a fixed address, read by the dana-diag Lua scripts. */
typedef struct {
    uint32_t magic;                         /* 'DOOM' */
    uint32_t state;                         /* 1 init, 2 WAD loaded, 3 running, 4 error, 5 exception */
    uint32_t frames;                        /* I_FinishUpdate calls */
    uint32_t tics;                          /* I_GetTime */
    uint32_t wad_size;
    uint32_t fps10;                         /* frames per second x10, last ~2 s */
    uint32_t sound_samples;                 /* samples sent to PWM1 */
    uint32_t sysclk;
} dana_stats_t;
#define STATS ((volatile dana_stats_t *)0x1f00)

extern uint8_t dana_framebuffer[];
void dana_frame_done(void);                 /* after each I_FinishUpdate */
void panel_draw(uint8_t *fb);               /* side bands (panel.c) */
void panel_message(uint8_t *fb, const char *text);  /* one line, left band bottom */

/* Touch areas (pixels), shared with panel.c. */
#define DPAD_CX 80
#define DPAD_CY 106
#define DPAD_R  44
#define BTN_R   26
#define BTN_USE_CX  440
#define BTN_USE_CY  124
#define BTN_FIRE_CX 508
#define BTN_FIRE_CY 108
#endif
