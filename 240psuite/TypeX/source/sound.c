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
 * Beeps are written into a one second buffer that is always playing. The play
 * position says what is being heard, so a beep can be placed to start at a 
 * given time no matter how much audio the driver keeps queued.
 */

#define COBJMACROS
#include "sound.h"
#include "video.h"
#include <mmsystem.h>
#include <dsound.h>

#define RATE		48000
#define FRAME_SIZE	4			// bytes per stereo sample
#define LOOP_SIZE	(RATE*FRAME_SIZE)
#define SAFETY		(RATE/500)	// 2 ms

#define BEEP_RES	2			// beep.snd: 16 bit mono, big endian

static HWND					hwnd = NULL;
static IDirectSound8		*ds = NULL;
static IDirectSoundBuffer	*loop = NULL, *wav = NULL;

static const u8	*beep = NULL;
static int		beepSamples = 0;

static int		beepActive = 0;
static DWORD	beepPos = 0;		// bytes from the start of the loop
static double	beepEnd = 0;		// when it has been heard

int InitSound(void *window)
{
	typedef HRESULT (WINAPI *CREATEFUNC)(LPCGUID, LPDIRECTSOUND8*, LPUNKNOWN);
	HMODULE		lib = LoadLibraryA("dsound.dll");
	CREATEFUNC	create = NULL;
	HRESULT		hr = DSERR_NODRIVER;
	WAVEFORMATEX fmt;
	DSBUFFERDESC desc;
	HRSRC		res = NULL;
	HGLOBAL		mem = NULL;

	hwnd = (HWND)window;
	res = FindResourceA(NULL, MAKEINTRESOURCEA(BEEP_RES), (LPCSTR)RT_RCDATA);
	if(res)
		mem = LoadResource(NULL, res);
	if(!mem)
		return 0;
	beep = (const u8*)LockResource(mem);
	beepSamples = SizeofResource(NULL, res)/2;

	if(lib)
		create = (CREATEFUNC)(void*)GetProcAddress(lib, "DirectSoundCreate8");
	if(create)
		hr = create(NULL, &ds, NULL);
	if(SUCCEEDED(hr))
		hr = IDirectSound8_SetCooperativeLevel(ds, hwnd, DSSCL_PRIORITY);
	if(FAILED(hr))
	{
		Log("no sound: %08lx", hr);
		EndSound();
		return 0;
	}

	memset(&fmt, 0, sizeof(fmt));
	fmt.wFormatTag = WAVE_FORMAT_PCM;
	fmt.nChannels = 2;
	fmt.nSamplesPerSec = RATE;
	fmt.wBitsPerSample = 16;
	fmt.nBlockAlign = FRAME_SIZE;
	fmt.nAvgBytesPerSec = LOOP_SIZE;

	// The output runs at the rate of the primary buffer, so that the test 
	// signals do not go through a sample rate conversion
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
	{
		IDirectSoundBuffer *primary = NULL;

		if(SUCCEEDED(IDirectSound8_CreateSoundBuffer(ds, &desc, &primary, NULL)))
		{
			hr = IDirectSoundBuffer_SetFormat(primary, &fmt);
			if(FAILED(hr))
				Log("sound card refused 48khz: %08lx", hr);
			IDirectSoundBuffer_Release(primary);
		}
	}

	desc.dwFlags = DSBCAPS_GLOBALFOCUS | DSBCAPS_GETCURRENTPOSITION2;
	desc.dwBufferBytes = LOOP_SIZE;
	desc.lpwfxFormat = &fmt;
	hr = IDirectSound8_CreateSoundBuffer(ds, &desc, &loop, NULL);
	if(FAILED(hr))
	{
		Log("no sound buffer: %08lx", hr);
		loop = NULL;
		EndSound();
		return 0;
	}

	SoundQuiet();
	IDirectSoundBuffer_Play(loop, 0, 0, DSBPLAY_LOOPING);
	return 1;
}

void EndSound()
{
	FreeWAV();
	if(loop)
		IDirectSoundBuffer_Release(loop);
	if(ds)
		IDirectSound8_Release(ds);
	loop = NULL;
	ds = NULL;
}

// Writes the beep, or silence when it is not to be heard in any channel
static void WriteLoop(DWORD pos, DWORD size, int left, int right)
{
	void	*part[2] = { NULL, NULL };
	DWORD	bytes[2] = { 0, 0 }, i = 0, sample = 0;
	int		p = 0;
	HRESULT	hr = IDirectSoundBuffer_Lock(loop, pos, size, &part[0], &bytes[0], &part[1], &bytes[1], 0);

	if(hr == DSERR_BUFFERLOST)
	{
		IDirectSoundBuffer_Restore(loop);
		IDirectSoundBuffer_Play(loop, 0, 0, DSBPLAY_LOOPING);
		hr = IDirectSoundBuffer_Lock(loop, pos, size, &part[0], &bytes[0], &part[1], &bytes[1], 0);
	}
	if(FAILED(hr))
		return;

	for(p = 0; p < 2; p++)
	{
		s16 *data = (s16*)part[p];

		for(i = 0; data && i < bytes[p]/FRAME_SIZE; i++, sample++)
		{
			s16 v = 0;

			if((left || right) && sample < (DWORD)beepSamples)
				v = (s16)((beep[sample*2] << 8) | beep[sample*2 + 1]);
			*data++ = left ? v : 0;
			*data++ = right ? v : 0;
		}
	}
	IDirectSoundBuffer_Unlock(loop, part[0], bytes[0], part[1], bytes[1]);
}

