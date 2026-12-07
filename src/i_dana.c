/*-----------------------------------------------------------------------------
 *
 *
 *  Copyright (C) 2023-2026 Frenkel Smeijers
 *  Copyright (C) 2026 DANA-doom
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public License
 *  as published by the Free Software Foundation; either version 3
 *  of the License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 * DESCRIPTION:
 *      System code for the AlphaSmart Dana without Palm OS: keyboard and
 *      touch, sound effects through PWM1, the 35 Hz clock, memory, the
 *      WAD file from the SD card, errors and the entry point.
 *      Structure taken from i_ast.c and i_mac.c of Doom8088: Motorola
 *      68000 Edition (https://github.com/FrenkelS/Doom8088ST, GPLv2+).
 *
 *-----------------------------------------------------------------------------*/

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doomdef.h"
#include "doomtype.h"
#include "compiler.h"
#include "d_main.h"
#include "i_system.h"
#include "w_wad.h"
#include "z_zone.h"

#include "globdata.h"

#include "dana.h"
#include "hw.h"
#include "sdcard.h"


#define R8(a)  (*(volatile uint8_t  *)(a))
#define R16(a) (*(volatile uint16_t *)(a))
#define R32(a) (*(volatile uint32_t *)(a))


void I_InitGraphicsHardwareSpecificCode(void);
void I_ShutdownGraphics(void);


uint8_t dana_framebuffer[DANA_FB_STRIDE * 160] __attribute__((aligned(4)));


//**************************************************************************************
//
// Screen code
//

void I_InitGraphics(void)
{
	I_InitGraphicsHardwareSpecificCode();
}


static uint32_t fps_frames, fps_start;

void dana_frame_done(void)
{
	uint32_t now;

	STATS->frames++;
	fps_frames++;
	now = clock_raw32k();
	if (now - fps_start >= 65536)           // ~2 s
	{
		STATS->fps10 = fps_frames * 10 * 32768 / (now - fps_start);
		fps_frames = 0;
		fps_start = now;
	}
}


//**************************************************************************************
//
// Keyboard and touch
//
// Physical Dana key codes from bios/dana_keymap.h of EmuTOS (branch `dana` of
// davidgiven/emutos, GPLv2+). The controls follow Doom8088: Ctrl fires,
// Space or Enter uses, Alt strafes, Shift runs, Tab shows the map and Esc
// opens the menu. Letters are passed on for cheats and the menu.
//

#define KEY_NONE 0xff

static uint8_t doomkey(uint8_t code)
{
	static const char letters[][2] = {
		{0x3b,'q'},{0x3c,'w'},{0x3d,'e'},{0x3a,'r'},{0x0a,'t'},{0x08,'y'},{0x38,'u'},{0x37,'i'},{0x35,'o'},{0x34,'p'},
		{0x2b,'a'},{0x2c,'s'},{0x2d,'d'},{0x2a,'f'},{0x1a,'g'},{0x18,'h'},{0x28,'j'},{0x27,'k'},{0x25,'l'},
		{0x6b,'z'},{0x6c,'x'},{0x6d,'c'},{0x6a,'v'},{0x7a,'b'},{0x78,'n'},{0x68,'m'},
	};

	switch (code)
	{
		case 0x70: return KEYD_UP;
		case 0x12: return KEYD_DOWN;
		case 0x72: return KEYD_LEFT;
		case 0x71: return KEYD_RIGHT;
		case 0x7b:                          // left Ctrl
		case 0x0c: return KEYD_B;           // Caps Lock (where Ctrl sits on a PC keyboard)
		case 0x46: return KEYD_STRAFE;      // left Alt
		case 0x7e:                          // Space
		case 0x2e: return KEYD_A;           // Enter
		case 0x09:                          // left Shift
		case 0x69: return KEYD_SPEED;       // right Shift
		case 0x0b: return KEYD_SELECT;      // Tab
		case 0x73:                          // Esc
		case 0x0f: return KEYD_START;       // On/off key
		case 0x67: return KEYD_L;           // ,
		case 0x65: return KEYD_R;           // .
		case 0x44: return KEYD_MINUS;       // -
		case 0x47: return KEYD_PLUS;        // =
		case 0x04: return KEYD_BRACKET_LEFT;
		case 0x07: return KEYD_BRACKET_RIGHT;
	}

	for (size_t i = 0; i < sizeof(letters) / sizeof(letters[0]); i++)
		if ((uint8_t)letters[i][0] == code)
			return letters[i][1];

	return KEY_NONE;
}


