#ifndef CUSTOMMACRO_H
#define CUSTOMMACRO_H

#include <stdio.h>
#include <stdbool.h>
#include "global.h"

#define BYTE_PER_KEYCODE	4

/*
	1 keycode use 4byte
	down 2byte up 2byte
	2byte : 1byte = keyindex, 1byte = 8bit(1bit = up/down flag, 7bit = delay * 100ms);
*/

/*
 * 커스텀 매크로 칸 이어 쓰기 (펌웨어 2.0.0 부터)
 *
 * 키 자리에 퀵 매크로와 같은 표(quickmacro.h)를 쓴다. 표가 든 쌍의 속성 바이트는 0 이다.
 *
 *   칸 맨 앞의 (QUICK_MACRO_HEAD_CONTINUE, 0) : 앞 칸에서 이어지는 칸. 이 칸의 키(CST MacN)로는 재생하지 않는다.
 *   (QUICK_MACRO_NEXT, 0)                    : 이 칸은 여기서 끝난다. 다음 칸이 QUICK_MACRO_HEAD_CONTINUE 로
 *                                              시작하면 그 칸의 두 번째 쌍부터 이어서 재생하고, 아니면 멈춘다.
 *
 * 누름과 뗌은 칸을 넘어서도 나온 순서로 정한다(매크로 버퍼). 앞 칸에서 누른 키를 다음 칸에서 뗄 수 있다.
 */
void initCustomMacro(void);

bool hasCustomMacroAt(uint8_t xMacroIndex);

void readCustomMacroAt(uint8_t xMacroIndex);

bool isActiveCustomMacro(void);

void enterFrameForCustomMacro(void);

void closeCustomMacro(void);

#endif
