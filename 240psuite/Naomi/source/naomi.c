/* 
 * 240p Test Suite
 * Copyright (C)2011 Artemio Urbina
 *
 * This file is part of the 240p Test Suite
 *
 * The 240p Test Suite is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * The 240p Test Suite is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with 240p Test Suite; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

/*
 * What is different in the Naomi: which video signal can be used, and the panel.
 *
 * The board has no cable detection. DIP switch 1 says which monitor is
 * connected, ON for 15khz and OFF for 31khz, and an arcade monitor can be
 * damaged by the wrong one. KallistiOS always assumes 31khz, so its functions
 * that set a mode are replaced here with the linker option --wrap. The rest of
 * the suite asks vid_check_cable(), which returns CT_RGB for 15khz and CT_VGA
 * for 31khz, and picks its modes as it does with the cables of a Dreamcast.
 *
 * KallistiOS sets the first mode before the switch can be read. Until then the
 * signal that the BIOS was sending is kept, since it follows the same switch.
 */

#include <kos.h>
#include <stdlib.h>
#include <string.h>

#include "naomi.h"
#include "../../Dreamcast/PVR/controller.h"

#define VCLK_31KHZ		(1 << 23)	// PVR_FB_CFG_1, 27mhz pixel clock instead of 13.5
#define PVR_SYNC_WIDTH	0x00e0		// has no name in KallistiOS
#define WIDTH_15KHZ		0x07d6cc57	// what the BIOS sets for each one
#define WIDTH_31KHZ		0x03f19351
#define DIP_FIRST		3			// equal readings needed to believe the switch
#define DIP_CHANGE		60			// and to follow it when it is moved later

static int				bios_signal = -1;
static uint32			bios_width = 0;
static volatile int		signal_type = -1;
static vid_mode_t		mode_15khz;

static volatile uint32	panel_updates = 0;
static int				dip_last = -1, dip_count = 0;

void __real_vid_set_mode(int dm, vid_pixel_mode_t pm);
void __real_vid_set_mode_ex(vid_mode_t *mode);
int  __real_pvr_init_defaults(void);
int  __real_hardware_sys_mode(int *region);

// Emulators can have the value of a Dreamcast in the register for this, and then
// KallistiOS does not start the driver of the panel
int __wrap_hardware_sys_mode(int *region)
{
	__real_hardware_sys_mode(region);
	return HW_TYPE_NAOMI;
}

int NaomiBIOSSignal()
{
	if(bios_signal < 0)
	{
		bios_signal = (PVR_GET(PVR_FB_CFG_1) & VCLK_31KHZ) ? CT_VGA : CT_RGB;
		bios_width = PVR_GET(PVR_SYNC_WIDTH);
	}
	return bios_signal;
}

// KallistiOS leaves the width of the sync pulses as the BIOS set it, which is
// only right until the switch is moved
static void SetSyncWidth(int signal)
{
	if(signal == bios_signal && bios_width)
		PVR_SET(PVR_SYNC_WIDTH, bios_width);
	else
		PVR_SET(PVR_SYNC_WIDTH, signal == CT_VGA ? WIDTH_31KHZ : WIDTH_15KHZ);
}

int8_t __wrap_vid_check_cable(void)
{
	if(signal_type < 0)
		signal_type = NaomiBIOSSignal();
	return signal_type;
}

// The same registers as vid_set_mode_ex() in KallistiOS for a TV. The cable
// type in the AICA is not changed, it is for the video encoder of the Dreamcast
static void SetMode15kHz(const vid_mode_t *mode)
{
	const int	bpp = 2;	// always PM_RGB565
	uint32		data = 0, line = 0;

	mode_15khz = *mode;
	mode_15khz.pm = PM_RGB565;
	mode_15khz.cable_type = CT_RGB;
	mode_15khz.fb_size = mode->width * mode->height * bpp;
	mode_15khz.fb_count = 1;
	line = mode->width * bpp;

	vid_set_enabled(false);
	vid_border_color(0, 0, 0);

	PVR_SET(PVR_FB_CFG_1, PM_RGB565 << 2);
	PVR_SET(PVR_FB_CFG_2, 0x00000009);		// RGB565 with dithering
	PVR_SET(PVR_RENDER_MODULO, line / 8);

	data = line / 4 - 1;
	if(mode->flags & VID_INTERLACE)
		data |= ((line / 4 + 1) << 20) | ((mode->height / 2 - 1) << 10);
	else
		data |= (1 << 20) | ((mode->height - 1) << 10);
	PVR_SET(PVR_FB_SIZE, data);

	PVR_SET(PVR_VPOS_IRQ, (mode->scanint1 << 16) | mode->scanint2);
	PVR_SET(PVR_IL_CFG, (mode->flags & VID_INTERLACE) ? 0x150 : 0x100);
	PVR_SET(PVR_BORDER_X, (mode->borderx1 << 16) | mode->borderx2);
	PVR_SET(PVR_BORDER_Y, (mode->bordery1 << 16) | mode->bordery2);
	PVR_SET(PVR_SCAN_CLK, (mode->scanlines << 16) | mode->clocks);
	SetSyncWidth(CT_RGB);

	if(mode->flags & VID_PIXELDOUBLE)
		PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) | 0x100);
	else
		PVR_SET(PVR_VIDEO_CFG, PVR_GET(PVR_VIDEO_CFG) & ~0x100);

	PVR_SET(PVR_BITMAP_X, mode->bitmapx);
	PVR_SET(PVR_BITMAP_Y, (mode->bitmapy << 16) | mode->bitmapy);

	vid_mode = &mode_15khz;
	vid_mode->fb_curr = ~0;
	vid_flip(0);
	vid_set_enabled(true);
}