static int iabs(int v)
{
	return v < 0 ? -v : v;
}


// Touch: D-pad on the left band, USE and FIRE on the right band.
// Returns up to 2 Doom keys held by the pen.
static int16_t touchkeys(const hw_input *in, uint8_t *out)
{
	if (!in->touching)
		return 0;

	int dx = in->tx - DPAD_CX;
	int dy = in->ty - DPAD_CY;
	int16_t n = 0;
	if (iabs(dx) <= DPAD_R && iabs(dy) <= DPAD_R)
	{
		if (dx >  10) out[n++] = KEYD_RIGHT;
		if (dx < -10) out[n++] = KEYD_LEFT;
		if (dy >  10 && n < 2) out[n++] = KEYD_DOWN;
		if (dy < -10 && n < 2) out[n++] = KEYD_UP;
		return n;
	}

	dx = in->tx - BTN_USE_CX; dy = in->ty - BTN_USE_CY;
	if (dx * dx + dy * dy <= (BTN_R + 4) * (BTN_R + 4))
	{
		out[0] = KEYD_A;
		return 1;
	}

	dx = in->tx - BTN_FIRE_CX; dy = in->ty - BTN_FIRE_CY;
	if (dx * dx + dy * dy <= (BTN_R + 4) * (BTN_R + 4))
	{
		out[0] = KEYD_B;
		return 1;
	}

	return 0;
}


#define MAXHELD 10
static uint8_t heldkeys[MAXHELD];
static int16_t numheld;


void I_InitKeyboard(void)
{
	numheld = 0;
}


static boolean contains(const uint8_t *keys, int16_t n, uint8_t k)
{
	for (int16_t i = 0; i < n; i++)
		if (keys[i] == k)
			return true;
	return false;
}


static void postkey(evtype_t type, uint8_t k)
{
	d_event_t ev;
	ev.type  = type;
	ev.data1 = k;
	D_PostEvent(&ev);
}


void I_StartTic(void)
{
	hw_input in;
	uint8_t now[MAXHELD];
	int16_t n = 0;

	hw_poll(&in);

	for (int16_t i = 0; i < 8; i++)
	{
		if (in.keys[i] == 0)
			continue;
		uint8_t k = doomkey(in.keys[i]);
		if (k != KEY_NONE && !contains(now, n, k) && n < MAXHELD)
			now[n++] = k;
	}

	uint8_t t[2];
	int16_t nt = touchkeys(&in, t);
	for (int16_t i = 0; i < nt; i++)
		if (!contains(now, n, t[i]) && n < MAXHELD)
			now[n++] = t[i];

	for (int16_t i = 0; i < numheld; i++)
		if (!contains(now, n, heldkeys[i]))
			postkey(ev_keyup, heldkeys[i]);

	for (int16_t i = 0; i < n; i++)
		if (!contains(heldkeys, numheld, now[i]))
			postkey(ev_keydown, now[i]);

	memcpy(heldkeys, now, n);
	numheld = n;
}


//**************************************************************************************
//
// Audio: digital sound effects (unsigned 8 bits, 11025 Hz) through PWM1.
// Registers per DANA-emu src/mame/skeleton/alphasdana_pwm.h (VZ 15.4), as in
// DANAboy's src/sound.c. One channel, like Doom8088 on the Macintosh.
//

#define IMR     R32(0xfffff304)
#define PBSEL   R8 (0xfffff40b)
#define PLLFSR  R16(0xfffff202)
#define PWMC1   R16(0xfffff500)
#define PWMS1B  R8 (0xfffff503)
#define PWMP1   R16(0xfffff504)
#define TCTL2   R16(0xfffff610)
#define TPRER2  R16(0xfffff612)
#define TCMP2   R16(0xfffff614)
#define TCN2    R16(0xfffff618)

#define PWM_IRQ    0x0080
#define PWM_IRQEN  0x0040
#define PWM_FIFOAV 0x0020
#define PWM_EN     0x0010
#define IMR_PWM1   (1ul << 7)
#define PWM_VECTOR 70                       // IVR 0x40 + level 6

