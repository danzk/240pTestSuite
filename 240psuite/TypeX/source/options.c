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

#include "options.h"
#include "image.h"
#include "video.h"

#define SECTION "240psuite"

struct options_st Options = { VIDEO_480P_SL, 0, 0, "COM2" };

static int ReadInt(const char *name, int value)
{
	return GetPrivateProfileIntA(SECTION, name, value, ProgramFile("options.ini"));
}

static void WriteInt(const char *name, int value)
{
	char text[20];

	sprintf(text, "%d", value);
	WritePrivateProfileStringA(SECTION, name, text, ProgramFile("options.ini"));
}

void LoadOptions()
{
	int intensity = 0;

	Options.VideoMode = ReadInt("VideoMode", Options.VideoMode);
	Options.PanelW = ReadInt("PanelWidth", Options.PanelW);
	Options.PanelH = ReadInt("PanelHeight", Options.PanelH);
	SetScanlinesEvenOrOdd(ReadInt("ScanlineEvenOdd", ScanlinesEven()));
	intensity = ReadInt("ScanlineIntensity", GetRawScanlineValue());
	SetRawScanlineIntensity(intensity < 0 ? 0 : intensity > 255 ? 255 : intensity);
	GetPrivateProfileStringA(SECTION, "JVSPort", "COM2", Options.JVSPort, sizeof(Options.JVSPort), 
							ProgramFile("options.ini"));
}

void SaveOptions()
{
	WriteInt("VideoMode", Options.VideoMode);
	WriteInt("PanelWidth", Options.PanelW);
	WriteInt("PanelHeight", Options.PanelH);
	WriteInt("ScanlineEvenOdd", ScanlinesEven());
	WriteInt("ScanlineIntensity", GetRawScanlineValue());
	WritePrivateProfileStringA(SECTION, "JVSPort", Options.JVSPort, ProgramFile("options.ini"));
}
