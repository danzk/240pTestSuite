/* 
 * 240p Test Suite
 * Copyright (C)2014-2026 Artemio Urbina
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
 * The arcade panel (JVS), keyboard and game pads all work at the same time.
 *
 * Panels have a different number of buttons, so everything can be reached with
 * a stick, two buttons and START:
 *
 *   Player 1  B1 to B6 are A, B, X, Y, L and R
 *   Player 2  the stick and START do the same as player 1, and B1 to B4 are
 *             L, R, Y and X, which covers panels with 3 or 4 buttons
 *   START     held while moving the stick: left is L, right is R, up is X
 *             and down is Y. It opens the menu when released on its own
 */

#include "controller.h"
#include "jvs.h"
#include "menu.h"
#include <mmsystem.h>

#define REPEAT_DELAY	20	// frames before a held direction repeats
#define REPEAT_RATE		4

#define MAX_PADS		4

char *ControlNamesArcade[] = {
	"START",
	"B1",
	"B2",
	"B3",
	"B4",
	"B5",
	"B6"
};

typedef struct {
	int	key;
	u32	button;
} keymap;

static const keymap keys[] = {
	{ VK_LEFT,		PAD_BUTTON_LEFT },
	{ VK_RIGHT,		PAD_BUTTON_RIGHT },
	{ VK_DOWN,		PAD_BUTTON_DOWN },
	{ VK_UP,		PAD_BUTTON_UP },
	{ 'Z',			PAD_BUTTON_A },
	{ VK_RETURN,	PAD_BUTTON_A },
	{ 'X',			PAD_BUTTON_B },
	{ VK_ESCAPE,	PAD_BUTTON_B },
	{ 'C',			PAD_BUTTON_X },
	{ 'V',			PAD_BUTTON_Y },
	{ 'B',			PAD_TRIGGER_L },
	{ 'N',			PAD_TRIGGER_R },
	{ '1',			PAD_BUTTON_START },
	{ VK_F1,		PAD_BUTTON_START }
};

#define NUM_KEYS	((int)(sizeof(keys)/sizeof(keys[0])))

static u32	keysHeld = 0, keysPressed = 0;		// one bit for each entry in keys
static u32	pads[MAX_PADS];						// joystick numbers in use
static int	numPads = 0;

static u32	raw = 0, last = 0, held = 0, down = 0, chord = 0;
static int	repeat = 0, startUsed = 0;

void ControllerInit()
{
	UINT i = 0, count = joyGetNumDevs();

	// Only the ones there at startup, looking for missing ones is slow
	for(i = 0; i < count && numPads < MAX_PADS; i++)
	{
		JOYINFOEX info;

		memset(&info, 0, sizeof(info));
		info.dwSize = sizeof(info);
		info.dwFlags = JOY_RETURNALL;
		if(joyGetPosEx(i, &info) == JOYERR_NOERROR)
			pads[numPads++] = i;
	}
	Log("%d game pads", numPads);
}

int Controller_NumPads()
{
	return numPads;
}

void KeyboardEvent(int key, int pressed)
{
	int i = 0;

	if(!key)
	{
		keysHeld = 0;
		return;
	}

	for(i = 0; i < NUM_KEYS; i++)
	{
		if(keys[i].key != key)
			continue;
		if(pressed)
		{
			keysHeld |= 1u << i;
			keysPressed |= 1u << i;	// not lost if released before the next scan
		}
		else
			keysHeld &= ~(1u << i);
	}
}

static u32 ReadKeyboard()
{
	u32 buttons = 0, state = keysHeld | keysPressed;
	int i = 0;

	keysPressed = 0;
	for(i = 0; i < NUM_KEYS; i++)
		if(state & (1u << i))
			buttons |= keys[i].button;
	return buttons;
}

