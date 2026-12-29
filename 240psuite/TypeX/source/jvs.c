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
 * The serial port side of the JVS library in deps/jvsio.
 *
 * On the Type X and Type X2 the I/O board is on COM2 at 115200 bps 8N1. The port
 * is set up as Taito's games do: no flow control, RTS low while waiting for an 
 * answer, and the JVS sense line is read from CTS. It is off while a board 
 * waits for an address and on when all of them have one.
 */

#include "jvs.h"
#include "controller.h"
#include "../deps/jvsio/jvsio_client.h"
#include "../deps/jvsio/jvsio_host.h"

// ms to wait for the next byte. The games use 20, but in VMware the end of an
// answer can stay in the port until something looks at it again
#define READ_WAIT	5

static CRITICAL_SECTION	lock;
static JVSStatus		status;
static HANDLE			thread = NULL, port = INVALID_HANDLE_VALUE;
static volatile int		stop = 0;
static int				isPipe = 0, failed = 0, synced = 0, reported = 0;

static u8	out[600], in[600];
static int	outSize = 0, inSize = 0, inPos = 0, coinState = 0;
static int	active = 0;		// something was sent or received

/********************************************************/
/* Called by the library */

int JVSIO_Client_isDataAvailable(void)
{
	DWORD	waiting = 0, got = 0, errors = 0;
	COMSTAT	stat;

	if(inPos < inSize)
		return 1;

	inPos = inSize = 0;
	if(isPipe)
	{
		if(!PeekNamedPipe(port, NULL, 0, NULL, &waiting, NULL))
			failed = 1;
	}
	else
	{
		if(ClearCommError(port, &errors, &stat))
			waiting = stat.cbInQue;
		else
			failed = 1;
	}

	if(!waiting)
		return 0;
	if(waiting > sizeof(in))
		waiting = sizeof(in);
	if(ReadFile(port, in, waiting, &got, NULL))
		inSize = got;
	return inSize > 0;
}

// Sleeps until the next byte of an answer is here, or READ_WAIT
static void WaitForData()
{
	DWORD got = 0;

	if(isPipe)
	{
		Sleep(1);
		return;
	}
	inPos = inSize = 0;
	if(ReadFile(port, in, 1, &got, NULL))
		inSize = got;
}

uint8_t JVSIO_Client_receive(void)
{
	active = 1;
	return inPos < inSize ? in[inPos++] : 0;
}

void JVSIO_Client_willSend(void)
{
	outSize = 0;
}

void JVSIO_Client_send(uint8_t data)
{
	if(outSize < (int)sizeof(out))
		out[outSize++] = data;
}

// The request is complete at this point
void JVSIO_Client_willReceive(void)
{
	DWORD written = 0;

	if(outSize)
	{
		if(!WriteFile(port, out, outSize, &written, NULL) || (int)written != outSize)
			failed = 1;
		active = 1;
		// The library does not wait after the second reset
		if(outSize > 3 && out[1] == 0xff && out[3] == 0xf0)
			Sleep(100);
	}
	outSize = 0;
}

void JVSIO_Client_dump(const char* str, uint8_t* data, uint8_t len)
{
}

bool JVSIO_Client_isSenseReady(void)
{
	DWORD modem = 0;

	if(isPipe || !GetCommModemStatus(port, &modem))
		return true;
	return (modem & MS_CTS_ON) != 0;
}

bool JVSIO_Client_isSenseConnected(void)
{
	return true;	// only two of the three sense levels can be read from CTS
}

uint32_t JVSIO_Client_getTick(void)
{
	return (uint32_t)(__int64)(Now()*1000);
}

