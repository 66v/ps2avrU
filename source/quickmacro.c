#ifndef KEYMAPPER_C
#define KEYMAPPER_C

#include "timerinclude.h"
#include "global.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <stdio.h>
#include <avr/eeprom.h>

#include <util/delay.h>
#include <string.h>

// #include "print.h"
#include "quickmacro.h"
#include "hardwareinfo.h"
#include "keymap.h"
#ifndef CUSTOM_MACRO_NUM
#error "CUSTOM_MACRO_NUM 이 필요하다 (hardwareinfo.h)"
#endif
#include "keymatrix.h"
#include "keyindex.h"
#include "ps2avru_util.h"
#include "macrobuffer.h"
#include "main.h"
//#include "ps2main.h"
#include "usbmain.h"
#include "ledrender.h"
#include "keydownbuffer.h"
#include "quickswap.h"
//#include "lazyfn.h"
#include "custommacro.h"
#include "dualaction.h"
#include "bootmapper.h"
#include "fncontrol.h"
#include "esctilde.h"
#include "oddebug.h"

/*
 * 퀵 매크로 녹화
 *
 * 녹화한 바이트를 RAM 에 모았다가 한꺼번에 저장하지 않고, 받는 즉시 EEPROM 에 쓴다.
 * 칸이 넘쳐 다음 칸으로 이어질 때 76바이트를 한꺼번에 쓰면 그동안(약 0.25초) 키 입력을 놓친다.
 * 한 바이트씩 쓰면 한 번에 약 3.4ms 이고, 사람이 키를 누르는 간격보다 짧다.
 *
 * 저장 형식은 quickmacro.h 에 있다.
 */

// 녹화를 시작한 칸. 녹화 중이 아니면 255.
static uint8_t _macroIndex = 255;
// 지금 쓰고 있는 칸과 그 칸 안의 다음 쓸 자리.
static uint8_t _recordSlot;
static uint8_t _recordOffset;
// 눌린 채로 기록된 조합 키. 비트 i 가 (KEY_Modifiers + 1 + i) 번 키다.
static uint8_t _heldModifiers;
// 마지막으로 쓴 바이트가 쉼이면 그 쉼의 0.5초 개수, 아니면 0.
static uint8_t _lastDelayCount;

static bool _isQuickMacro = false;
static bool _isQuickMacroStopped;
static void __stopQuickMacro(void);

void enterFrameForMapper(void){

	// for quick macro save
	if(_isQuickMacroStopped && isReleaseAll() && !isActiveMacro())
	{
	    __stopQuickMacro();
	}
}

static void pushCharacter(char *xStr)
{
    // 버퍼에 쌓아두고 모두 출력되기를 기다린다.
    macro_key_t key = charToKey(xStr[0]);
    if(key.mode){
        pushMacroKeyIndex(KEY_LSHIFT);
    }
    pushMacroKeyIndex(key.keyindex);    // 같은 코드를 2개 입력한다. 첫번째는 press, 두번재는 release
    pushMacroKeyIndex(key.keyindex);
    // DEBUG_PRINT(("pushCharacter char %c : %d \n", xStr[0], key.keyindex));
    if(key.mode){
        pushMacroKeyIndex(KEY_LSHIFT);
    }

}

void printString(const char *xString)
{
	char c;
	uint8_t i;
	// DEBUG_PRINT(("printString len : %d string : %s \n", strlen(xString), xString));
    for (i = 0; i < strlen(xString); i++) {
        c = xString[i];
        // DEBUG_PRINT(("i = %d, %c ", i, c));
        // pushCharacter 는 첫 글자만 읽는다.
    	pushCharacter(&c);

    }
}

