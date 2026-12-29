#ifndef CONTROLLER_H
#define CONTROLLER_H

#include <kos.h>
#include "kostypes.h"

#define PNAME_SIZE	30

#define CONT_LTRIGGER	CONT_Z
#define CONT_RTRIGGER	CONT_D

// Names of the buttons in the texts
#ifdef __NAOMI__
	#define BTN_A	"B1"
	#define BTN_B	"B2"
	#define BTN_X	"B3"
	#define BTN_Y	"B4"
	#define BTN_L	"B5"
	#define BTN_R	"B6"
#else
	#define BTN_A	"A"
	#define BTN_B	"B"
	#define BTN_X	"X"
	#define BTN_Y	"Y"
	#define BTN_L	"L"
	#define BTN_R	"R"
#endif

extern uint8 isFishingRod, isMaracas, isStockController, isArcade, isKeyboard, isLightGun;

typedef cont_state_t controller;

void InitController();
cont_state_t *ReadController(uint16 num, uint16 *pressed);
void DetectControllerType(maple_device_t *dev);
void JoystickMenuMove(controller *st, int *sel, int maxsel, int *joycnt);
void JoystickDirections(controller *st, uint16 *pressed, int *joycntx, int *joycnty);

int rumble_puru(maple_device_t *dev, int type);
int stop_puru(maple_device_t *dev);
#endif
