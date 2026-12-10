/*
 * i_danast.c - DANA-doom status display. The 3D view fills the centre band
 * (240x160), so the status bar moves to the side bands: ammo, health and
 * armor on the left; face, owned weapons, keys and the ammo table on the
 * right. The figures are Doom's own status bar graphics from the WAD, drawn
 * at twice their size; the labels and boxes come from tools/genpanel.py.
 * Only what changed since the last frame is drawn again.
 *
 * Copyright (C) 2026 DANA-doom. GPLv3 or later (see COPYING).
 */
#include <stdint.h>
#include <string.h>

#include "doomdef.h"
#include "d_player.h"
#include "d_items.h"
#include "globdata.h"
#include "r_defs.h"
#include "st_stuff.h"
#include "w_wad.h"

#include "dana.h"
#include "panel_assets.h"

#define FB dana_framebuffer

/* Sets pixel (x, y) of the LCD to v (0 white .. 3 black). */
static inline void pset(int16_t x, int16_t y, uint8_t v)
{
	uint8_t *p = FB + y * DANA_FB_STRIDE + (x >> 2);
	uint8_t sh = 6 - ((x & 3) << 1);
	*p = (*p & ~(3 << sh)) | (v << sh);
}

static void clear(int16_t x, int16_t y, int16_t w, int16_t h)
{
	for (int16_t j = 0; j < h; j++)
		for (int16_t i = 0; i < w; i++)
			pset(x + i, y + j, 0);
}

/* Draws a WAD patch at twice its size, top left at (x, y), offsets ignored.
 * In the Dana WAD each pixel byte holds the gray level in its top 2 bits.
 * tone < 0 keeps the patch's own grays. Otherwise only the lightest
 * pixels (the glyph) are drawn, in that gray: the small status digits are
 * light on a dark drop shadow, which in 4 grays turns them into blocks. */
static void patch2x(int16_t x, int16_t y, int16_t lump, int16_t tone)
{
	const patch_t *patch = W_GetLumpByNum(lump);
	int16_t width = patch->width;

	for (int16_t col = 0; col < width; col++)
	{
		const column_t *column = (const column_t *)((const uint8_t *)patch + (uint16_t)patch->columnofs[col]);
		while (column->topdelta != 0xff)
		{
			const uint8_t *src = (const uint8_t *)column + 3;
			int16_t yy = y + column->topdelta * 2;
			for (int16_t n = column->length; n; n--, yy += 2)
			{
				uint8_t v = *src++ >> 6;
				int16_t xx = x + col * 2;
				if (tone >= 0)
				{
					if (v)
						continue;
					v = tone;
				}
				pset(xx, yy, v); pset(xx + 1, yy, v);
				pset(xx, yy + 1, v); pset(xx + 1, yy + 1, v);
			}
			column = (const column_t *)((const uint8_t *)column + column->length + 4);
		}
	}
}

/* Our own 2 bpp bitmap (genpanel.py), w a multiple of 4, x anywhere. */
static void bitmap(int16_t x, int16_t y, const unsigned char *src, int16_t w, int16_t h)
{
	for (int16_t j = 0; j < h; j++)
		for (int16_t i = 0; i < w; i++)
			pset(x + i, y + j, (src[j * (w / 4) + i / 4] >> (6 - ((i & 3) << 1))) & 3);
}

static int16_t tallnum[10], shortnum[10], keylumps[NUMCARDS];

static void lumps(void)
{
	char name[9];
	for (int16_t i = 0; i < 10; i++)
	{
		strcpy(name, "STGANUM0"); name[7] = '0' + i; tallnum[i]  = W_GetNumForName(name);
		strcpy(name, "STYSNUM0"); name[7] = '0' + i; shortnum[i] = W_GetNumForName(name);
	}
	for (int16_t i = 0; i < NUMCARDS; i++)
	{
		strcpy(name, "STKEYS0"); name[6] = '0' + i; keylumps[i] = W_GetNumForName(name);
	}
}

