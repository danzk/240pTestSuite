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

#ifndef VIDEO_H
#define VIDEO_H

#include "platform.h"

#define VIDEO_240P		0	// 320x240
#define VIDEO_480P_SL	1	// 640x480, 240p assets line doubled, software scanlines
#define VIDEO_480P		2	// 640x480 with native/480p assets
#define VIDEO_PANEL_SL	3	// any other mode, 240p assets in whole multiples
#define VIDEO_PANEL		4	// any other mode, 1:1

#define TOTAL_VMODES	5

// 1:1 modes, where 240p assets do not fill the screen
#define HiRes()			(vmode == VIDEO_480P || vmode == VIDEO_PANEL)
#define ScaledMode()	(vmode == VIDEO_480P_SL || vmode == VIDEO_PANEL_SL)

typedef struct {
	int w;
	int h;
	int hz;
} DisplayMode;

extern int vmode;

// Size of what is being drawn. Menus are always laid out in 320x240.
extern int dW;
extern int dH;

int InitVideo(int windowed);
void EndVideo();
void *GetWindowHandle();

int VideoModeAvailable(int mode);
int SetVideoMode(int mode);			// 0 if refused, the old mode is kept
void GetVideoModeStr(char *res, int shortdesc);

// The mode used by VIDEO_PANEL and VIDEO_PANEL_SL
int GetNumPanelModes();
int GetPanelMode();
int SetPanelVideoMode(int mode, int panel);
DisplayMode GetPanelModeData(int index);
DisplayMode GetDisplayFor(int mode);

// Menus are drawn in a centered 320x240 area scaled in whole multiples,
// patterns get the whole screen. Returns the view that was active.
#define VIEW_PATTERN	0
#define VIEW_MENU		1
int SetView(int view);

void StartScene();
void EndScene();

typedef struct {
	char	adapter[128];
	char	driver[64];
	DisplayMode	mode;
	int		scale;			// output pixels per pattern pixel
	double	hz;				// measured, 0 while there is not enough data
	int		frames;
	int		late;			// frames that took more than 1.5 refreshes
	int		maxTexture;
	int		windowed;
} VideoInfo;

void GetVideoInfo(VideoInfo *info);
void ResetFrameStats();
double FrameTime();			// seconds per frame
double LastFrameShown();	// Now() when the last frame was handed over

void TakeScreenshot();		// of the next frame, to shotNNN.png

#endif