bool isMacroKey(uint8_t xKeyidx){
	if(xKeyidx >= KEY_CST_MAC1 && xKeyidx <= KEY_MAC12){
		return true;
	}
#if CUSTOM_MACRO_NUM > 12
	if(xKeyidx >= KEY_CST_MAC13 && xKeyidx <= KEY_CST_MAC20){
		return true;
	}
#endif
#if QUICK_MACRO_NUM > 12
	if(xKeyidx >= KEY_MAC13 && xKeyidx <= KEY_MAC16){
		return true;
	}
#endif
	return false;

}

// 매크로 키의 매크로 번호. 0 ~ CUSTOM_MACRO_NUM-1 은 커스텀 매크로, 그 뒤는 퀵 매크로(번호 - CUSTOM_MACRO_NUM).
// 커스텀 매크로 13~20(177~184)과 퀵 매크로 13~16(185~188)은 2.1.0 에서 더한 것이라 키 번호가 떨어져 있어 따로 계산한다.
uint8_t macroIndexOfKey(uint8_t xKeyidx){
#if CUSTOM_MACRO_NUM > 12
	if(xKeyidx >= KEY_CST_MAC13 && xKeyidx <= KEY_CST_MAC20){
		return 12 + (xKeyidx - KEY_CST_MAC13);
	}
#endif
#if QUICK_MACRO_NUM > 12
	if(xKeyidx >= KEY_MAC13 && xKeyidx <= KEY_MAC16){
		return CUSTOM_MACRO_NUM + 12 + (xKeyidx - KEY_MAC13);
	}
#endif
	if(xKeyidx >= KEY_MAC1){
		return CUSTOM_MACRO_NUM + (xKeyidx - KEY_MAC1);
	}
	return xKeyidx - KEY_CST_MAC1;
}

bool isEepromMacroKey(uint8_t xKeyidx){
	if(xKeyidx >= KEY_MAC1 && xKeyidx <= KEY_MAC12){
		return true;
	}
#if QUICK_MACRO_NUM > 12
	if(xKeyidx >= KEY_MAC13 && xKeyidx <= KEY_MAC16){
		return true;
	}
#endif
	return false;

}

// 매크로 적용됐으면 1, 아니면 0 반환;
uint8_t applyMacro(uint8_t xKeyidx){

	uint8_t gMacroIndex;

	if(isMacroKey(xKeyidx)){
		if(!isActiveMacro()){
		    gMacroIndex = macroIndexOfKey(xKeyidx);
		    if(hasCustomMacroAt(gMacroIndex)){
                clearMacroPressedBuffer();
                readCustomMacroAt(gMacroIndex);
		    }

		}else if(isRepeat()){
			clearRepeat();
			stopRepeat();
		}

        return 1;
	}
	return 0;
}

// 칸 xSlot 의 xOffset 번째 바이트가 있는 EEPROM 주소. (hardwareinfo.h 의 QUICK_MACRO_NUM 설명)
// 퀵 매크로 자리 912바이트를 예전 순서(76바이트 묶음마다 앞 48바이트는 EEPROM_MACRO, 뒤 28바이트는
// EEPROM_MACRO_EXTRA)로 이어 붙이고, 그 안에서 56 × xSlot + xOffset 번째 바이트를 찾는다.
// xSlot 이 QUICK_MACRO_NUM 이면 표시 자리(896–911)다.
static uint8_t *quickMacroAddress(uint8_t xSlot, uint8_t xOffset){
    uint16_t gAt = (uint16_t)xSlot * QUICK_MACRO_SLOT_SIZE + xOffset;
    uint8_t gChunk = gAt / MACRO_TOTAL_SIZE_MAX;
    uint8_t gIn = gAt - (uint16_t)gChunk * MACRO_TOTAL_SIZE_MAX;
    if(gIn >= MACRO_SIZE_MAX){
        return (uint8_t *)(EEPROM_MACRO_EXTRA + (MACRO_EXTRA_SIZE_MAX * gChunk) + (gIn - MACRO_SIZE_MAX));
    }
    return (uint8_t *)(EEPROM_MACRO + (MACRO_SIZE_MAX * gChunk) + gIn);
}

