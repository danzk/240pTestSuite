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
 * Menus and pages that are different in the Naomi, and the two that only exist
 * here: display information and the test of the panel.
 */

#include <kos.h>
#include <stdlib.h>
#include <string.h>
#include <dc/elan.h>

#include "naomi.h"
#include "../../Dreamcast/PVR/font.h"
#include "../../Dreamcast/PVR/vmodes.h"
#include "../../Dreamcast/PVR/controller.h"
#include "../../Dreamcast/PVR/hardware.h"
#include "../../Dreamcast/PVR/help.h"
#include "../../Dreamcast/PVR/menu.h"

#define DISPLAYHELP		"/rd/help/display.txt"

extern int DrawFooter(float x, float y, int sel, int c, int showcredits);

char *NaomiBoardName()
{
	static int present = -1;

	if(present < 0)
		present = elan_present();
	return present ? "NAOMI 2" : "NAOMI";
}

static void DrawOption(float x, float y, int selected, int enabled, char *str)
{
	if(enabled)
		DrawStringS(x, y, 1.0f, selected ? 0 : 1.0f, selected ? 0 : 1.0f, str);
	else
		DrawStringS(x, y, selected ? 0.7f : 0.5f, selected ? 0.7f : 0.5f, selected ? 0.7f : 0.5f, str);
}

static void MoveSelection(uint16 pressed, int *sel, int count)
{
	if(pressed & CONT_DPAD_UP)
	{
		(*sel) --;
		if(*sel < 1)
			*sel = count;
	}

	if(pressed & CONT_DPAD_DOWN)
	{
		(*sel) ++;
		if(*sel > count)
			*sel = 1;
	}
}

void NaomiHardwareMenu(ImagePtr title, ImagePtr sd)
{
	int		done = 0, sel = 1;
	uint16	pressed;

	while(!done && !EndProgram)
	{
		int		c = 1;
		float	x = 70.0f;
		float	y = 90.0f;

		StartScene();
		DrawImage(title);
		DrawImage(sd);
		SD_blink_cycle(sd);

		DrawOption(x, y, sel == c, 1, "Display Information"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Input Test"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Memory Viewer"); y += 2*fh; c++;
		DrawStringS(x, y, 0.8f, sel == c ? 0 : 1.0f, sel == c ? 0 : 1.0f, "Back to Main Menu"); y += 2*fh; c++;
		c = DrawFooter(x, y, sel, c, 0);
		EndScene();

		ReadController(0, &pressed);
		if(pressed & CONT_START)
			ShowMenu(GENERALHELP);
		if(pressed & CONT_B)
			done = 1;
		MoveSelection(pressed, &sel, c);

		if(pressed & CONT_A)
		{
			switch(sel)
			{
				case 1:
					DisplayInformation();
					break;
				case 2:
					InputTest();
					break;
				case 3:
					MemoryViewer(0);
					break;
				case 4:
					done = 1;
					break;
				case 5:
					ShowMenu(GENERALHELP);
					break;
				case 6:
					HelpWindow(GENERALHELP, title);
					break;
			}
		}
	}
}

static void DrawField(float y, char *name, char *value)
{
	DrawStringS(40, y, 0.0f, 1.0f, 0.0f, name);
	DrawStringS(120, y, 1.0f, 1.0f, 1.0f, value);
}

