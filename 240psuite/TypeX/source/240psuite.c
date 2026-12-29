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

#include "controller.h"
#include "video.h"
#include "image.h"
#include "font.h"
#include "options.h"
#include "help.h"
#include "menu.h"
#include "jvs.h"
#include "sound.h"

#include "patterns.h"
#include "tests.h"
#include "hardware.h"

#include <stdarg.h>
#include <time.h>
#include <mmsystem.h>

typedef struct {
	char	*text;
	void	(*run)();
	int		(*enabled)();	// NULL if always
	char	*disabledText;
} menuitem;

static ImagePtr	Back = NULL, sd = NULL;

/********************************************************/

char *ProgramFile(const char *name)
{
	static char	path[MAX_PATH + 64];
	static int	folder = 0;

	if(!folder)
	{
		folder = GetModuleFileNameA(NULL, path, MAX_PATH);
		while(folder > 0 && path[folder - 1] != '\\')
			folder --;
	}
	snprintf(path + folder, sizeof(path) - folder, "%s", name);
	return path;
}

void Log(const char *fmt, ...)
{
	static int	started = 0;
	char		line[512];
	int			len = 0;
	DWORD		written = 0;
	HANDLE		file = NULL;
	va_list		args;

	len = sprintf(line, "%8.2f  ", GetTickCount()/1000.0);
	va_start(args, fmt);
	vsnprintf(line + len, sizeof(line) - len - 2, fmt, args);
	va_end(args);
	line[sizeof(line) - 3] = '\0';
	strcat(line, "\r\n");

	// Opened each time, so that nothing is lost if the power is cut
	file = CreateFileA(ProgramFile("240psuite.log"), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 
						NULL, started ? OPEN_ALWAYS : CREATE_ALWAYS, 0, NULL);
	started = 1;
	if(file == INVALID_HANDLE_VALUE)
		return;
	SetFilePointer(file, 0, NULL, FILE_END);
	WriteFile(file, line, strlen(line), &written, NULL);
	CloseHandle(file);
}

double Now()
{
	static LARGE_INTEGER	freq, first;
	LARGE_INTEGER			now;

	QueryPerformanceCounter(&now);
	if(!freq.QuadPart)
	{
		QueryPerformanceFrequency(&freq);
		first = now;
	}
	return (double)(now.QuadPart - first.QuadPart)/freq.QuadPart;
}

/********************************************************/

static void DrawMenuFooter()
{
	char		res[100], hint[100];
	JVSStatus	jvs;

	GetVideoModeStr(res, 0);
	DrawStringS(280 - strlen(res)*fw, 200, 0xbf, 0xff, 0xff, res);

	JVSGetStatus(&jvs);
	if(jvs.state == JVS_READY)
		DrawStringS(35, 200, 0x00, 0xff, 0x00, "JVS ready");
	if(jvs.state == JVS_SEARCHING)
		DrawStringS(35, 200, 0xff, 0xff, 0x00, "Looking for JVS");
	if(jvs.state == JVS_NO_PORT)
		DrawStringS(35, 200, 0xff, 0xff, 0xff, "No JVS port");

	sprintf(hint, "%s: Select   %s: Back   %s: Menu", ControlNamesArcade[ControlButtonA], 
			ControlNamesArcade[ControlButtonB], ControlNamesArcade[ControlButtonStart]);
	DrawStringS(120, 218, 0xff, 0xff, 0xff, hint);
}

// The last item closes the menu, except in the main one
static void RunMenu(const menuitem *items, int count, int y0, int gapAt, int isMain)
{
	int	sel = 1, close = 0;

	while(!close && !EndProgram)
	{
		int	i = 0, y = y0;
		u32	pressed = 0;

		StartScene();

		DrawImage(Back);
		DrawImage(sd);
		SD_blink_cycle(sd);

		for(i = 0; i < count; i++)
		{
			char	text[80];
			int		selected = sel == i + 1, enabled = !items[i].enabled || items[i].enabled();
			u8		r = i >= gapAt ? 0xbf : 0xff;

			if(i == gapAt)
				y += isMain ? 3*fh : fh;

			strcpy(text, items[i].text);
			if(isMain && !strcmp(text, "Video"))
				GetVideoModeStr(text + sprintf(text, "Video "), 1);

			if(enabled)
				DrawStringS(60, y, r, selected ? 0 : 0xff, selected ? 0 : 0xff, text);
			else
				DrawStringS(60, y, selected ? 0x77 : 0xaa, selected ? 0x77 : 0xaa, selected ? 0x77 : 0xaa, text);
			if(selected && !enabled && items[i].disabledText)
				DrawStringS(45, 180, 0xff, 0xff, 0xff, items[i].disabledText);
			y += fh;
		}

		DrawMenuFooter();
		EndScene();

		ControllerScan();
		pressed = Controller_ButtonsDown(0);

		if ( pressed & PAD_BUTTON_START )
			DrawMenu = 1;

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

		if ( pressed & PAD_BUTTON_B && !isMain )
			close = 1;

		if (pressed & PAD_BUTTON_A)
		{
			const menuitem *item = &items[sel - 1];

			if(!item->run)
				close = 1;
			else if(!item->enabled || item->enabled())
				item->run();
		}
	}
}