static u32 ReadPads()
{
	static const u32 order[6] = { PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_TRIGGER_L, PAD_TRIGGER_R };
	u32 buttons = 0;
	int i = 0, b = 0;

	for(i = 0; i < numPads; i++)
	{
		JOYINFOEX info;

		memset(&info, 0, sizeof(info));
		info.dwSize = sizeof(info);
		info.dwFlags = JOY_RETURNX | JOY_RETURNY | JOY_RETURNPOV | JOY_RETURNBUTTONS;
		if(joyGetPosEx(pads[i], &info) != JOYERR_NOERROR)
			continue;

		if(info.dwXpos < 0x4000)
			buttons |= PAD_BUTTON_LEFT;
		if(info.dwXpos > 0xc000)
			buttons |= PAD_BUTTON_RIGHT;
		if(info.dwYpos < 0x4000)
			buttons |= PAD_BUTTON_UP;
		if(info.dwYpos > 0xc000)
			buttons |= PAD_BUTTON_DOWN;
		if(info.dwPOV < 36000)		// hundredths of a degree, clockwise from up
		{
			if(info.dwPOV > 27000 || info.dwPOV < 9000)
				buttons |= PAD_BUTTON_UP;
			if(info.dwPOV > 0 && info.dwPOV < 18000)
				buttons |= PAD_BUTTON_RIGHT;
			if(info.dwPOV > 9000 && info.dwPOV < 27000)
				buttons |= PAD_BUTTON_DOWN;
			if(info.dwPOV > 18000)
				buttons |= PAD_BUTTON_LEFT;
		}
		for(b = 0; b < 6; b++)
			if(info.dwButtons & (1 << b))
				buttons |= order[b];
		if(info.dwButtons & 0x3c0)	// 7 to 10, select and start on most pads
			buttons |= PAD_BUTTON_START;
	}
	return buttons;
}

static u32 PanelButtons(u32 panel)
{
	u32 p1 = panel & 0xffff, p2 = panel >> 16, buttons = p1;

	buttons |= p2 & (PAD_DIRECTIONS | PAD_BUTTON_START);
	if(p2 & PAD_BUTTON_A)
		buttons |= PAD_TRIGGER_L;
	if(p2 & PAD_BUTTON_B)
		buttons |= PAD_TRIGGER_R;
	if(p2 & PAD_BUTTON_X)
		buttons |= PAD_BUTTON_Y;
	if(p2 & PAD_BUTTON_Y)
		buttons |= PAD_BUTTON_X;
	return buttons;
}

void ControllerScan()
{
	u32 now = 0, other = ReadKeyboard() | ReadPads(), pressed = 0;
	JVSStatus jvs;

	JVSGetStatus(&jvs);
	raw = jvs.held | other;
	now = PanelButtons(jvs.held | jvs.pressed) | other;
	if(jvs.test)
		now |= PAD_BUTTON_START;

	// START works as a shift key with the stick
	chord &= now;
	if(now & PAD_BUTTON_START)
	{
		if(now & PAD_DIRECTIONS)
			startUsed = 1;
		chord |= now & PAD_DIRECTIONS;
		if(now & PAD_BUTTON_LEFT)
			now |= PAD_TRIGGER_L;
		if(now & PAD_BUTTON_RIGHT)
			now |= PAD_TRIGGER_R;
		if(now & PAD_BUTTON_UP)
			now |= PAD_BUTTON_X;
		if(now & PAD_BUTTON_DOWN)
			now |= PAD_BUTTON_Y;
	}
	now &= ~chord;	// until the stick is back in the center

	pressed = now & ~last;
	pressed &= ~PAD_BUTTON_START;
	if((last & PAD_BUTTON_START) && !(now & PAD_BUTTON_START))
	{
		if(!startUsed)
			pressed |= PAD_BUTTON_START;
		startUsed = 0;
	}

	if((now & PAD_DIRECTIONS) && (now & PAD_DIRECTIONS) == (last & PAD_DIRECTIONS))
	{
		repeat ++;
		if(repeat >= REPEAT_DELAY && (repeat - REPEAT_DELAY) % REPEAT_RATE == 0)
			pressed |= now & PAD_DIRECTIONS;
	}
	else
		repeat = 0;

	last = now;
	held = now;
	down = pressed;
}

u32 Controller_ButtonsDown(int chan)
{
	return down;
}

u32 Controller_ButtonsHeld(int chan)
{
	return held;
}

u32 Controller_Raw()
{
	return raw;
}