// PAL modes and any other timing are never sent, only these two
static const vid_mode_t *Safe15kHz(const vid_mode_t *mode)
{
	if(!(mode->flags & VID_PAL) && mode->clocks >= 851 && mode->clocks <= 863)
	{
		if(mode->flags & VID_INTERLACE && mode->scanlines == 524)
			return mode;
		if(!(mode->flags & VID_INTERLACE) && mode->scanlines == 262)
			return mode;
	}
	return &vid_builtin[mode->height > 240 ? DM_640x480_NTSC_IL : DM_320x240_NTSC];
}

void __wrap_vid_set_mode_ex(vid_mode_t *mode)
{
	if(__wrap_vid_check_cable() == CT_VGA)
	{
		vid_mode_t copy = *mode;	// it changes the one it gets

		SetSyncWidth(CT_VGA);
		__real_vid_set_mode_ex(&copy);
	}
	else
		SetMode15kHz(Safe15kHz(mode));
}

void __wrap_vid_set_mode(int dm, vid_pixel_mode_t pm)
{
	if(__wrap_vid_check_cable() == CT_VGA)
	{
		SetSyncWidth(CT_VGA);
		__real_vid_set_mode(dm, pm);
	}
	else
	{
		dm &= ~DM_MULTIBUFFER;
		if(dm == DM_320x240 || dm == DM_320x240_NTSC || dm == DM_320x240_VGA || dm == DM_320x240_PAL)
			SetMode15kHz(&vid_builtin[DM_320x240_NTSC]);
		else
			SetMode15kHz(&vid_builtin[DM_640x480_NTSC_IL]);
	}
}

void __wrap_vid_init(int disp_mode, vid_pixel_mode_t pixel_mode)
{
	__wrap_vid_set_mode(disp_mode, pixel_mode);
	vid_empty();
}

void __wrap_vid_shutdown(void)
{
	__wrap_vid_init(DM_640x480, PM_RGB565);
}

// KallistiOS sets the memory up as the 8mb of a Dreamcast, the Naomi has 16
int __wrap_pvr_init_defaults(void)
{
	int result = __real_pvr_init_defaults();

	PVR_SET(PVR_SDRAM_CFG, 0x15d1c955);
	return result;
}

/*
 * The panel. They have a different number of buttons, so everything can be
 * reached with a stick, two buttons and START, the same way as in the version
 * for the Type X:
 *
 *   Player 1  B1 to B6 are A, B, X, Y, L and R
 *   Player 2  the stick and START do the same as player 1, and B1 to B4 are
 *             L, R, Y and X, which covers panels with 3 or 4 buttons
 *   START     held while moving the stick: left is L, right is R, up is X
 *             and down is Y. It opens the menu when released on its own
 *   TEST      the same as START
 *   SERVICE   the same as B2
 */

#define DIRECTIONS		(CONT_DPAD_UP | CONT_DPAD_DOWN | CONT_DPAD_LEFT | CONT_DPAD_RIGHT)
#define REPEAT_DELAY	20	// frames before a held direction repeats
#define REPEAT_RATE		4

static uint32 PlayerButtons(const mie_jvs_player_sw_t *p, const uint32 *order)
{
	uint32 buttons = 0;

	if(p->up)		buttons |= CONT_DPAD_UP;
	if(p->down)		buttons |= CONT_DPAD_DOWN;
	if(p->left)		buttons |= CONT_DPAD_LEFT;
	if(p->right)	buttons |= CONT_DPAD_RIGHT;
	if(p->start)	buttons |= CONT_START;
	if(p->service)	buttons |= CONT_B;
	// These are in the order of the buttons. The names are the ones of the bits,
	// and the comments of mie.h have B3 to B10 the other way around
	if(p->sw2)		buttons |= order[0];
	if(p->sw1)		buttons |= order[1];
	if(p->sw16)		buttons |= order[2];
	if(p->sw15)		buttons |= order[3];
	if(p->sw14)		buttons |= order[4];
	if(p->sw13)		buttons |= order[5];
	return buttons;
}

