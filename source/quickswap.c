#include <stdio.h>
#include <string.h>
#include <avr/eeprom.h>
#include <util/delay.h>

// #include "print.h"
#include "quickswap.h"
#include "keymap.h"
#include "hardwareinfo.h"
#include "keydownbuffer.h"
#include "ledrender.h"
#include "main.h"
#include "enterframe.h"

static uint8_t quickSwapMode;
static uint8_t enabledQuickSwapCount;
static uint16_t quickSwapCountMax;
static uint16_t _quickSwapCount;
static bool _isPendingToggle = false;
static void applyQuickSwap(void);

void initQuickSwap(void){

	quickSwapMode = eeprom_read_byte((uint8_t *)EEPROM_QUICK_SWAP);
	if(quickSwapMode == 0xFF) quickSwapMode = 0;

	if(INTERFACE == INTERFACE_PS2){
		quickSwapCountMax = setDelay(QUICKSWAP_COUNT_MAX);	// 프레임 수
	}else{
		quickSwapCountMax = MS_TO_FRAME_TICKS(QUICKSWAP_HOLD_MS);	// 실제 시간
	}
}
/**
	전달되는 키인덱스를 현재 퀵스왑 형식에 맞게 변환;
*/
uint8_t getQuickSwapKeyindex(uint8_t xKeyidx){

	//apply quick swap
	if((quickSwapMode & QUICKSWAP_ALT_GUI) == QUICKSWAP_ALT_GUI){
		if(xKeyidx == KEY_LALT){
			xKeyidx = KEY_LGUI;
		}else if(xKeyidx == KEY_LGUI){
			xKeyidx = KEY_LALT;
		}else if(xKeyidx == KEY_RALT){
			xKeyidx = KEY_RGUI;
		}else if(xKeyidx == KEY_RGUI){
			xKeyidx = KEY_RALT;
		}
	}
	return xKeyidx;
}
static void applyQuickSwap(void) {
	static uint8_t prevModifier = 0;

	if(getDownBufferAt(0) > 0){
		enabledQuickSwapCount = 0;
		return;
	}

	uint8_t gModi = getModifierDownBuffer();

	if(gModi != prevModifier) {

        if(gModi == (MODI_RSHIFT|MODI_LALT|MODI_LGUI) || gModi == (MODI_RSHIFT|MODI_RALT|MODI_RGUI) || gModi == (MODI_RSHIFT|MODI_LALT|MODI_RGUI) || gModi == (MODI_RSHIFT|MODI_RALT|MODI_LGUI)){	// ALT + GUI + R SHIFT
            _quickSwapCount = 0;
            enabledQuickSwapCount = COUNT_TYPE_QUICKSWAP_ALT_GUI;
        }else{
            enabledQuickSwapCount = 0;
        }

        prevModifier = gModi;

    }

//}
//static void countQuickSwapEnabled(void){
	if(enabledQuickSwapCount && (_quickSwapCount += getFrameTicks()) > quickSwapCountMax){
		if(enabledQuickSwapCount == COUNT_TYPE_QUICKSWAP_ALT_GUI){
			// 깜빡임은 바로 보여 주고, 모드는 키를 모두 뗀 뒤에 바꾼다. (켜질 때 2번, 꺼질 때 1번)
			blinkOnce(50);
			if((quickSwapMode & QUICKSWAP_ALT_GUI) != QUICKSWAP_ALT_GUI){
				_delay_ms(50);
				blinkOnce(100);
			}
			_isPendingToggle = true;
		}
		enabledQuickSwapCount = 0;
	}

	// 키를 누른 상태에서 모드를 바꾸면, 뗄 때의 키가 누를 때와 달라진다.
	// 좌우가 엇갈린 조합(LAlt + RGui 등)에서는 Alt 와 GUI 가 눌린 채로 남으므로 모두 뗀 뒤에 바꾼다.
	if(_isPendingToggle && gModi == 0){
		_isPendingToggle = false;
		quickSwapMode ^= QUICKSWAP_ALT_GUI;
		eeprom_update_byte((uint8_t *)EEPROM_QUICK_SWAP, quickSwapMode);
	}

}

void enterFrameForQuickSwap(void){
	applyQuickSwap();

//	countQuickSwapEnabled();
}