void SoundQuiet()
{
	if(loop)
		WriteLoop(0, LOOP_SIZE, 0, 0);
	beepActive = 0;
}

void SoundUpdate()
{
	// Take it out once heard, or it would be back a second later
	if(loop && beepActive && Now() > beepEnd + 0.05)
	{
		WriteLoop(beepPos, beepSamples*FRAME_SIZE, 0, 0);
		beepActive = 0;
	}
}

void SoundBeep(int frame, int left, int right)
{
	DWORD	play = 0, write = 0, ahead = 0;
	double	now = 0, delay = 0;

	if(!loop)
		return;

	if(beepActive)
		WriteLoop(beepPos, beepSamples*FRAME_SIZE, 0, 0);

	if(FAILED(IDirectSoundBuffer_GetCurrentPosition(loop, &play, &write)))
		return;
	now = Now();

	// The last frame that was handed over is on screen one refresh after that,
	// and the next one to be drawn follows it
	delay = LastFrameShown() + (frame + 2)*FrameTime() - now;
	if(delay < 0)
		delay = 0;

	// Nothing can be placed before the write position
	ahead = (write + LOOP_SIZE - play) % LOOP_SIZE / FRAME_SIZE + SAFETY;
	if(delay*RATE > ahead)
		ahead = (DWORD)(delay*RATE);
	if(ahead > RATE/2)
		ahead = RATE/2;

	beepPos = (play/FRAME_SIZE + ahead) % RATE * FRAME_SIZE;
	beepEnd = now + (double)(ahead + beepSamples)/RATE;
	beepActive = 1;
	WriteLoop(beepPos, beepSamples*FRAME_SIZE, left, right);
}

/********************************************************/
/* WAV files, for MDFourier */

static u32 Get32(const u8 *p)
{
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24);
}

static u8 *ReadWholeFile(const char *filename, u32 *size)
{
	FILE	*file = fopen(filename, "rb");
	u8		*data = NULL;
	long	len = 0;

	if(!file)
		return NULL;

	fseek(file, 0, SEEK_END);
	len = ftell(file);
	rewind(file);
	if(len > 0)
		data = (u8*)malloc(len);
	if(data && fread(data, 1, len, file) != (size_t)len)
	{
		free(data);
		data = NULL;
	}
	fclose(file);
	*size = len;
	return data;
}

int LoadWAV(const char *filename)
{
	u8				*data = NULL;
	const u8		*samples = NULL;
	u32				size = 0, pos = 12, sampleSize = 0, format = 0;
	WAVEFORMATEX	fmt;
	DSBUFFERDESC	desc;
	void			*part = NULL;
	DWORD			bytes = 0;
	int				ok = 0;

	FreeWAV();
	if(!ds)
		return 0;

	data = ReadWholeFile(filename, &size);
	if(!data)
		return 0;

	memset(&fmt, 0, sizeof(fmt));
	if(size > 12 && !memcmp(data, "RIFF", 4) && !memcmp(data + 8, "WAVE", 4))
	{
		while(size - pos >= 8)
		{
			u32 len = Get32(data + pos + 4);

			if(len > size - pos - 8)
				len = size - pos - 8;
			if(!memcmp(data + pos, "fmt ", 4) && len >= 16)
			{
				memcpy(&fmt, data + pos + 8, 16);
				format = 1;
			}
			if(!memcmp(data + pos, "data", 4))
			{
				samples = data + pos + 8;
				sampleSize = len & ~(FRAME_SIZE - 1);
				break;
			}
			len += len & 1;
			if(len > size - pos - 8)
				break;
			pos += len + 8;
		}
	}

	if(format && sampleSize && fmt.wFormatTag == WAVE_FORMAT_PCM && fmt.nChannels == 2 &&
		fmt.wBitsPerSample == 16 && fmt.nSamplesPerSec == RATE)
	{
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		desc.dwFlags = DSBCAPS_GLOBALFOCUS | DSBCAPS_LOCSOFTWARE;
		desc.dwBufferBytes = sampleSize;
		desc.lpwfxFormat = &fmt;
		if(SUCCEEDED(IDirectSound8_CreateSoundBuffer(ds, &desc, &wav, NULL)))
		{
			if(SUCCEEDED(IDirectSoundBuffer_Lock(wav, 0, sampleSize, &part, &bytes, NULL, NULL, 0)))
			{
				memcpy(part, samples, bytes);
				IDirectSoundBuffer_Unlock(wav, part, bytes, NULL, 0);
				ok = 1;
			}
		}
		else
			wav = NULL;
	}
	free(data);
	if(!ok)
	{
		Log("could not use %s", filename);
		FreeWAV();
	}
	return ok;
}

void PlayWAV()
{
	if(!wav)
		return;
	IDirectSoundBuffer_SetCurrentPosition(wav, 0);
	IDirectSoundBuffer_Play(wav, 0, 0, 0);
}

int WAVPlaying()
{
	DWORD state = 0;

	return wav && SUCCEEDED(IDirectSoundBuffer_GetStatus(wav, &state)) && (state & DSBSTATUS_PLAYING);
}

void StopWAV()
{
	if(wav)
		IDirectSoundBuffer_Stop(wav);
}

void FreeWAV()
{
	if(wav)
	{
		IDirectSoundBuffer_Stop(wav);
		IDirectSoundBuffer_Release(wav);
	}
	wav = NULL;
}
