/* 
 * 240p Test Suite
 * Copyright (C)2014-2022 Artemio Urbina (Wii GX)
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
 
#include "controller.h"
#include "video.h"
#include "image.h"
#include "font.h"
#include "options.h"
#include "help.h"
#include "menu.h"

u8 DrawMenu = 0;
char **HelpData = GENERALHELP;
u8 EndProgram = 0;
u8 ChangeVideoEnabled = 1;

ImagePtr 	sd_b1 = NULL, sd_b2 = NULL;

static void DrawOption(u16 x, u16 y, int selected, int enabled, char *text)
{
	if(enabled)
		DrawStringS(x, y, 0xff, selected ? 0 : 0xff, selected ? 0 : 0xff, text);
	else
		DrawStringS(x, y, selected ? 0x77 : 0xAA, selected ? 0x77 : 0xAA, selected ? 0x77 : 0xAA, text);
}

// Up and down, going around the ends. Items are numbered from 1
static int MoveSelection(int sel, int count, u32 pressed)
{
	if ( pressed & PAD_BUTTON_UP )
	{
		sel --;
		if(sel < 1)
			sel = count;
	}
	
	if ( pressed & PAD_BUTTON_DOWN )
	{
		sel ++;
		if(sel > count)
			sel = 1;
	}
	return sel;
}

void DrawButtonHint(u16 y, char *text, int button)
{
	char msg[80];
	
	sprintf(msg, "Press %s %s", ControlNamesArcade[button], text);
	DrawStringC(y, 0xee, 0xee, 0xee, msg);
}

void ShowMenu()
{
	int 		sel = 1, close = 0, view = 0;
	ImagePtr	Back = NULL, cFB = NULL;
	
	cFB = CopyFrameBufferToImage();	
	if(cFB)
	{	
		cFB->r = 0x77;
		cFB->g = 0x77;
		cFB->b = 0x77;
	}
	
	view = SetView(VIEW_MENU);
	Back = LoadImage(FLOATMENUIMG, 0);
	if(Back)
	{
		Back->x = (dW - Back->w) / 2;
		Back->y = (dH - Back->h) / 2;
		
		Back->alpha = 0xaa;
	}
	   
	while(!close && !EndProgram) 
	{		
		u8	 	c = 1;
		u16 	x = Back ? Back->x + 20 : 100;
		u16 	y = Back ? Back->y + 10 : 60;
		u32 	pressed = 0;
		char	videomode[50], text[60];
				
		StartScene();
		
		DrawImage(cFB);
		DrawImage(Back);

		DrawStringS(x, y, 0x00, 0xff, 0x00, VERSION_NUMBER); y += 3*fh;
		
		GetVideoModeStr(videomode, 1);
		sprintf(text, "Video %s", videomode);
		DrawOption(x, y, sel == c, 1, "Help"); y += fh; c++;
		DrawOption(x, y, sel == c, ChangeVideoEnabled, text); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Options"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Credits"); y += fh; c++;
		DrawOption(x, y, sel == c, 1, "Close Menu"); y += 2* fh; c++;
		DrawOption(x, y, sel == c, 1, "Exit 240p Suite");
		
		EndScene();		
		
		ControllerScan();

		pressed = Controller_ButtonsDown(0);
		sel = MoveSelection(sel, c, pressed);
		
		if (pressed & PAD_BUTTON_B || pressed & PAD_BUTTON_START)
			close = 1;	
	
		if (pressed & PAD_BUTTON_A)
		{
			switch(sel)
			{
				case 1:
					HelpWindow(cFB);
					break;
				case 2:	
					if(ChangeVideoEnabled)
						SelectVideoMode(cFB);
					break;
				case 3:
					ChangeOptions(cFB);
					break;
				case 4:	
					DrawCredits(cFB);
					break;
				case 5:
					close = 1;
					break;
				case 6:
					EndProgram = 1;
					break;
			}
		}
	}
	
	HelpData = GENERALHELP;
	SetView(view);
	FreeImage(&Back);
	FreeImage(&cFB);

	return;
}

void ChangeOptions(ImagePtr title)
{	
	int 		sel = 1, close = 0, view = 0;
	ImagePtr	back;
	
	back = LoadImage(HELPIMG, 0);
	if(!back)
		return;
		
	back->alpha = 0xaa;
	view = SetView(VIEW_MENU);
		
	while(!close && !EndProgram) 
	{		
		u8	 	c = 1;
		u16 	x = 50;
		u16 	y = 41;
		u16		OptPos = 160;
		u32 	pressed = 0, held = 0;
		char	intensity[80];
				
		StartScene();
				
		DrawImage(title);
		DrawImage(back);

		DrawStringS(x + 70, 42, 0x00, 0xff, 0x00, "General Options"); y += 3*fh;
		
		// option 1, Scanline intensity
		sprintf(intensity, "%d%%", GetScanlineIntensity());
		DrawOption(x + OptPos, y, sel == c, ScaledMode(), intensity);
		DrawOption(x, y, sel == c, ScaledMode(), "Scanline Intensity:"); y += fh; c++;
		
		// option 2, Scanline even/odd
		DrawOption(x + OptPos, y, sel == c, ScaledMode(), ScanlinesEven() ? "EVEN" : "ODD");
		DrawOption(x, y, sel == c, ScaledMode(), "Scanlines:"); y += fh; c++;
		
		DrawOption(x, y + fh, sel == c, 1, "Back to Main Menu");

		if(!ScaledMode())
			DrawStringS(x-15, y + 3*fh, 0xcf, 0xcf, 0xcf, "Scanlines are only available in the scaled modes");
		else if(sel == 1)
			DrawStringS(x-15, y + 3*fh, 0xcf, 0xcf, 0xcf, "Adjust with Left & Right");
			
		DrawButtonHint(200, "for help", ControlButtonStart);

		EndScene();
		
		ControllerScan();

		pressed = Controller_ButtonsDown(0);
		held = Controller_ButtonsHeld(0);
		sel = MoveSelection(sel, c, pressed);

		if(sel == 1 && ScaledMode())
		{
			if(held & PAD_BUTTON_RIGHT || pressed & PAD_TRIGGER_R)
				RaiseScanlineIntensity();
			if(held & PAD_BUTTON_LEFT || pressed & PAD_TRIGGER_L)
				LowerScanlineIntensity();
		}
		
		if(sel == 2 && ScaledMode() && pressed & (PAD_BUTTON_A | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT))
			ToggleScanlineEvenOdd();
		
		if(pressed & PAD_BUTTON_START)
		{
			HelpData = OPTIONSHELP;
			HelpWindow(title);
			HelpData = GENERALHELP;
		}
		
		if(pressed & PAD_BUTTON_B || (pressed & PAD_BUTTON_A && sel == 3))
			close = 1;	
	}
	
	SetView(view);
	FreeImage(&back);
	return;
}

// A monitor that can't show the new mode leaves the user in the dark, so the
// old one comes back unless a button is pressed
static int KeepVideoMode()
{
	double		end = Now() + 10;
	int			keep = -1;
	ImagePtr	box = LoadImage(MSGIMG, 0);
	
	ControllerScan();
	while(keep < 0 && !EndProgram)
	{
		int			left = (int)(end - Now() + 1);
		u32			pressed = 0;
		char		msg[60], mode[50];
		
		GetVideoModeStr(mode, 0);
		StartScene();
		DrawImage(box);
		DrawStringC(90, 0x00, 0xff, 0x00, mode);
		sprintf(msg, "Going back to the previous mode in %d", left);
		DrawStringC(110, 0xff, 0xff, 0xff, msg);
		DrawButtonHint(140, "to keep this mode", ControlButtonA);
		DrawButtonHint(150, "to go back now", ControlButtonB);
		EndScene();
		
		ControllerScan();
		pressed = Controller_ButtonsDown(0);
		
		if(pressed & PAD_BUTTON_B || Now() >= end)
			keep = 0;
		if(pressed & PAD_BUTTON_A)
			keep = 1;
	}
	
	FreeImage(&box);
	return keep == 1;
}

static void TryVideoMode(int mode, int panel)
{
	int oldMode = vmode, oldPanel = GetPanelMode();
	
	if(mode == oldMode && (panel == oldPanel || mode < VIDEO_PANEL_SL))
		return;
	
	if(!SetPanelVideoMode(mode, panel))
	{
		DrawMessageBox(NULL, "The display driver refused this mode");
		return;
	}
	
	if(!KeepVideoMode())
	{
		SetPanelVideoMode(oldMode, oldPanel);
		return;
	}
	
	Options.VideoMode = vmode;
	Options.PanelW = GetPanelModeData(panel).w;
	Options.PanelH = GetPanelModeData(panel).h;
	SaveOptions();
}

void SelectVideoMode(ImagePtr title)
{
	int 		sel = vmode + 1, close = 0, panel = GetPanelMode(), view = 0;
	ImagePtr	back;
	
	back = LoadImage(HELPIMG, 0);
	if(!back)
		return;
		
	back->alpha = 0xaa;
	view = SetView(VIEW_MENU);
		
	while(!close && !EndProgram) 
	{		
		static const int gap[TOTAL_VMODES] = { 1, 0, 1, 0, 1 };
		u8	 	c = 1;
		u16 	x = 60;
		u16 	y = 42;
		u32 	pressed = 0;
		int		i = 0;
		DisplayMode m = GetPanelModeData(panel);
		char	panelName[32];
		
		if(m.w)
			sprintf(panelName, "%dx%d", m.w, m.h);
		else
			strcpy(panelName, "Other");
				
		StartScene();
				
		DrawImage(title);
		DrawImage(back);

		DrawStringS(x - 10, y, 0x00, 0xff, 0x00, "Please select the desired video mode"); y += 3*fh; 
		
		for(i = 0; i < TOTAL_VMODES; i++)
		{
			char	text[80];
			
			switch(i)
			{
				case VIDEO_240P:
					sprintf(text, "240p");
					break;
				case VIDEO_480P_SL:
					sprintf(text, "480p scaled 240p assets & scanlines");
					break;
				case VIDEO_480P:
					sprintf(text, "480p mixed 480p/240p assets (1:1)");
					break;
				case VIDEO_PANEL_SL:
					sprintf(text, "%s scaled 240p assets", panelName);
					break;
				case VIDEO_PANEL:
					sprintf(text, "%s mixed 480p/240p assets (1:1)", panelName);
					break;
			}
			
			if(i == vmode && (i < VIDEO_PANEL_SL || panel == GetPanelMode()))
				DrawStringS(x - 10, y, 0x00, 0xff, 0x00, ">"); 
			DrawOption(x, y, sel == c, VideoModeAvailable(i), text); y += fh; c++;
			if(gap[i])
				y += fh/2;
		}
			
		DrawOption(x, y + fh, sel == c, 1, "Back to Main Menu");
		
		if(sel == VIDEO_240P + 1 && !VideoModeAvailable(VIDEO_240P))
			DrawStringS(x - 10, y + 3*fh, 0xcf, 0xcf, 0xcf, "The display driver does not have a 320x240 mode");
		if((sel == VIDEO_PANEL + 1 || sel == VIDEO_PANEL_SL + 1) && GetNumPanelModes() > 1)
			DrawStringS(x - 10, y + 3*fh, 0xcf, 0xcf, 0xcf, "Change the resolution with Left & Right");
			
		DrawButtonHint(200, "for help", ControlButtonStart);
		EndScene();
		
		ControllerScan();

		pressed = Controller_ButtonsDown(0);
		sel = MoveSelection(sel, c, pressed);

		if((sel == VIDEO_PANEL + 1 || sel == VIDEO_PANEL_SL + 1) && GetNumPanelModes())
		{
			if(pressed & PAD_BUTTON_LEFT)
				panel = (panel + GetNumPanelModes() - 1) % GetNumPanelModes();
			if(pressed & PAD_BUTTON_RIGHT)
				panel = (panel + 1) % GetNumPanelModes();
		}

		if(pressed & PAD_BUTTON_START)
		{
			HelpData = VIDEOMODEHELP;
			HelpWindow(title);
			HelpData = GENERALHELP;
		}		
			
		if ( pressed & PAD_BUTTON_B )
			close = 1;	
	
		if (pressed & PAD_BUTTON_A)
		{	  
			if(sel == c)
				close = 1;
			else if(VideoModeAvailable(sel - 1))
				TryVideoMode(sel - 1, panel);
		}
	}
	
	SetView(view);
	FreeImage(&back);
	return;
}

void DrawMessageBox(ImagePtr scene, char *msg)
{	
	u32 		pressed = 0, done = 0;	
	int			view = SetView(VIEW_MENU);
	ImagePtr	Back = NULL;
	
	if(scene)
	{	
		scene->r = 0x77;
		scene->g = 0x77;
		scene->b = 0x77;
	}
	
	Back = LoadImage(MSGIMG, 0);
	if(Back)
		Back->alpha = 0xaa;
	
	while(!done && !EndProgram)
	{			
		StartScene();
		
		if(scene)
			DrawImage(scene);
		DrawImage(Back);

		DrawStringS(50, 90, 0xff, 0xff, 0xff, msg);
		DrawButtonHint(164, "to continue", ControlButtonB);
		
		EndScene();		
			
		ControllerScan();
		pressed = Controller_ButtonsDown(0);
		
		if ( pressed & PAD_BUTTON_B ) 
			done = 1;
	}
	
	FreeImage(&Back);
	if(scene)
	{
		scene->r = 0xff;
		scene->g = 0xff;
		scene->b = 0xff;
	}
	SetView(view);
}

void DrawCredits(ImagePtr Back)
{
	int 		done = 0, r = 0xff, g = 0xff, b = 0xff, view = SetView(VIEW_MENU);
	u32 		pressed = 0;
	char		data[50];
	ImagePtr	qr = NULL;

	if(Back)
	{
		r = Back->r;
		g = Back->b;
		b = Back->g;

		Back->r = 0x64;
		Back->g = 0x64;
		Back->b = 0x64;
	}
	
	qr = LoadImage(QRIMG, 0);
	if(qr) {
		qr->x = 260;
		qr->y = 165;
	}
	
	while(!done && !EndProgram)  
	{
		int x = 20, x2 = 180, y = 10, y2 = 0;

		StartScene();

		DrawImage(Back);
		DrawImage(qr);
		
		DrawStringS(x, y, 0x00, 0xff, 0x00, "Code and Patterns:"); y += fh; 
		DrawStringS(x, y, 0xff, 0xff, 0xff, "Artemio Urbina"); y += fh; 
		sprintf(data, "@Artemio (twitter)");

		DrawStringS(x, y, 0x00, 0xff, 0x00, "Support and suggestions:"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, data); y += fh; 
		
		y += fh; 
		y2 = y;
		DrawStringS(x, y, 0x00, 0xff, 0x00, "SDK:"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, "MinGW-w64, Direct3D 9"); y += fh;
		DrawStringS(x2, y2, 0x00, 0xff, 0x00, "Monoscope & Grid:"); y2 += fh; 
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Keith Raney (@khmr33)"); y2 += fh;
		
		DrawStringS(x, y, 0x00, 0xff, 0x00, "Donna Art:"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, "Jose Salot (@pepe_salot)"); y += fh;
		DrawStringS(x2, y2, 0x00, 0xff, 0x00, "Menu Pixel Art:"); y2 += fh; 
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Asher"); y2 += fh;
		
		DrawStringS(x, y, 0x00, 0xff, 0x00, "Advisor:"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, "Fudoh"); y += fh; 
		DrawStringS(x2, y2, 0x00, 0xff, 0x00, "Collaboration:"); y2 += fh; 
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "shmups regulars"); y2 += fh;
 
		DrawStringS(x, y, 0x00, 0xff, 0x00, "PAL testing:"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, "Yamato"); y += fh; 
		DrawStringS(x, y, 0x00, 0xff, 0x00, "JVS library (jvsio):"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, "Takashi Toyoshima"); y += fh; 
		DrawStringS(x2, y2, 0x00, 0xff, 0x00, "MDFourier help:"); y2 += fh; 
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Extrems"); y2 += fh;
		
		DrawStringS(x2, y2, 0x00, 0xff, 0x00, "HCFR Data & Tests:"); y2 += fh;
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "Dan Mons (@_daemons)"); y2 += fh;
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "& Keith Raney"); y2 += fh;
		DrawStringS(x2, y2, 0x00, 0xff, 0x00, "160p test Suite:"); y2 += fh;
		DrawStringS(x2+5, y2, 0xff, 0xff, 0xff, "pinobatch"); y2 += fh;
		y += fh; 
		DrawStringS(x, y, 0x00, 0xff, 0x00, "Info on using this suite:"); y += fh; 
		DrawStringS(x+5, y, 0xff, 0xff, 0xff, "http://junkerhq.net/240p/"); y += 3*fh; 

		DrawStringS(x, y, 0x00, 0xba, 0xba, "This program is free Software.");	y += fh;
		DrawStringS(x, y, 0x00, 0xba, 0xba, "Source code is available under GPL.");  y += fh;
		DrawStringS(200, y, 0x00, 0xba, 0xba, "Dedicated to Elisa.");
		
		y = 10;
		
		DrawStringS(200, y, 0x0f, 0xff, 0xff, VERSION_NUMBER); y += fh;
		DrawStringS(200, y, 0x0f, 0xff, 0xff, VERSION_DATE); y += 2*fh;


		EndScene();
		
		ControllerScan();
		pressed = Controller_ButtonsDown(0);
				
		if (pressed & PAD_TRIGGER_R)
		{
			int 		check = 0;
			u32			press;
			ImagePtr	nish;
			
			nish = LoadImage(NISHIMG, 0);
			if(nish)
			{
				while(!check && !EndProgram) 
				{		
					check = 1;
					StartScene();
					DrawImage(nish);
					EndScene();
					ControllerScan();
					press = Controller_ButtonsHeld(0);
							
					if (press & PAD_TRIGGER_R)
						check =	0;
				}
				FreeImage(&nish);
			}
		}
		
		if (pressed & PAD_BUTTON_B)
			done =	1;
	}
	
	if(Back)
	{
		Back->r = r;
		Back->g = g;
		Back->b = b;
	}
	FreeImage(&qr);
	SetView(view);
}

void DrawIntro()
{
	u32				counter, frames = 60;
	int				delta;
	ImagePtr		black;

	black = LoadImage(BLACKIMG, 1);
	if(!black)
		return;

	black->alpha = 0xff;
	delta = 1;
	black->w = dW;
	black->h = dH;
		
	for(counter = 0; counter < frames*2 && !EndProgram; counter ++)
	{
		black->alpha -= delta;

		StartScene();
	
		DrawStringS(120, 115, 0xff, 0xff, 0xff, "KORDAMP PRESENTS");
		DrawImage(black);
		
		EndScene();

		if(counter == frames)
			delta *= -1;
	}
	FreeImage(&black);
}

int SelectMenu(char *title, fmenudata *menu_data, int num_options, int selected_option)
{
	return(SelectMenuEx(title, menu_data, num_options, selected_option, NULL));
}

int SelectMenuEx(char *title, fmenudata *menu_data, int num_options, int selected_option, char **helpfile)
{
	int 		sel = selected_option, close = 0, value = MENU_CANCEL, view = SetView(VIEW_MENU);
	ImagePtr	Back = NULL;
	
	Back = LoadImage(FLOATMENUIMG, 0);
	if(Back)
	{
		Back->x = (dW - Back->w) / 2;
		Back->y = (dH - Back->h) / 2;
		
		Back->alpha = 0xaa;
	}
	   
	while(!close && !EndProgram) 
	{		
		u8		r = 0xff;
		u8		g = 0xff;
		u8		b = 0xff;
		u8	 	c = 1, i = 0;
		u16 	x = Back ? Back->x + 20 : 100;
		u16 	y = Back ? Back->y + 10 : 60;
		u32 	pressed = 0;
		
		StartScene();
		
		if(Back)
			DrawImage(Back);

		DrawStringS(x, y, 0x00, 0xff, 0x00, title); y += 3*fh;

		if(num_options > 6)
			y -= fh;	
		
		for(i = 0; i < num_options; i++)
		{
			DrawStringS(x, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, menu_data[i].option_text);
			y += fh; c++;		
		}
		
		y += fh;
		
		if(num_options <= 6)
			y += fh;
		
		DrawStringS(x+2*fw, y, r, sel == c ? 0 : g,	sel == c ? 0 : b, "Close Menu");
		
		if(helpfile)
			DrawStringS(x-2*fw, y+2*fh, 0xff, 0xff, 0xff, "Press #YSTART#Y for help");

		EndScene();
		
		ControllerScan();

		pressed = Controller_ButtonsDown(0);
		
		if ( pressed & PAD_BUTTON_UP )
		{
			sel --;
			if(sel < 1)
				sel = c;
		}
		
		if ( pressed & PAD_BUTTON_DOWN )
		{
			sel ++;
			if(sel > c)
				sel = 1;
		}			

		if (pressed & PAD_BUTTON_B || 
			(!helpfile && pressed & PAD_BUTTON_START))
		{
			close = 1;	
			value = MENU_CANCEL;
		}
		
		if(helpfile && pressed & PAD_BUTTON_START)
		{
			HelpData = helpfile;
			HelpWindow(NULL);
			HelpData = GENERALHELP;
		}
	
		if (pressed & PAD_BUTTON_A)
		{	  
			close = 1;

			if(sel == c)
				value = MENU_CANCEL;
			else
				value = menu_data[sel - 1].option_value;
		}		
	}
	
	SetView(view);
	FreeImage(&Back);

	return value;
}

void SD_blink_cycle(ImagePtr sd)
{
	static int blink_counter = 0;
	static int is_blinking = 0;
	
	if(!sd)
		return;
	
	if(sd_b1) {
		sd_b1->x = sd->x+16;
		sd_b1->y = sd->y+32;
	}
	
	if(sd_b2) {
		sd_b2->x = sd->x+16;
		sd_b2->y = sd->y+32;
	}
	
	blink_counter++;	
	if(sd_b1 && sd_b2 && blink_counter > 230)
	{
		if(!is_blinking)
		{
			if(rand() % 100 < 98)	// 2% chance every frame after 240
			{
				is_blinking = 1;
				blink_counter = 230;
				DrawImage(sd_b1);
			}
		}
		else
		{
			if(blink_counter >= 232 && blink_counter < 234)
				DrawImage(sd_b2);
				
			if(blink_counter >= 234 && blink_counter < 238)
				DrawImage(sd_b1);
	
			if(blink_counter >= 238)
			{	
				blink_counter = 0;
				is_blinking = 0;
			}
		}
	}
}