void DisplayInformation()
{
	int			done = 0, frames = 0, late = 0, oldvmode = vmode;
	uint64		start = 0, last = 0;
	uint16		pressed;
	ImagePtr	back;

	back = LoadIMG("/rd/back.kmg.gz", 0);
	if(!back)
		return;

	while(!done && !EndProgram)
	{
		mie_jvs_inputs_t	jvs;
		char				msg[100];
		float				y = 56;
		uint32				clk = PVR_GET(PVR_SCAN_CLK), sync = PVR_GET(PVR_IL_CFG), fb = PVR_GET(PVR_FB_CFG_1);
		int					lines = ((clk >> 16) & 0x3ff) + 1, clocks = (clk & 0x3ff) + 1;
		int					interlaced = (sync & 0x10) ? 1 : 0;
		double				khz = ((fb & (1 << 23)) ? 27000.0 : 13500.0)/clocks;
		double				hz = khz*1000.0/lines*(interlaced ? 2 : 1);
		uint64				now = 0;

		StartScene();
		DrawImage(back);

		DrawField(y, "Board:", NaomiBoardName()); y += fh;
		if(GetPanel(&jvs))
			DrawField(y, "DIP switch 1:", jvs.panel.dip.sw1 ? "ON, for a 15khz monitor" : "OFF, for a 31khz monitor");
		else
			DrawField(y, "DIP switch 1:", "Unknown, no answer from the I/O board");
		y += fh;
		DrawField(y, "BIOS used:", NaomiBIOSSignal() == CT_VGA ? "31khz" : "15khz"); y += 2*fh;

		GetVideoModeStr(msg, 1);
		DrawField(y, "Mode:", msg); y += fh;
		sprintf(msg, "%0.3f khz, %0.3f hz", khz, hz);
		DrawField(y, "Signal:", msg); y += fh;
		sprintf(msg, "%d lines of %d clocks%s", lines, clocks, interlaced ? ", interlaced" : "");
		DrawField(y, "Timing:", msg); y += fh;
		sprintf(msg, "%lx %lx %lx %lx", (unsigned long)fb, (unsigned long)sync, 
				(unsigned long)clk, (unsigned long)PVR_GET(0x00e0));
		DrawField(y, "Registers:", msg); y += 2*fh;

		if(frames > 30)
			sprintf(msg, "%0.3f hz", frames*1000000.0/(double)(last - start));
		else
			sprintf(msg, "Measuring...");
		DrawField(y, "Refresh rate:", msg); y += fh;
		sprintf(msg, "%d", frames);
		DrawField(y, "Frames:", msg); y += fh;
		sprintf(msg, "%s%d", late ? "#R" : "", late);
		DrawField(y, "Late frames:", msg); y += fh;

		DrawStringSCentered(180, 0.9f, 0.9f, 0.9f, "Press #Y" BTN_A "#Y to count again");
		EndScene();

		now = timer_us_gettime64();
		if(!start || oldvmode != vmode)
		{
			start = now;
			frames = late = 0;
			oldvmode = vmode;
		}
		else
		{
			frames ++;
			if((double)(now - last) > 1500000.0/hz)
				late ++;
		}
		last = now;

		ReadController(0, &pressed);
		if(pressed & CONT_B)
			done = 1;
		if(pressed & CONT_A)
			start = 0;
		if(pressed & CONT_START)
		{
			ShowMenu(DISPLAYHELP);
			start = 0;
		}
	}
	FreeImage(&back);
}

static void DrawSwitch(float x, float y, char *name, int on)
{
	DrawStringS(x, y, on ? 0.0f : 0.55f, on ? 1.0f : 0.55f, on ? 0.0f : 0.55f, name);
}

static void DrawPlayer(float x, char *name, const mie_jvs_player_sw_t *p)
{
	int buttons[10] = { p->sw2, p->sw1, p->sw16, p->sw15, p->sw14, p->sw13, p->sw12, p->sw11, p->sw10, p->sw9 };
	int i = 0;

	DrawStringS(x, 84, 1.0f, 1.0f, 1.0f, name);
	DrawSwitch(x + 15, 98, "Up", p->up);
	DrawSwitch(x, 107, "Left", p->left);
	DrawSwitch(x + 25, 107, "Right", p->right);
	DrawSwitch(x + 10, 116, "Down", p->down);
	for(i = 0; i < 10; i++)
	{
		char number[8];

		sprintf(number, "B%d", i + 1);
		DrawSwitch(x + 58 + (i%4)*15, 98 + (i/4)*9, number, buttons[i]);
	}
	DrawSwitch(x, 130, "START", p->start);
	DrawSwitch(x + 58, 130, "SERVICE", p->service);
}