// Patterns use the whole screen, menus go back to theirs
#define PATTERN(name, call)	static void name() { SetView(VIEW_PATTERN); call; SetView(VIEW_MENU); }

PATTERN(RunPluge, DrawPluge())
PATTERN(RunColorBars, DrawColorBars())
PATTERN(RunEBU, DrawEBUColorBars())
PATTERN(RunSMPTE, DrawSMPTEColorBars())
PATTERN(Run601, Draw601ColorBars())
PATTERN(RunBleed, DrawColorBleed())
PATTERN(RunGray, DrawGrayRamp())
PATTERN(RunWhite, DrawWhiteScreen())
PATTERN(Run100IRE, Draw100IRE())
PATTERN(RunSharpness, DrawSharpness())
PATTERN(RunMonoscope, DrawMonoscope())
PATTERN(RunGrid, GridSelect())
PATTERN(RunOverscan, DrawOverscan())
PATTERN(RunConvergence, DrawConvergence())
PATTERN(RunHCFR, DrawHCFR())
PATTERN(RunDropShadow, DropShadowTest())
PATTERN(RunStriped, StripedSpriteTest())
PATTERN(RunLag, PassiveLagTest())
PATTERN(RunReflex, TimingReflexTest())
PATTERN(RunScroll, ScrollTest())
PATTERN(RunGridScroll, GridScrollTest())
PATTERN(RunStripes, DrawStripes())
PATTERN(RunChecker, DrawCheckBoard())
PATTERN(RunPhase, DrawPhase())
PATTERN(RunDisappear, DrawDisappear())
PATTERN(RunDiagonal, DiagonalPatternTest())
PATTERN(RunBacklit, LEDZoneTest())
PATTERN(RunAlternate, Alternate240p480p())
PATTERN(RunSound, SoundTest())
PATTERN(RunAudioSync, AudioSyncTest())
PATTERN(RunMDFourier, AudioEquipmentTest())

static int Has240p()
{
	return VideoModeAvailable(VIDEO_240P);
}

static int HasMDFourier()
{
	return GetFileAttributesA(ProgramFile(EQUIPMENT_FILE)) != INVALID_FILE_ATTRIBUTES;
}

static void ColorPatternsMenu()
{
	static const menuitem items[] = {
		{ "Pluge", RunPluge },
		{ "Color Bars", RunColorBars },
		{ "EBU Color Bars", RunEBU },
		{ "SMPTE Color Bars", RunSMPTE },
		{ "Color Bars with Gray Scale", Run601 },
		{ "Color Bleed Check", RunBleed },
		{ "Gray Ramp", RunGray },
		{ "White & RGB Screens", RunWhite },
		{ "100 IRE", Run100IRE },
		{ "Sharpness", RunSharpness },
		{ "Back to Main Menu", NULL }
	};

	RunMenu(items, 11, 75, 10, 0);
}

static void GeometryPatternsMenu()
{
	static const menuitem items[] = {
		{ "Monoscope", RunMonoscope },
		{ "Grid", RunGrid },
		{ "Overscan", RunOverscan },
		{ "Convergence", RunConvergence },
		{ "Back to Main Menu", NULL }
	};

	RunMenu(items, 5, 95, 4, 0);
}

static void TestPatternsMenu()
{
	static const menuitem items[] = {
		{ "Color & Black Levels", ColorPatternsMenu },
		{ "Geometry", GeometryPatternsMenu },
		{ "HCFR Patterns", RunHCFR },
		{ "Back to Main Menu", NULL }
	};

	RunMenu(items, 4, 105, 3, 0);
}