// "16칸 배치로 썼다"는 표시. 설정 프로그램(Bootmapper-Rust)의 custom_layout::QUICK_V2_MARKER 와 같아야 한다.
static const char _quickLayoutMarker[QUICK_MACRO_MARKER_SIZE] PROGMEM = "BM-QCKMAC-16x56!";

// 키보드에서 녹화하면 16칸 배치로 쓰므로 표시를 적는다. 이미 있으면 EEPROM 을 다시 쓰지 않는다.
static void markQuickMacroLayout(void){
    uint8_t i;
    for(i = 0; i < QUICK_MACRO_MARKER_SIZE; ++i){
        eeprom_update_byte(quickMacroAddress(QUICK_MACRO_NUM, i), pgm_read_byte(&_quickLayoutMarker[i]));
    }
}

uint8_t readQuickMacroByte(uint8_t xSlot, uint8_t xOffset){
    return eeprom_read_byte(quickMacroAddress(xSlot, xOffset));
}

static bool isLastSlot(void){
    return _recordSlot + 1 >= QUICK_MACRO_NUM;
}

static uint8_t countHeldModifiers(void){
    uint8_t gCount = 0;
    uint8_t gBits = _heldModifiers;
    while(gBits){
        gCount += gBits & 1;
        gBits >>= 1;
    }
    return gCount;
}

// 앞으로 쓸 수 있는 바이트 수. 마지막 칸이 아니면 다음 칸으로 이어 쓸 수 있으므로 넉넉하다.
static uint8_t getRecordRoom(void){
    if(!isLastSlot()) return 255;
    // 칸의 첫 자리는 머리표가 쓴다.
    return QUICK_MACRO_SLOT_SIZE - (_recordOffset == 0 ? 1 : _recordOffset);
}

// 한 바이트를 쓴다. 칸의 첫 바이트면 머리표를 먼저 쓰고, 칸이 넘치면 다음 칸으로 넘어간다.
// 부르는 쪽이 getRecordRoom() 으로 자리가 있는지 먼저 본다.
static void writeRecordByte(uint8_t xByte){
    if(_recordOffset == 0){
        markQuickMacroLayout();
        eeprom_update_byte(quickMacroAddress(_recordSlot, 0), QUICK_MACRO_HEAD_START);
        _recordOffset = 1;
    }
    // 마지막 칸이 아니면 칸의 마지막 자리에 "다음 칸에서 이어짐"을 쓰고 다음 칸으로 넘어간다.
    // 다음 칸에 무엇이 있었든 덮어쓴다.
    if(_recordOffset == QUICK_MACRO_SLOT_SIZE - 1 && !isLastSlot()){
        eeprom_update_byte(quickMacroAddress(_recordSlot, _recordOffset), QUICK_MACRO_NEXT);
        ++_recordSlot;
        eeprom_update_byte(quickMacroAddress(_recordSlot, 0), QUICK_MACRO_HEAD_CONTINUE);
        _recordOffset = 1;
    }
    eeprom_update_byte(quickMacroAddress(_recordSlot, _recordOffset), xByte);
    ++_recordOffset;
}

static void stopMacroInput(void){
	if(_isQuickMacro){
	    stopQuickMacro();
	}
}

// 쉼 키를 누를 때마다 0.5초를 더한다. 바로 앞에 쓴 것이 쉼이면 그 값을 늘리고, 아니면 새로 쓴다.
static void addRecordDelay(void){
    if(_lastDelayCount > 0 && _lastDelayCount < (QUICK_MACRO_DELAY_LAST - QUICK_MACRO_DELAY_FIRST + 1)){
        ++_lastDelayCount;
        // writeRecordByte 가 쉼을 쓴 뒤로 다른 바이트를 쓰지 않았으므로 바로 앞자리에 있다.
        eeprom_update_byte(quickMacroAddress(_recordSlot, _recordOffset - 1),
                QUICK_MACRO_DELAY_FIRST + _lastDelayCount - 1);
        return;
    }
    // 눌린 조합 키를 떼는 자리를 남겨 둔다.
    if(getRecordRoom() < countHeldModifiers() + 1){
        stopMacroInput();
        return;
    }
    writeRecordByte(QUICK_MACRO_DELAY_FIRST);
    _lastDelayCount = 1;
}

