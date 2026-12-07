/*
 * panel.c - the side bands of the screen (boxes and labels of the status
 * display) and the status messages in the left band.
 * The bitmaps come from tools/genpanel.py (src/panel_assets.h).
 *
 * Copyright (C) 2026 DANA-doom. GPLv3 or later (see COPYING).
 */
#include <stdint.h>
#include <string.h>

#include "dana.h"
#include "panel_assets.h"

static void blit(uint8_t *fb, int x, int y, const unsigned char *src, int w, int h)
{
    int row;
    for (row = 0; row < h; row++)
        memcpy(fb + (y + row) * DANA_FB_STRIDE + x / 4, src + row * (w / 4), w / 4);
}

void panel_draw(uint8_t *fb)
{
    int y;
    blit(fb, LEFT_BAND_X, 0, panel_left, PANEL_W, PANEL_H);
    blit(fb, RIGHT_BAND_X, 0, panel_right, PANEL_W, PANEL_H);
    for (y = 0; y < PANEL_H; y++)           /* Doom's band: black until it draws */
        memset(fb + y * DANA_FB_STRIDE + DOOM_BAND_X / 4, 0xff, 240 / 4);
    status_invalidate();
}

void panel_message(uint8_t *fb, const char *text)
{
    unsigned i;
    for (i = 0; i < sizeof msg_names / sizeof msg_names[0]; i++)
        if (strcmp(text, msg_names[i]) == 0) {
            blit(fb, LEFT_BAND_X, 0, msg_bitmaps[i], PANEL_W, MSG_H);
            return;
        }
}