static void VideoPatternsMenu()
{
	static const menuitem items[] = {
		{ "Drop Shadow Test", RunDropShadow },
		{ "Striped Sprite Test", RunStriped },
		{ "Lag Test", RunLag },
		{ "Timing & Reflex Test", RunReflex },
		{ "Scroll Test", RunScroll },
		{ "Grid Scroll Test", RunGridScroll },
		{ "Horiz/Vert Stripes", RunStripes },
		{ "Checkerboard", RunChecker },
		{ "Phase & Sample Rate", RunPhase },
		{ "Disappearing Logo", RunDisappear },
		{ "Diagonal test", RunDiagonal },
		{ "Backlit Zone Test", RunBacklit },
		{ "Alternating 240p/480p Test", RunAlternate, Has240p, "The display driver has no 320x240 mode" },
		{ "Back to Main Menu", NULL }
	};

	RunMenu(items, 14, 55, 13, 0);
}

static void SoundTestMenu()
{
	static const menuitem items[] = {
		{ "Sound Test", RunSound },
		{ "Audio Sync Test", RunAudioSync },
		{ "MDFourier Test", RunMDFourier, HasMDFourier, "Needs " EQUIPMENT_FILE },
		{ "Back to Main Menu", NULL }
	};

	RunMenu(items, 4, 90, 3, 0);
}

static void HardwareTestMenu()
{
	static const menuitem items[] = {
		{ "Display Information", DisplayInformation },
		{ "Input Test", InputTest },
		{ "Back to Main Menu", NULL }
	};

	RunMenu(items, 3, 100, 2, 0);
}

static void MenuVideo()
{
	Back->alpha = 0xaa;
	SelectVideoMode(Back);
	Back->alpha = 0xff;
}

static void MenuOptions()
{
	Back->alpha = 0xaa;
	ChangeOptions(Back);
	Back->alpha = 0xff;
}

static void MenuHelp()
{
	HelpWindow(Back);
}

static void MenuCredits()
{
	DrawCredits(Back);
}

static void MainMenu()
{
	static const menuitem items[] = {
		{ "Test Patterns", TestPatternsMenu },
		{ "Video tests", VideoPatternsMenu },
		{ "Sound tests", SoundTestMenu },
		{ "Hardware tools", HardwareTestMenu },
		{ "Video", MenuVideo },
		{ "Options", MenuOptions },
		{ "Help", MenuHelp },
		{ "Credits", MenuCredits }
	};

	RunMenu(items, 8, 80, 4, 1);
}

// The resolution kept by the user the last time, if it is still there
static void RestoreVideoMode()
{
	int panel = 0, i = 0;

	if(Options.VideoMode == vmode)
		return;

	for(i = 0; i < GetNumPanelModes(); i++)
	{
		DisplayMode m = GetPanelModeData(i);

		if(m.w == Options.PanelW && m.h == Options.PanelH)
			break;
	}
	if(i < GetNumPanelModes())
		panel = i;
	else if(Options.VideoMode == VIDEO_PANEL || Options.VideoMode == VIDEO_PANEL_SL)
		return;

	SetPanelVideoMode(Options.VideoMode, panel);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmdline, int show)
{
	int windowed = strstr(cmdline, "-window") != NULL;

	SetErrorMode(SEM_FAILCRITICALERRORS);
	timeBeginPeriod(1);
	SetThreadAffinityMask(GetCurrentThread(), 1);	// one core, or the counter can go back
	srand((unsigned int)time(NULL));
	Log("240p Test Suite %s", VERSION_NUMBER);

	LoadOptions();
	if(!InitVideo(windowed))
	{
		EndVideo();
		MessageBoxA(NULL, "Direct3D 9 could not be started, see 240psuite.log", "240p Test Suite", MB_ICONERROR);
		return EXIT_FAILURE;
	}

	InitSound(GetWindowHandle());
	ControllerInit();
	JVSStart(Options.JVSPort);
	RestoreVideoMode();

	LoadFont();
	DrawIntro();

	Back = LoadImage(BACKIMG, 0);
	sd = LoadImage(SDIMG, 0);
	sd_b1 = LoadImage(SD_B1_IMG, 0);
	sd_b2 = LoadImage(SD_B2_IMG, 0);
	if(Back && sd)
	{
		sd->x = 200;
		sd->y = 75;
		MainMenu();
	}

	SaveOptions();
	JVSStop();

	FreeImage(&Back);
	FreeImage(&sd);
	FreeImage(&sd_b1);
	FreeImage(&sd_b2);
	ReleaseFont();

	EndSound();
	EndVideo();
	timeEndPeriod(1);
	Log("closed");
	return EXIT_SUCCESS;
}