// Shows every switch as the board reports it, so the only way out is holding
// START or TEST
void InputTest()
{
	int			held = 0, done = 0, i = 0, pos = 0;
	char		id[MIE_ID_SIZE];
	ImagePtr	back;

	back = LoadIMG("/rd/back.kmg.gz", 0);
	if(!back)
		return;

	if(!mie_get_id(id))
		sprintf(id, "No answer");
	for(i = 0; id[i] && pos < 40; i++)
	{
		if(id[i] <= ' ' || id[i] > '~' || id[i] == '#' || id[i] == '$')
			id[i] = ' ';		// the last two have a meaning when drawing text
		if(id[i] != ' ' || (pos && id[pos-1] != ' '))
			id[pos++] = id[i];
	}
	id[pos] = '\0';

	while(!done && !EndProgram)
	{
		mie_jvs_inputs_t	jvs;
		char				msg[100];
		int					ready = GetPanel(&jvs);

		if(!ready)
			memset(&jvs, 0, sizeof(jvs));

		StartScene();
		DrawImage(back);

		DrawStringS(40, 58, 0.0f, 1.0f, 0.0f, "MIE:");
		DrawStringS(65, 58, 1.0f, 1.0f, 1.0f, id);
		if(!ready)
			DrawStringS(65, 67, 1.0f, 0.3f, 0.3f, "No answer from the I/O board");

		DrawPlayer(40, "PLAYER 1", &jvs.p1);
		DrawPlayer(170, "PLAYER 2", &jvs.p2);

		DrawStringS(40, 144, 1.0f, 1.0f, 1.0f, "I/O board:");
		DrawSwitch(98, 144, "TEST", jvs.system.test);
		sprintf(msg, "Coins: %d %d", jvs.coin[0].count, jvs.coin[1].count);
		DrawStringS(170, 144, 1.0f, 1.0f, 1.0f, msg);

		DrawStringS(40, 153, 1.0f, 1.0f, 1.0f, "Naomi:");
		DrawSwitch(98, 153, "TEST", jvs.panel.psw.test);
		DrawSwitch(123, 153, "SERVICE", jvs.panel.psw.service);
		DrawStringS(170, 153, 1.0f, 1.0f, 1.0f, "DIP switches:");
		for(i = 0; i < 4; i++)
		{
			char number[2] = { '1' + i, '\0' };

			DrawSwitch(240 + i*10, 153, number, jvs.panel.dip.raw & (1 << i));
		}

		sprintf(msg, "Analog: %04x %04x %04x %04x %04x %04x %04x %04x",
				jvs.analog[0], jvs.analog[1], jvs.analog[2], jvs.analog[3],
				jvs.analog[4], jvs.analog[5], jvs.analog[6], jvs.analog[7]);
		DrawStringS(40, 162, 1.0f, 1.0f, 1.0f, msg);

		DrawStringSCentered(180, 0.9f, 0.9f, 0.9f, ready ? 
			"Hold START or TEST for two seconds to go back" : "Going back...");
		EndScene();

		if(!ready || jvs.p1.start || jvs.p2.start || jvs.system.test || jvs.panel.psw.test)
			held ++;
		else
			held = 0;
		if(held > 120)
			done = 1;
	}

	// START is still down, don't let its release open the menu
	while(!EndProgram)
	{
		uint16			pressed;
		cont_state_t	*st = NULL;

		StartScene();
		DrawImage(back);
		DrawStringSCentered(120, 1.0f, 1.0f, 1.0f, "Release START");
		EndScene();

		st = ReadController(0, &pressed);
		if(!st || !(st->buttons & CONT_START))
			break;
	}
	FreeImage(&back);
}