/* Big number centred on cx inside a left-band box; -1 draws nothing. */
static void bignum(int16_t box, int16_t value, boolean percent)
{
	int16_t y = ST_BOX_Y(box) + ST_BIG_DY;
	clear(ST_BIG_X0, y, ST_BIG_W, ST_BIG_H);
	if (value < 0)
		return;

	char s[6];
	int16_t n = 0, v = value;
	do { s[n++] = v % 10; v /= 10; } while (v && n < 5);

	int16_t w = n * ST_BIG_CW + (percent ? ST_PERCENT_W : 0);
	int16_t x = ST_BAND_CX - w / 2;
	while (n--)
	{
		patch2x(x, y, tallnum[(int16_t)s[n]], -1);
		x += ST_BIG_CW;
	}
	if (percent)
		bitmap(x, y, st_percent, ST_PERCENT_W, ST_BIG_H);
}

/* Small number right-aligned so that its last digit ends at xr. */
static void smallnum(int16_t xr, int16_t y, int16_t value)
{
	clear(xr - 3 * ST_SMALL_CW, y, 3 * ST_SMALL_CW, ST_SMALL_H);
	int16_t x = xr - ST_SMALL_CW;
	do {
		patch2x(x, y, shortnum[value % 10], 3);
		value /= 10;
		x -= ST_SMALL_CW;
	} while (value);
}

/* What is on the screen now; -2 forces a redraw. */
static int16_t shown[32];
enum { SS_AMMO, SS_HEALTH, SS_ARMOR, SS_FACE, SS_ARMS, SS_KEYS = SS_ARMS + 6,
	SS_TABLE = SS_KEYS + NUMCARDS, SS_COUNT = SS_TABLE + 2 * NUMAMMO };

static boolean changed(int16_t slot, int16_t value)
{
	if (shown[slot] == value)
		return false;
	shown[slot] = value;
	return true;
}

void I_DrawStatus(void)
{
	static boolean init;
	const player_t *p = &_g_player;

	if (!init)
	{
		lumps();
		init = true;
		for (int16_t i = 0; i < SS_COUNT; i++)
			shown[i] = -2;
	}

	ammotype_t at = weaponinfo[p->readyweapon].ammo;
	int16_t ammo = at == am_noammo ? -1 : p->ammo[at];
	if (changed(SS_AMMO, ammo))
		bignum(0, ammo, false);
	if (changed(SS_HEALTH, p->health < 0 ? 0 : p->health))
		bignum(1, shown[SS_HEALTH], true);
	if (changed(SS_ARMOR, p->armorpoints))
		bignum(2, p->armorpoints, true);

	int16_t face = ST_FaceLump();
	if (changed(SS_FACE, face))
	{
		clear(ST_FACE_X, ST_FACE_Y, ST_FACE_W, ST_FACE_H);
		patch2x(ST_FACE_X, ST_FACE_Y, face, -1);
	}

	/* Weapons 2-7: yellow (dark) when owned, gray otherwise. */
	for (int16_t i = 0; i < 6; i++)
	{
		int16_t owned = p->weaponowned[i + 1] ? 1 : 0;
		if (changed(SS_ARMS + i, owned))
		{
			int16_t x = ST_ARMS_X + (i % 3) * ST_ARMS_DX;
			int16_t y = ST_ARMS_Y + (i / 3) * ST_ARMS_DY;
			clear(x, y, ST_SMALL_CW, ST_SMALL_H);
			patch2x(x, y, shortnum[i + 2], owned ? 3 : 1);
		}
	}

	for (int16_t i = 0; i < NUMCARDS; i++)
	{
		int16_t has = p->cards[i] ? 1 : 0;
		if (changed(SS_KEYS + i, has))
		{
			int16_t x = ST_KEYS_X + i * ST_KEYS_DX;
			clear(x, ST_KEYS_Y, ST_KEY_W, ST_KEY_H);
			if (has)
				patch2x(x, ST_KEYS_Y, keylumps[i], -1);
		}
	}

	for (int16_t i = 0; i < NUMAMMO; i++)
	{
		int16_t y = ST_TABLE_Y + i * ST_TABLE_DY;
		if (changed(SS_TABLE + 2 * i, p->ammo[i]))
			smallnum(ST_TABLE_CUR_XR, y, p->ammo[i]);
		if (changed(SS_TABLE + 2 * i + 1, p->maxammo[i]))
			smallnum(ST_TABLE_MAX_XR, y, p->maxammo[i]);
	}
}

/* After the panel is drawn again everything must be redrawn. */
void status_invalidate(void)
{
	for (int16_t i = 0; i < SS_COUNT; i++)
		shown[i] = -2;
}