static uint8_t putMacro(uint8_t xKeyidx, uint8_t xIsDown){
    uint8_t gBit;

    if(xKeyidx == KEY_QUICK_DELAY){
        if(xIsDown) addRecordDelay();
        return KEY_NONE;    // 쉼 키는 컴퓨터로 보내지 않는다.
    }

	if(xKeyidx >= KEY_MAX) return KEY_NONE;		// 매크로 입력시 키값으로 변환할 수 없는 특수 키들은 중단;

    if(isModifierKeyindex(xKeyidx)){
        gBit = 1 << (xKeyidx - KEY_Modifiers - 1);
        if(xIsDown){
            if(_heldModifiers & gBit) return xKeyidx;
            // 이 키와, 지금 눌린 조합 키를 모두 뗄 자리를 남겨 둔다.
            if(getRecordRoom() < countHeldModifiers() + 2){
                stopMacroInput();
                return xKeyidx;
            }
            _heldModifiers |= gBit;
        }else{
            // 녹화를 시작하기 전에 누른 키를 뗀 것은 기록하지 않는다.
            if(!(_heldModifiers & gBit)) return xKeyidx;
            _heldModifiers &= ~gBit;
        }
    }else{
        // 일반 키는 누를 때 한 번만 기록한다. 재생할 때 눌렀다 뗀다.
        if(!xIsDown) return xKeyidx;
        if(getRecordRoom() < countHeldModifiers() + 1){
            stopMacroInput();
            return xKeyidx;
        }
    }

    writeRecordByte(xKeyidx);
    _lastDelayCount = 0;
	return xKeyidx;
}

// 녹화를 마친다. 아무것도 녹화하지 않았으면 칸을 비운다.
static void finishRecording(void){
    uint8_t i;
	if(_macroIndex >= QUICK_MACRO_NUM) return;

    if(_recordSlot == _macroIndex && _recordOffset == 0){
        eeprom_update_byte(quickMacroAddress(_macroIndex, 0), QUICK_MACRO_END);
    }else{
        // 눌린 채 남은 조합 키를 뗀다. 자리는 녹화하는 동안 남겨 두었다.
        for(i = 0; i < 8; ++i){
            if(_heldModifiers & (1 << i)){
                writeRecordByte(KEY_Modifiers + 1 + i);
            }
        }
        _heldModifiers = 0;
        if(_recordOffset < QUICK_MACRO_SLOT_SIZE){
            eeprom_update_byte(quickMacroAddress(_recordSlot, _recordOffset), QUICK_MACRO_END);
        }
    }
	_macroIndex = 255;
}

bool isQuickMacro(void){
	return _isQuickMacro;
}

void startQuickMacro(uint8_t xMacroIndex){
	_macroIndex = xMacroIndex;
    _recordSlot = xMacroIndex;
    _recordOffset = 0;
    _heldModifiers = 0;
    _lastDelayCount = 0;
	_isQuickMacro = true;
	_isQuickMacroStopped = false;

	blinkOnce(200);
	_delay_ms(100);
	blinkOnce(100);
}

static void __stopQuickMacro(void){

    _isQuickMacroStopped = false;
    finishRecording();

    blinkOnce(100);
}

void stopQuickMacro(void){
    _isQuickMacro = false;
    _isQuickMacroStopped = true;
}

uint8_t putKeyindex(uint8_t xKeyidx, uint8_t xCol, uint8_t xRow, uint8_t xIsDown)
{
    xKeyidx = getDualActionDownKeyIndexWhenIsCompounded(xKeyidx, false);

    return	putMacro(xKeyidx, xIsDown);
}

#endif
