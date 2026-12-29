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

/* DirectSound output, always 48khz 16 bit stereo */

#ifndef SOUND_H
#define SOUND_H

#include "platform.h"

int InitSound(void *window);	// 0 if there is no sound device
void EndSound();

// Plays the 1khz beep in the given channels, so that it is heard when a frame 
// is seen: 0 is the next frame to be drawn, 1 the one after that, and so on. 
// Asking a few frames ahead makes up for the latency of the sound card.
void SoundBeep(int frame, int left, int right);
void SoundQuiet();
void SoundUpdate();				// called on every frame

int LoadWAV(const char *filename);	// 48khz 16 bit stereo, 0 if it can't be used
void PlayWAV();
int WAVPlaying();
void StopWAV();
void FreeWAV();

#endif