void JVSIO_Client_ioIdReceived(uint8_t address, uint8_t* data, uint8_t len)
{
	int i = 0;

	if(address != 1)
		return;

	EnterCriticalSection(&lock);
	for(i = 0; i < len && data[i] && i < (int)sizeof(status.id) - 1; i++)
		status.id[i] = data[i] >= 32 && data[i] < 127 ? data[i] : '?';
	status.id[i] = '\0';
	status.players = status.buttons = status.slots = 0;
	LeaveCriticalSection(&lock);
}

void JVSIO_Client_commandRevReceived(uint8_t address, uint8_t rev)
{
}

void JVSIO_Client_jvRevReceived(uint8_t address, uint8_t rev)
{
}

void JVSIO_Client_protocolVerReceived(uint8_t address, uint8_t rev)
{
}

void JVSIO_Client_functionCheckReceived(uint8_t address, uint8_t* data, uint8_t len)
{
	int i = 0;

	EnterCriticalSection(&lock);
	status.boards = address;
	for(i = 0; i + 3 < len && data[i]; i += 4)
	{
		if(data[i] == 0x01)
		{
			status.players += data[i + 1];
			if(data[i + 2] > status.buttons)
				status.buttons = data[i + 2];
		}
		if(data[i] == 0x02)
			status.slots += data[i + 1];
	}
	LeaveCriticalSection(&lock);
}

static u32 PlayerButtons(u8 sw0, u8 sw1)
{
	u32 b = 0;

	if(sw0 & 0x80)	b |= PAD_BUTTON_START;
	if(sw0 & 0x20)	b |= PAD_BUTTON_UP;
	if(sw0 & 0x10)	b |= PAD_BUTTON_DOWN;
	if(sw0 & 0x08)	b |= PAD_BUTTON_LEFT;
	if(sw0 & 0x04)	b |= PAD_BUTTON_RIGHT;
	if(sw0 & 0x02)	b |= PAD_BUTTON_A;
	if(sw0 & 0x01)	b |= PAD_BUTTON_B;
	if(sw1 & 0x80)	b |= PAD_BUTTON_X;
	if(sw1 & 0x40)	b |= PAD_BUTTON_Y;
	if(sw1 & 0x20)	b |= PAD_TRIGGER_L;
	if(sw1 & 0x10)	b |= PAD_TRIGGER_R;
	return b;
}

void JVSIO_Client_synced(uint8_t players, uint8_t coin_state, uint8_t* sw_state0, uint8_t* sw_state1)
{
	u32 held = 0;
	int i = 0;

	synced = 1;
	if(players > 0)
		held |= PlayerButtons(sw_state0[0], sw_state1[0]);
	if(players > 1)
		held |= PlayerButtons(sw_state0[1], sw_state1[1]) << 16;

	EnterCriticalSection(&lock);
	status.pressed |= held & ~status.held;
	status.held = held;
	status.test = (coin_state & 0x80) != 0;
	status.service = (players > 0 && (sw_state0[0] & 0x40) ? 1 : 0) | (players > 1 && (sw_state0[1] & 0x40) ? 2 : 0);
	for(i = 0; i < 4; i++)		// each bit is on for one poll per coin
		if((coin_state & ~coinState) & (1 << i))
			status.coins ++;
	status.polls ++;
	status.state = JVS_READY;
	LeaveCriticalSection(&lock);

	coinState = coin_state;
	if(!reported)
		Log("JVS: \"%s\", %d boards, %d players, %d buttons, %d coin slots", 
			status.id, status.boards, status.players, status.buttons, status.slots);
	reported = 1;
}

/********************************************************/
/* Port */

static void SetState(int state)
{
	EnterCriticalSection(&lock);
	if(status.state == JVS_READY && state != JVS_READY)
		status.restarts ++;
	status.state = state;
	status.held = status.pressed = 0;
	status.test = status.service = 0;
	LeaveCriticalSection(&lock);
}

