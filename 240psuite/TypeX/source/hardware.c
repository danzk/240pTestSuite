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

#include "image.h"
#include "font.h"
#include "video.h"
#include "controller.h"
#include "jvs.h"

#include "hardware.h"

#include "help.h"
#include "menu.h"

static void DrawField(u16 y, char *name, char *value)
{
	DrawStringS(40, y, 0x00, 0xff, 0x00, name);
	DrawStringS(120, y, 0xff, 0xff, 0xff, value);
}

void DisplayInformation()
{
	int			done = 0;
	u32			pressed;
	ImagePtr	back;

	back = LoadImage(BACKIMG, 0);
	if(!back)
		return;

	ResetFrameStats();
	while(!done && !EndProgram)
	{
		VideoInfo	info;
		char		msg[160];
		u16			y = 60;

		GetVideoInfo(&info);

		StartScene();
		DrawImage(back);

		snprintf(msg, 34, "%s", info.adapter);
		DrawField(y, "Adapter:", msg); y += fh;
		snprintf(msg, 34, "%s", info.driver);
		DrawField(y, "Driver:", msg); y += 2*fh;

		sprintf(msg, "%dx%d at %d Hz%s", info.mode.w, info.mode.h, info.mode.hz, info.windowed ? " (desktop)" : "");
		DrawField(y, "Display:", msg); y += fh;
		GetVideoModeStr(msg, 0);
		DrawField(y, "Mode:", msg); y += fh;
		sprintf(msg, "%dx%d screen pixels", info.scale, info.scale);
		DrawField(y, "Each pixel:", msg); y += 2*fh;

		if(info.hz > 0)
			sprintf(msg, "%0.3f Hz", info.hz);
		else
			sprintf(msg, "Measuring...");
		DrawField(y, "Refresh rate:", msg); y += fh;
		sprintf(msg, "%d", info.frames);
		DrawField(y, "Frames:", msg); y += fh;
		sprintf(msg, "%s%d", info.late ? "#R" : "", info.late);
		DrawField(y, "Late frames:", msg); y += fh;

		DrawButtonHint(180, "to count again", ControlButtonA);
		EndScene();

		ControllerScan();
		pressed = Controller_ButtonsDown(0);

		if (pressed & PAD_BUTTON_B)
			done =	1;
		if (pressed & PAD_BUTTON_A)
			ResetFrameStats();
		if ( pressed & PAD_BUTTON_START )
		{
			DrawMenu = 1;
			HelpData = DISPLAYHELP;
		}
	}
	FreeImage(&back);
}

static void DrawSwitch(u16 x, u16 y, char *name, int on)
{
	DrawStringS(x, y, on ? 0x00 : 0x90, on ? 0xff : 0x90, on ? 0x00 : 0x90, name);
}

static void DrawPlayer(u16 x, char *name, u32 b, int service)
{
	static char *buttons[6] = { "B1", "B2", "B3", "B4", "B5", "B6" };
	static const u32 order[6] = { PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_TRIGGER_L, PAD_TRIGGER_R };
	int i = 0;

	DrawStringS(x, 90, 0xff, 0xff, 0xff, name);
	DrawSwitch(x + 15, 104, "Up", b & PAD_BUTTON_UP);
	DrawSwitch(x, 113, "Left", b & PAD_BUTTON_LEFT);
	DrawSwitch(x + 25, 113, "Right", b & PAD_BUTTON_RIGHT);
	DrawSwitch(x + 10, 122, "Down", b & PAD_BUTTON_DOWN);
	for(i = 0; i < 6; i++)
		DrawSwitch(x + 60 + (i%3)*15, 104 + (i/3)*9, buttons[i], b & order[i]);
	DrawSwitch(x, 136, "START", b & PAD_BUTTON_START);
	DrawSwitch(x + 60, 136, "SERVICE", service);
}

// Shows every switch as the board reports it, so the only way out is holding
// START, or ESC on a keyboard through the same button as B2
void InputTest()
{
	int			startHeld = 0, done = 0;
	ImagePtr	back;

	back = LoadImage(BACKIMG, 0);
	if(!back)
		return;

	while(!done && !EndProgram)
	{
		static char *states[] = { "Disabled", "Can't open the port", "No answer yet", "" };
		JVSStatus	jvs;
		char		msg[160];
		u32			raw = 0;
		u16			y = 58;

		ControllerScan();
		raw = Controller_Raw();
		JVSGetStatus(&jvs);

		if((raw | (raw >> 16)) & PAD_BUTTON_START || jvs.test)
			startHeld ++;
		else
			startHeld = 0;
		if(startHeld > 120)
			done = 1;

		StartScene();
		DrawImage(back);

		sprintf(msg, "%s  %s", jvs.port, states[jvs.state]);
		if(jvs.state == JVS_READY)
			snprintf(msg, 46, "%s  %s", jvs.port, jvs.id);
		DrawStringS(40, y, 0x00, 0xff, 0x00, "JVS:");
		DrawStringS(65, y, 0xff, 0xff, 0xff, msg); y += fh;
		if(jvs.state == JVS_READY)
		{
			sprintf(msg, "%d players, %d switches, %d coin slots, %d board%s", 
					jvs.players, jvs.buttons, jvs.slots, jvs.boards, jvs.boards == 1 ? "" : "s");
			DrawStringS(65, y, 0xff, 0xff, 0xff, msg); y += fh;
			sprintf(msg, "%u updates, %u restarts", jvs.polls, jvs.restarts);
			DrawStringS(65, y, 0xff, 0xff, 0xff, msg);
		}

		DrawPlayer(40, "PLAYER 1", raw & 0xffff, jvs.service & 1);
		DrawPlayer(165, "PLAYER 2", raw >> 16, jvs.service & 2);

		DrawSwitch(40, 154, "TEST", jvs.test);
		sprintf(msg, "Coins: %u", jvs.coins);
		DrawStringS(100, 154, 0xff, 0xff, 0xff, msg);
		sprintf(msg, "Game pads: %d", Controller_NumPads());
		DrawStringS(165, 154, 0xff, 0xff, 0xff, msg);

		DrawStringC(180, 0xee, 0xee, 0xee, "Hold START for two seconds to go back");
		EndScene();
	}

	// START is still down, don't let its release open the menu
	while(!EndProgram && Controller_ButtonsHeld(0) & PAD_BUTTON_START)
	{
		StartScene();
		DrawImage(back);
		DrawStringC(120, 0xff, 0xff, 0xff, "Release START");
		EndScene();
		ControllerScan();
	}
	FreeImage(&back);
}