#define SAMPLE_RATE 11025u

static boolean soundOn;
static int16_t firstsfx;
static const uint8_t *sndLump;
static volatile const uint8_t *snd_ptr, *snd_end;


__attribute__((interrupt_handler)) static void pwm_isr(void)
{
	const uint8_t *p = (const uint8_t *)snd_ptr, *e = (const uint8_t *)snd_end;
	uint16_t c = PWMC1;                     // reading PWMC1 clears the IRQ
	while ((c & PWM_FIFOAV) && p < e)
	{
		PWMS1B = *p++;
		STATS->sound_samples++;
		c = PWMC1;
	}
	snd_ptr = p;
	if (p >= e)                             // done: silence the interrupt
		PWMC1 = c & ~(PWM_IRQ | PWM_IRQEN);
}


// SYSCLK via TMR2 (SYSCLK/256) against 1/8 s of the 32 kHz clock (PLLFSR).
static uint32_t measure_sysclk(void)
{
	uint16_t start, then = PLLFSR & 0x8000;
	int edges = 0;
	TCTL2 = 0;
	TPRER2 = 255;
	TCMP2 = 0xffff;
	TCTL2 = 0x0100 | (1 << 1) | 1;          // FRR, SYSCLK, enabled
	while ((PLLFSR & 0x8000) == then)
		;
	then ^= 0x8000;
	start = TCN2;
	while (edges < 8192)                    // 8192 edges = 1/8 s
	{
		uint16_t now = PLLFSR & 0x8000;
		if (now != then) { then = now; edges++; }
	}
	return (uint32_t)(uint16_t)(TCN2 - start) * 256 * 8;
}


void DMX_Play(sfxenum_t id)
{
	if (!soundOn)
		return;

	PWMC1 = PWMC1 & ~(PWM_IRQ | PWM_IRQEN);
	snd_ptr = snd_end = NULL;

	if (sndLump != NULL)
		Z_ChangeTagToCache(sndLump);

	sndLump = W_TryGetLumpByNum(firstsfx + id);
	if (sndLump == NULL)
		return;

	uint16_t len = W_LumpLength(firstsfx + id);
	snd_ptr = sndLump;
	snd_end = sndLump + len;
	PWMC1 = (uint16_t)((PWMC1 & ~PWM_IRQ) | PWM_IRQEN);
}


void DMX_Init(void)
{
	uint32_t sysclk = measure_sysclk();
	STATS->sysclk = sysclk;
	if (sysclk < 1000000)
		return;

	// step = (PRESCALER+1) * 2 clocks, period = PWMP1 + 2 steps.
	uint32_t presc = sysclk / (2u * 256u * SAMPLE_RATE);
	if (presc > 127) presc = 127;
	uint32_t step = (presc + 1) * 2;
	uint32_t total = (sysclk / step + SAMPLE_RATE / 2) / SAMPLE_RATE;
	if (total > 256) total = 256;
	if (total < 32) total = 32;

	volatile uint32_t *vec = 0;
	__asm__("" : "+a"(vec));
	vec[PWM_VECTOR] = (uint32_t)pwm_isr;
	PBSEL &= ~0x80;                         // PB7 = PWMO1
	PWMC1 = 0;
	PWMC1 = (uint16_t)(presc << 8) | PWM_EN;
	PWMP1 = (uint16_t)((total - 2) << 8);
	IMR &= ~IMR_PWM1;
	__asm__ volatile("andiw #0xf8ff, %%sr\n\t oriw #0x0500, %%sr" ::: "cc");  // let level 6 through
	soundOn = true;
}


void DMX_Init2(void)
{
	if (soundOn)
		firstsfx = W_GetNumForName("DSPISTOL") - 1;
}


void DMX_Shutdown(void)
{
	if (soundOn)
		PWMC1 = 0;
	soundOn = false;
}


//**************************************************************************************
//
// Returns time in 1/35th second tics: TMR1 runs free at 32768 Hz.
//

int32_t I_GetTime(void)
{
	uint32_t t = clock_raw32k();
	int32_t tics = (t >> 15) * TICRATE + (((t & 32767) * TICRATE) >> 15);
	STATS->tics = tics;
	return tics;
}


void I_InitTimer(void)
{
	clock_init();
}