// The driver reads the coins one byte before their place. In the reply they are
// after the two bytes of player 2, at 30, and the status of the coins
bool __wrap_mie_extract_coin(const uint8_t *data, int len, uint16_t *raw, int max_slots)
{
	int i = 0;

	for(i = 0; i < max_slots && i < MIE_JVS_COIN_SLOTS; i++)
	{
		if(33 + i*2 + 2 > len)
			return i > 0;
		raw[i] = (data[33 + i*2] << 8) | data[34 + i*2];
	}
	return true;
}

// Called by the driver from an interrupt with each new state of the panel
static void PanelUpdate(const mie_jvs_inputs_t *jvs, cont_state_t *cont)
{
	static const uint32 player1[6] = { CONT_A, CONT_B, CONT_X, CONT_Y, CONT_LTRIGGER, CONT_RTRIGGER };
	static const uint32 player2[6] = { CONT_LTRIGGER, CONT_RTRIGGER, CONT_Y, CONT_X, 0, 0 };
	uint32 buttons = PlayerButtons(&jvs->p1, player1) | PlayerButtons(&jvs->p2, player2);

	if(jvs->system.test || jvs->panel.psw.test)
		buttons |= CONT_START;
	if(jvs->panel.psw.service)
		buttons |= CONT_B;

	memset(cont, 0, sizeof(cont_state_t));
	cont->buttons = buttons;

	if(jvs->panel.dip.sw1 != dip_last)
	{
		dip_last = jvs->panel.dip.sw1;
		dip_count = 0;
	}
	if(dip_count < DIP_CHANGE)
		dip_count ++;
	if(dip_count == (panel_updates < DIP_CHANGE ? DIP_FIRST : DIP_CHANGE))
		signal_type = dip_last ? CT_RGB : CT_VGA;

	panel_updates ++;
}

void NaomiInit()
{
	int wait = 0;

	mie_set_cont_map(PanelUpdate);

	// About a second and a half. Without an answer the signal does not change
	for(wait = 0; wait < 100 && panel_updates < DIP_FIRST; wait++)
		thd_sleep(16);

	dbglog(DBG_INFO, "240p TS: BIOS set %s, DIP switch 1 is %s\n",
		NaomiBIOSSignal() == CT_VGA ? "31khz" : "15khz",
		dip_last < 0 ? "unknown" : dip_last ? "ON (15khz)" : "OFF (31khz)");
}

// Opens the test menu of the BIOS, which starts the suite again when leaving it.
// KallistiOS shuts everything down and returns to where the BIOS called it, so
// that address is replaced by the one of the menu, from the table of the BIOS
void NaomiBIOSMenu()
{
	extern uint32 _arch_old_stack;

	*(vuint32*)_arch_old_stack = ((vuint32*)0xac018000)[0x11] | 0xa0000000;
	exit(0);
}

int GetPanel(mie_jvs_inputs_t *jvs)
{
	maple_device_t	*dev = maple_enum_type(0, MAPLE_FUNC_MIE);
	mie_state_t		*state = NULL;
	int				irq = 0;

	if(!dev || !panel_updates)
		return 0;
	state = (mie_state_t*)maple_dev_status(dev);
	if(!state)
		return 0;

	irq = irq_disable();
	*jvs = state->jvs;
	irq_restore(irq);
	return 1;
}

cont_state_t *ReadPanel(uint16 *pressed)
{
	static cont_state_t	panel;
	static uint32		last = 0, chord = 0;
	static int			repeat = 0, start_used = 0;
	maple_device_t		*dev = maple_enum_type(0, MAPLE_FUNC_MIE);
	mie_state_t			*state = NULL;
	uint32				now = 0, down = 0;

	if(pressed)
		*pressed = 0;
	if(!dev || !panel_updates)
		return NULL;
	state = (mie_state_t*)maple_dev_status(dev);
	if(!state)
		return NULL;
	now = state->cont.buttons;

	// START works as a shift key with the stick
	chord &= now;
	if(now & CONT_START)
	{
		if(now & DIRECTIONS)
			start_used = 1;
		chord |= now & DIRECTIONS;
		if(now & CONT_DPAD_LEFT)
			now |= CONT_LTRIGGER;
		if(now & CONT_DPAD_RIGHT)
			now |= CONT_RTRIGGER;
		if(now & CONT_DPAD_UP)
			now |= CONT_X;
		if(now & CONT_DPAD_DOWN)
			now |= CONT_Y;
	}
	now &= ~chord;	// until the stick is back in the center

	down = now & ~last & ~CONT_START;
	if((last & CONT_START) && !(now & CONT_START))
	{
		if(!start_used)
			down |= CONT_START;
		start_used = 0;
	}

	if((now & DIRECTIONS) && (now & DIRECTIONS) == (last & DIRECTIONS))
	{
		repeat ++;
		if(repeat >= REPEAT_DELAY && (repeat - REPEAT_DELAY) % REPEAT_RATE == 0)
			down |= now & DIRECTIONS;
	}
	else
		repeat = 0;

	last = now;
	memset(&panel, 0, sizeof(panel));
	panel.buttons = now;
	if(pressed)
		*pressed = down;
	return &panel;
}
