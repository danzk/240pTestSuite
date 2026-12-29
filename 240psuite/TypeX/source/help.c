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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with 240p Test Suite; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA	02111-1307	USA
 */

#include <stdio.h>

#include "image.h"
#include "font.h"
#include "video.h"

#include "help.h"
#include "menu.h"
#include "controller.h"
#include "options.h"
#include "helpdata.c"	// made from the help folder when building

#define EXTRA_BUFFER 500

char *PrepareHelpText(char *text)
{
	u32  tsize = 0, pos = 0, ntextpos = 0;
	char *ntext = NULL;
	char **ControllerButtons = ControlNamesArcade;
	
	if(!text)
		return NULL;
	tsize = strlen(text);
	ntext = (char*)malloc(sizeof(char)*tsize+EXTRA_BUFFER);
	if(!ntext)
		return NULL;
		
	for(pos = 0; pos < tsize; pos++)
	{
		if(text[pos] != '$')
			ntext[ntextpos++] = text[pos];
		else
		{
			if(pos + 1 < tsize)
			{
				char button;
				char *buttonName = NULL;
				u32  bNamePos = 0, bNameLen= 0;
				
				button = text[pos+1];
				switch(button)
				{
					case 'S':
						buttonName = ControllerButtons[ControlButtonStart];
						break;
					case 'A':
						buttonName = ControllerButtons[ControlButtonA];
						break;
					case 'B':
						buttonName = ControllerButtons[ControlButtonB];
						break;
					case 'X':
						buttonName = ControllerButtons[ControlButtonX];
						break;
					case 'Y':
						buttonName = ControllerButtons[ControlButtonY];
						break;
					case 'L':
						buttonName = ControllerButtons[ControlButtonL];
						break;
					case 'R':
						buttonName = ControllerButtons[ControlButtonR];
						break;
					case 'H':
						buttonName = "Type X";
						break;
					default:
						buttonName = ControllerButtons[ControlButtonA];
						break;
				}
				pos++;
				
				ntext[ntextpos++] = '#';
				ntext[ntextpos++] = 'G';
				
				bNameLen = strlen(buttonName);
				for(bNamePos = 0; bNamePos < bNameLen; bNamePos++)				
				{
					if(ntextpos+1 < tsize+EXTRA_BUFFER)
						ntext[ntextpos++] = buttonName[bNamePos];
				}
				
				ntext[ntextpos++] = '#';
				ntext[ntextpos++] = 'G';
			}
		}
	}
	if(ntextpos+1 < tsize+EXTRA_BUFFER)
		ntext[ntextpos++] = '\0';
	return ntext;
}

void HelpWindow(ImagePtr screen)
{
	int 			done = 0, npages = 0, page = 0, refresh = 1, view = 0;
	u32				pressed = 0;		
	ImagePtr		back;
	char 			*HelpDisplay = NULL;

	if(!HelpData)
		return;
		
	while(HelpData[page++] != NULL)
		npages ++;
	
	page = 0;

	back = LoadImage(HELPIMG, 0);
	if(!back)
		return;
		
	back->alpha = 0xAA;
	view = SetView(VIEW_MENU);
			
	while(!done && !EndProgram) 
	{
		ControllerScan();
		
		pressed = Controller_ButtonsDown(0);
		
					
		if (pressed & PAD_BUTTON_A)
			refresh = 1;
			
		if (pressed & PAD_BUTTON_B)
			done =	1;	
							
		if (pressed & PAD_BUTTON_LEFT)
		{
			page --;
			refresh = 1;
		}
		
		if (pressed & PAD_BUTTON_RIGHT)
		{			
			page ++;
			refresh = 1;
		}

		if(page > npages - 1)
			page = npages - 1;

		if(page < 0)
			page = 0;
			
		if(refresh)
		{
			if(HelpDisplay)
			{
				free(HelpDisplay);
				HelpDisplay = NULL;
			}
			HelpDisplay = PrepareHelpText(HelpData[page]);
			refresh = 0;
		}

		StartScene();
		if(screen)
			DrawImage(screen);
		DrawImage(back);
		DrawStringS(34, 42, 0xff, 0xff, 0xff, HelpDisplay); 

		DrawButtonHint(200, "to return", ControlButtonB);
		EndScene();
	}
	
	if(HelpDisplay)
	{
		free(HelpDisplay);
		HelpDisplay = NULL;
	}
	
	SetView(view);
	FreeImage(&back);
	return;
}


