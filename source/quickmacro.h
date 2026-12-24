#ifndef QUICKMACRO_H
#define QUICKMACRO_H

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>
#include <util/delay.h>

#include "main.h"
#include "hardwareinfo.h"
#include "keymap.h"
#include "keymatrix.h"
#include "ps2avru_util.h"
#include "macrobuffer.h"
#include "bootmapper.h"

#define KEY_MAPPING_COUNT_MAX 2500

#define STEP_INPUT_MACRO 11

/*
 * 퀵 매크로 저장 형식 (펌웨어 2.0.0 부터)
 *
 * 칸 하나는 76바이트다. EEPROM 에는 앞 48바이트(EEPROM_MACRO)와 뒤 28바이트(EEPROM_MACRO_EXTRA)로
 * 나뉘어 있다. 첫 바이트가 머리표다.
 *
 *   QUICK_MACRO_HEAD_START    : 이 칸에서 녹화를 시작했다.
 *   QUICK_MACRO_HEAD_CONTINUE : 앞 칸에서 넘쳐 이어 쓴 칸이다. 이 칸의 매크로 키는 눌러도 재생하지 않는다.
 *   그 밖의 값                : 1.5.x 까지의 예전 형식이다. 모든 바이트가 누름과 뗌을 번갈아 뜻한다.
 *
 * 머리표 뒤의 바이트
 *
 *   1 .. KEY_MAX-1   : 키. 조합 키(Ctrl, Shift, Alt, GUI)는 처음 나오면 누름, 다시 나오면 뗌이다.
 *                      그 밖의 키는 한 바이트가 눌렀다 뗌이다.
 *   QUICK_MACRO_DELAY_FIRST .. QUICK_MACRO_DELAY_LAST
 *                    : 쉼. (값 - QUICK_MACRO_DELAY_FIRST + 1) x 0.5초.
 *   QUICK_MACRO_NEXT : 다음 칸에서 이어진다. 다음 칸의 머리표가 QUICK_MACRO_HEAD_CONTINUE 일 때만 이어 재생한다.
 *                      다음 칸에 새로 녹화했으면 이 칸에서 끝난다.
 *   0, 255           : 끝. 칸 끝(76바이트)까지 채웠으면 끝 표시 없이 끝난다.
 *
 * 마지막 칸(12번)이 아니면, 칸의 마지막 자리는 QUICK_MACRO_NEXT 를 위해 남긴다.
 */
#define QUICK_MACRO_HEAD_START      0xFB
#define QUICK_MACRO_HEAD_CONTINUE   0xFD
#define QUICK_MACRO_NEXT            0xFE
#define QUICK_MACRO_END             0x00
#define QUICK_MACRO_DELAY_FIRST     0xC0
#define QUICK_MACRO_DELAY_LAST      0xEA    // 43 x 0.5초 = 21.5초. 더 길면 쉼을 여러 개 쓴다.

#define isQuickMacroDelayByte(b)    ((b) >= QUICK_MACRO_DELAY_FIRST && (b) <= QUICK_MACRO_DELAY_LAST)
#define isModifierKeyindex(k)       ((k) > KEY_Modifiers && (k) < KEY_Modifiers_end)

// event loop
void enterFrameForMapper(void);
void printString(const char *xString);

// 매크로 등록중인지 확인;
bool isMacroKey(uint8_t xKeyidx);
bool isEepromMacroKey(uint8_t xKeyidx);
// 매크로 키의 매크로 번호 (커스텀 0~, 퀵은 CUSTOM_MACRO_NUM~). isMacroKey() 인 키에만 쓴다.
uint8_t macroIndexOfKey(uint8_t xKeyidx);
// 매크로 적용됐으면 1, 아니면 0 반환;
uint8_t applyMacro(uint8_t xKeyidx);
uint8_t putKeyindex(uint8_t xKeyidx, uint8_t xCol, uint8_t xRow, uint8_t xIsDown);
//void readMacro(uint8_t xMacroIndex);

bool isQuickMacro(void);
void startQuickMacro(uint8_t xMacroIndex);
void stopQuickMacro(void);

// 퀵 매크로 xSlot 번 칸(0부터)의 xOffset 번째 바이트를 읽는다. xOffset 은 0..75.
uint8_t readQuickMacroByte(uint8_t xSlot, uint8_t xOffset);

#endif