//**************************************************************************************
//
// Memory
//

uint8_t __far* I_ZoneBase(uint32_t *heapSize)
{
	*heapSize = ZONE_END - ZONE_START;
	return (uint8_t *)ZONE_START;
}


//**************************************************************************************
//
// The WAD file, loaded whole from the SD card to WAD_START, read through a
// minimal stdio (see libc.c).
//

uint32_t dana_wad_size;


//**************************************************************************************
//
// Exit code: there is no system to return to, so the Dana stops.
// Messages go to UART1 (and to the screen through panel_message).
//

static void I_Shutdown(void)
{
	I_ShutdownSound();
}


static void halt(void)
{
	for (;;)
		__asm__ volatile("stop #0x2700");
}


void I_Quit(void)
{
	I_Shutdown();
	panel_message(dana_framebuffer, "QUIT");
	printf("\r\nQuit\r\n");
	halt();
}


void I_Error(const char *error, ...)
{
	char buf[128];
	va_list argptr;

	I_Shutdown();

	va_start(argptr, error);
	vsnprintf(buf, sizeof(buf), error, argptr);
	va_end(argptr);
	printf("%s\r\n", buf);
	STATS->state = 4;
	panel_message(dana_framebuffer, "ERROR");
	halt();
}


void exit(int status)
{
	printf("exit %d\r\n", status);
	halt();
}


//**************************************************************************************
//
// Exceptions: report over UART1 instead of falling into the Palm ROM.
//

extern const uint32_t exc_table[46];

static void exc_install(void)
{
	volatile uint32_t *vec;
	__asm__("" : "=a"(vec) : "0"(8));       // vector 2 (the table is at 0)
	for (int v = 0; v < 46; v++)
		vec[v] = exc_table[v];
}


static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)rd16(p) << 16 | rd16(p + 2); }

void exc_report(const uint8_t *regs)
{
	uint16_t n = rd16(regs + 64);
	const uint8_t *f = regs + 66;
	STATS->state = 5;
	if (n == 2 || n == 3)                   // bus / address error: 68000 long frame
		printf("EXC %u PC=%08lx SR=%04x ADDR=%08lx IR=%04x\r\n", n, (unsigned long)rd32(f + 10),
		       rd16(f + 8), (unsigned long)rd32(f + 2), rd16(f + 6));
	else
		printf("EXC %u PC=%08lx SR=%04x\r\n", n, (unsigned long)rd32(f + 2), rd16(f));
	for (int r = 0; r < 16; r++)
		printf("%c%d=%08lx%s", r < 8 ? 'D' : 'A', r & 7, (unsigned long)rd32(regs + r * 4), (r & 3) == 3 ? "\r\n" : " ");
	panel_message(dana_framebuffer, "CRASH");
}


//**************************************************************************************
//
// Entry point, called by start.S.
//

int main(void)
{
	static const char * const argv_normal[] = {"doom", NULL};
#if defined TIMEDEMO
	static const char * const argv_timedemo[] = {"doom", "-timedemo", "demo3", NULL};
	const char * const *argv = argv_timedemo;
	int argc = 3;
	(void)argv_normal;
#else
	const char * const *argv = argv_normal;
	int argc = 1;
#endif
#if defined NOSOUND
	static const char * const argv_nosound[] = {"doom", "-nosound", NULL};
	argv = argv_nosound;
	argc = 2;
#endif

	exc_install();
	memset((void *)STATS, 0, sizeof(*STATS));
	STATS->magic = 0x444f4f4d;              // 'DOOM'
	STATS->state = 1;

	hw_init(dana_framebuffer);
	clock_init();
	panel_draw(dana_framebuffer);
	printf("DANA-doom (Doom8088: Motorola 68000 Edition core)\r\n");

	dana_wad_size = sd_load_file(WAD_FILE, (uint8_t *)WAD_START, WAD_MAX);
	STATS->wad_size = dana_wad_size;
	if (dana_wad_size == 0)
	{
		STATS->state = 4;
		panel_message(dana_framebuffer, "NO WAD");
		printf("Copy " WAD_FILE " to the SD card (see README)\r\n");
		halt();
	}
	STATS->state = 2;

	fps_start = clock_raw32k();
	STATS->state = 3;
	D_DoomMain(argc, argv);
	return 0;
}
