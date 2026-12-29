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

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "platform.h"

// The suite's buttons, with the names the console versions use
#define PAD_BUTTON_LEFT		0x0001
#define PAD_BUTTON_RIGHT	0x0002
#define PAD_BUTTON_DOWN		0x0004
#define PAD_BUTTON_UP		0x0008
#define PAD_TRIGGER_R		0x0020
#define PAD_TRIGGER_L		0x0040
#define PAD_BUTTON_A		0x0100
#define PAD_BUTTON_B		0x0200
#define PAD_BUTTON_X		0x0400
#define PAD_BUTTON_Y		0x0800
#define PAD_BUTTON_START	0x1000

#define PAD_DIRECTIONS	(PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_DOWN | PAD_BUTTON_UP)

enum ControlNames{	
	ControlButtonStart,
	ControlButtonA,
	ControlButtonB,
	ControlButtonX,
	ControlButtonY,
	ControlButtonL,
	ControlButtonR
};

// What is written next to them on an arcade panel: START and B1 to B6
extern char *ControlNamesArcade[];

void ControllerInit();
void ControllerScan();
u32 Controller_ButtonsDown(int chan);
u32 Controller_ButtonsHeld(int chan);

// Buttons held by one source, before any mapping done by the suite. Bits are
// the PAD_ ones for player 1, and shifted 16 bits for player 2
u32 Controller_Raw();
int Controller_NumPads();

void KeyboardEvent(int key, int down);	// key 0 releases everything

#endif