static int OpenPort()
{
	char			name[80];
	DCB				dcb;
	COMMTIMEOUTS	times;

	isPipe = status.port[0] == '\\';
	snprintf(name, sizeof(name), isPipe ? "%s" : "\\\\.\\%s", status.port);

	port = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
	if(port == INVALID_HANDLE_VALUE)
		return 0;
	if(isPipe)
		return 1;

	memset(&dcb, 0, sizeof(dcb));
	dcb.DCBlength = sizeof(dcb);
	memset(&times, 0, sizeof(times));
	times.ReadTotalTimeoutConstant = READ_WAIT;
	if(SetupComm(port, 0x204, 0x204) && GetCommState(port, &dcb))
	{
		dcb.BaudRate = CBR_115200;
		dcb.ByteSize = 8;
		dcb.Parity = NOPARITY;
		dcb.StopBits = ONESTOPBIT;
		dcb.fBinary = TRUE;
		dcb.fParity = FALSE;
		dcb.fOutxCtsFlow = FALSE;
		dcb.fOutxDsrFlow = FALSE;
		dcb.fDsrSensitivity = FALSE;
		dcb.fDtrControl = DTR_CONTROL_ENABLE;
		dcb.fRtsControl = RTS_CONTROL_DISABLE;
		dcb.fOutX = FALSE;
		dcb.fInX = FALSE;
		dcb.fNull = FALSE;
		dcb.fAbortOnError = FALSE;
		if(SetCommState(port, &dcb) && SetCommTimeouts(port, &times))
		{
			PurgeComm(port, PURGE_RXCLEAR | PURGE_TXCLEAR);
			return 1;
		}
	}

	CloseHandle(port);
	port = INVALID_HANDLE_VALUE;
	return 0;
}

static DWORD WINAPI JVSThread(LPVOID param)
{
	double	lastSync = 0, nextLog = 0;

	while(!stop)
	{
		if(port == INVALID_HANDLE_VALUE)
		{
			if(!OpenPort())
			{
				if(status.state != JVS_NO_PORT)
					Log("JVS: could not open %s, error %lu", status.port, GetLastError());
				SetState(JVS_NO_PORT);
				Sleep(2000);
				continue;
			}
			Log("JVS: %s is open", status.port);
			SetState(JVS_SEARCHING);
			failed = inPos = inSize = outSize = 0;
			JVSIO_Host_init();
			lastSync = Now();
		}

		synced = active = 0;
		if(JVSIO_Host_run())
		{
			JVSIO_Host_sync();		// idle, ask for the next update
			active = 1;
		}
		if(synced)
		{
			lastSync = Now();
			Sleep(1);
		}
		else if(!active)
			WaitForData();

		if(status.state == JVS_READY && Now() - lastSync > 0.6)
		{
			if(Now() > nextLog)
			{
				Log("JVS: the I/O board stopped answering");
				nextLog = Now() + 10;
			}
			SetState(JVS_SEARCHING);
		}

		if(failed)
		{
			Log("JVS: lost %s, error %lu", status.port, GetLastError());
			CloseHandle(port);
			port = INVALID_HANDLE_VALUE;
			SetState(JVS_NO_PORT);
			Sleep(500);
		}
	}

	if(port != INVALID_HANDLE_VALUE)
		CloseHandle(port);
	port = INVALID_HANDLE_VALUE;
	return 0;
}

void JVSStart(const char *name)
{
	InitializeCriticalSection(&lock);
	snprintf(status.port, sizeof(status.port), "%s", name);
	if(!name[0])
		return;

	status.state = JVS_SEARCHING;
	thread = CreateThread(NULL, 0, JVSThread, NULL, 0, NULL);
	if(thread)
		SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
}

void JVSStop()
{
	stop = 1;
	if(thread)
	{
		WaitForSingleObject(thread, 3000);
		CloseHandle(thread);
	}
	thread = NULL;
}

void JVSGetStatus(JVSStatus *copy)
{
	EnterCriticalSection(&lock);
	*copy = status;
	status.pressed = 0;
	LeaveCriticalSection(&lock);
}