void NaomiOptions(ImagePtr screen)
{
	int			sel = 1, close = 0;
	ImagePtr	back;

	back = LoadIMG("/rd/help.kmg.gz", 0);
	if(!back)
		return;
	back->alpha = 0.75f;

	while(!close && !EndProgram)
	{
		int		c = 1, scaled = (vmode == VIDEO_480P_SL);
		float	x = 50, y = 62, value = x + 160;
		char	intensity[20];
		uint16	pressed = 0;

		StartScene();
		if(screen)
			DrawImage(screen);
		DrawImage(back);
		DrawStringS(x + 70, 42, 0.0f, 1.0f, 0.0f, "General Options");

		DrawOption(x, y, sel == c, 1, "PVR Deflickering Filter:");
		DrawOption(value, y, sel == c, 1, settings.Deflicker ? "ON" : "OFF"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "PVR Texture Dithering:");
		DrawOption(value, y, sel == c, 1, settings.Dithering ? "ON" : "OFF"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Use KOS Video Defaults:");
		DrawOption(value, y, sel == c, 1, settings.UseKOSDefaults ? "ON" : "OFF"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Use BIOS Register Defaults:");
		DrawOption(value, y, sel == c, 1, settings.ChangeVideoRegs ? "OFF" : "ON"); y += fh; c++;

		sprintf(intensity, "%0.0f%%", (double)GetScanlineIntensity());
		DrawOption(x, y, sel == c, scaled, "Scanline intensity:");
		DrawOption(value, y, sel == c, scaled, intensity); y += fh; c++;
		DrawOption(x, y, sel == c, scaled, "Scanlines");
		DrawOption(value, y, sel == c, scaled, ScanlinesEven() ? "EVEN" : "ODD"); y += fh; c++;

		DrawOption(x, y, sel == c, 1, "Use FrameBuffer copy:");
		DrawOption(value, y, sel == c, 1, settings.IgnoreFrameBuffer ? "OFF" : "ON"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Reset all options to defaults"); y += 2*fh; c++;
		DrawOption(x, y, sel == c, 1, "Back to Main Menu");

		if(sel == 5 || sel == 6)
			DrawStringBCentered(204+fh, 1.0f, 1.0f, 1.0f, scaled ? 
				(sel == 5 ? "Adjust with Left & Right." : "Change with " BTN_A ".") :
				"Scanlines only in scaled 480p mode.");
		DrawStringS(x+60, 200, 0.8f, 0.8f, 0.8f, "Press #YSTART#Y for help");
		EndScene();

		ReadController(0, &pressed);
		MoveSelection(pressed, &sel, c);

		if(sel == 5 && scaled)
		{
			if(pressed & (CONT_RTRIGGER | CONT_DPAD_RIGHT))
				RaiseScanlineIntensity();
			if(pressed & (CONT_LTRIGGER | CONT_DPAD_LEFT))
				LowerScanlineIntensity();
		}

		if(pressed & CONT_B)
			close = 1;
		if(pressed & CONT_START)
			HelpWindow(OPTIONSHELP, screen);

		if(pressed & CONT_A)
		{
			switch(sel)
			{
				case 1:
					settings.Deflicker = !settings.Deflicker;
					ChangeResolution(vmode);
					break;
				case 2:
					settings.Dithering = !settings.Dithering;
					ChangeResolution(vmode);
					break;
				case 3:
					settings.UseKOSDefaults = !settings.UseKOSDefaults;
					ChangeResolution(vmode);
					break;
				case 4:
					settings.ChangeVideoRegs = !settings.ChangeVideoRegs;
					ChangeResolution(vmode);
					break;
				case 6:
					if(scaled)
					{
						if(ScanlinesEven())
							SetScanlineOdd();
						else
							SetScanlineEven();
					}
					break;
				case 7:
					settings.IgnoreFrameBuffer = !settings.IgnoreFrameBuffer;
					break;
				case 8:
					settings = default_settings;
					SetScanlineIntensity(settings.scanlines);
					if(settings.scanlines_even)
						SetScanlineEven();
					else
						SetScanlineOdd();
					ChangeResolution(vmode);
					break;
				case 9:
					close = 1;
					break;
			}
		}
	}
	FreeImage(&back);
}

void NaomiVideoMode(ImagePtr screen)
{
	static const struct {
		int		mode;
		int		signal;
		char	*name;
	} modes[] = {
		{ VIDEO_240P,		CT_RGB,	"240p" },
		{ VIDEO_480I_A240,	CT_RGB,	"480i scaled 240p assets" },
		{ VIDEO_480I,		CT_RGB,	"480i mixed 480p/240p assets (1:1)" },
		{ VIDEO_480P_SL,	CT_VGA,	"480p scaled 240p assets & scanlines" },
		{ VIDEO_480P,		CT_VGA,	"480p mixed 480p/240p assets (1:1)" }
	};
	const int	count = sizeof(modes)/sizeof(modes[0]);
	int			sel = 1, close = 0, i = 0;
	ImagePtr	back;

	back = LoadIMG("/rd/help.kmg.gz", 0);
	if(!back)
		return;
	back->alpha = 0.75f;

	for(i = 0; i < count; i++)
		if(modes[i].mode == vmode)
			sel = i + 1;

	while(!close && !EndProgram)
	{
		float	x = 80, y = 60;
		uint16	pressed = 0;

		StartScene();
		if(screen)
			DrawImage(screen);
		DrawImage(back);
		DrawStringS(x - 20, y, 0.0f, 1.0f, 0.0f, "Please select the desired video mode"); y += 2*fh;

		for(i = 0; i < count; i++)
		{
			if(i && modes[i].signal != modes[i-1].signal)
				y += fh/2;
			if(modes[i].mode == vmode)
				DrawStringS(x - 10, y, 0.0f, 1.0f, 0.0f, ">");
			DrawOption(x, y, sel == i + 1, modes[i].signal == vcable, modes[i].name); y += fh;
		}
		DrawStringS(x, y + fh, 0.8f, sel == count + 1 ? 0 : 1.0f, sel == count + 1 ? 0 : 1.0f, "Back to Main Menu");

		DrawStringSCentered(170, 0.8f, 0.8f, 0.8f, vcable == CT_VGA ? 
			"240p and 480i need #YDIP switch 1#Y in ON (15khz)" : 
			"480p needs #YDIP switch 1#Y in OFF (31khz)");
		DrawStringS(x+40, 200, 0.8f, 0.8f, 0.8f, "Press START for help");
		EndScene();

		ReadController(0, &pressed);
		MoveSelection(pressed, &sel, count + 1);

		if(pressed & CONT_B)
			close = 1;
		if(pressed & CONT_START)
			HelpWindow(VIDEOHELP, screen);
		if(pressed & CONT_A)
		{
			if(sel == count + 1)
				close = 1;
			else if(modes[sel-1].signal == vcable && modes[sel-1].mode != vmode)
				ChangeResolution(modes[sel-1].mode);
		}
	}
	FreeImage(&back);
}
