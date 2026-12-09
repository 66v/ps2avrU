#ifndef QUICKSWAP_H
#define QUICKSWAP_H

#include <stdio.h>

#include "main.h"

#ifdef DEBUG_QUICKSWAP_H
	#define QUICKSWAP_COUNT_MAX 500
#else
	#define QUICKSWAP_COUNT_MAX 5000
#endif

// USB 에서는 실제 시간으로 잰다. QUICKSWAP_COUNT_MAX 는 PS/2 의 프레임 수로만 쓴다.
#define QUICKSWAP_HOLD_MS		5000

#define COUNT_TYPE_QUICKSWAP_ALT_GUI 	2
#define QUICKSWAP_ALT_GUI				(1 << 0) 	// bit index for eeprom write
#define QUICKSWAP_CAPS_LCTRL			(1 << 1) 	// bit index for eeprom write
/**
	전달되는 키인덱스를 현재 퀵스왑 형식에 맞게 변환;
*/
uint8_t getQuickSwapKeyindex(uint8_t xKeyidx);
void initQuickSwap(void);

void enterFrameForQuickSwap(void);

#endif