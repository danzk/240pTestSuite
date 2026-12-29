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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with 240p Test Suite; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef HELP_H
#define HELP_H

#include "image.h"

#define COLORBLEEDHELP	bleed_txt
#define CHECKHELP		check_txt
#define COLORBARSHELP	colors_txt
#define GENERALHELP		general_txt
#define GRAYHELP		gray_txt
#define GRIDHELP    	grid_txt
#define GRID224HELP    	grid224_txt
#define PLUGEHELP		pluge_txt
#define STRIPESHELP		stripes_txt
#define BACKLITHELP		backlit_txt
#define IREHELP  		ire100_txt
#define ALTERNATE		alt240p_txt
#define SOUNDHELP		sound_txt
#define DROPSHADOW		dshadow_txt
#define STRIPED			striped_txt
#define GRIDSCROLL		gridscroll_txt
#define SCROLL			scroll_txt
#define TIMINGLAG		timereflex_txt
#define PASSIVELAG		passivelag_txt
#define WHITEHELP 		white_txt
#define COLOR601HELP	color601_txt
#define SMPTECOLOR 		SMPTEColor_txt
#define MONOSCOPEHELP	monoscope_txt
#define SHARPNESSHELP	sharpness_txt
#define OVERSCANHELP	overscan_txt
#define VIDEOMODEHELP	vmode_txt
#define OPTIONSHELP		options_txt
#define DIAGONALHELP	diagonal_txt
#define CONVHELP		convergence_txt
#define DISPLAYHELP		display_txt
#define HCFRHELP		hcfr_txt
#define HCFR_MENUHELP	hcfr_menu_txt
#define MDFHELP			mdfourier_txt
#define AUDIOSYNCHELP	audiosync_txt
#define PHASEHELP		phase_txt
#define DISAPHELP		disappear_txt

#include "helpdata.h"	// made from the help folder when building

void HelpWindow(ImagePtr screen);

#endif

