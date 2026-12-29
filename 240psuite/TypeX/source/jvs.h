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

/* JVS I/O board, what the panel of an arcade cabinet is connected to */

#ifndef JVS_H
#define JVS_H

#include "platform.h"

enum {
	JVS_DISABLED,
	JVS_NO_PORT,		// could not open the serial port
	JVS_SEARCHING,		// nothing answers yet
	JVS_READY
};

typedef struct {
	int		state;
	char	port[64];
	char	id[104];	// of the first board
	int		boards;
	int		players;
	int		buttons;
	int		slots;
	u32		held;		// PAD_ bits, player 2 is shifted 16 bits
	u32		pressed;	// went down since the previous call
	int		test;
	int		service;	// bit 0 player 1, bit 1 player 2
	u32		coins;		// since the program started
	u32		polls;
	u32		restarts;	// times a working board had to be started again
} JVSStatus;

void JVSStart(const char *port);	// "COM2" on the Type X, "" for none
void JVSStop();
void JVSGetStatus(JVSStatus *status);

#endif
