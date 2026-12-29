/* 
 * 240p Test Suite
 * Copyright (C)2014 Artemio Urbina (Wii GX)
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
 
#ifndef MENU_H
#define MENU_H

#include "image.h"

#define VERSION_NUMBER "Type X Ver. 1.00"
#define VERSION_DATE "29/12/2026"

extern u8 DrawMenu;
extern char **HelpData;
extern u8 EndProgram;
extern u8 ChangeVideoEnabled;

void ShowMenu();
void SelectVideoMode(ImagePtr title);
void ChangeOptions(ImagePtr Back);
void DrawMessageBox(ImagePtr scene, char *msg);
void DrawButtonHint(u16 y, char *text, int button);	// "Press B1 to..."

void DrawCredits(ImagePtr Back);
void DrawIntro();

extern ImagePtr 	sd_b1, sd_b2;
void SD_blink_cycle(ImagePtr sd);

#ifndef MENUDATA
#define MENUDATA
typedef struct menu_data {
    int		option_value;
	char	*option_text;
} fmenudata;
#endif

#define MENU_CANCEL -1

int SelectMenu(char *title, fmenudata *menu_data, int num_options, int selected_option);
int SelectMenuEx(char *title, fmenudata *menu_data, int num_options, int selected_option, char **helpfile);

#endif
