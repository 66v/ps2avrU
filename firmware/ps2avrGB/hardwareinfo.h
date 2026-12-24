#ifndef HARDWARE_INFO_H_GB
#define HARDWARE_INFO_H_GB

#include "eeprominfo.h"
#include "version.h"


// for test
//#define USING_SIMPLE_MODE

#define DISABLE_HARDWARE_MENU

#if defined(USING_SIMPLE_MODE)
#warning "=============================================================================================================="
#warning "Never compile production devices with USING_SIMPLE_MODE enabled"
#warning "=============================================================================================================="
#endif

#ifdef SPLIT
#define FIRMWARE        FIRMWARE_GB_SPLIT
#else
#define FIRMWARE        FIRMWARE_GB
#endif


// PB0-PB7 : col1 .. col8
// PA0-PA7 : row1 .. row8
// PC7-PC0 : row9 .. row16

// PD0 : LED NUM
// PD1 : LED CAPS
// PD2 : D+ / Clock
// PD3 : D- / Data
// PD4 : FULL LED
// PD5 : 3.6V switch TR
// PD6 : LED SCROLL
// PD7 : row17

// ----------------------------------------------------------------------------------
// #define DISABLED_TR_SWITCH
#define DIODE_DDR	DDRD
#define DIODE_PORT	PORTD
#define DIODE_PIN	5	 		// 제너 다이오드를 컨트롤할 D 핀 중에 하나;

#define LAYERS		4
#define COLUMNS 	8
#define ROWS 		15

// dualaction
#define DUALACTION_BYTES     0x80    // 128

// flash address
#define DUALACTION_ADDRESS      0x6580
#define KEYMAP_ADDRESS			0x6600
#define CUSTOM_MACRO_ADDRESS	0x6800

#define MACRO_BUFFER_SIZE 84
#define MACRO_PRESSED_BUFFER_SIZE 42
// eeprom macro
#define MACRO_SIZE_MAX 48
#define MACRO_SIZE_MAX_HALF 24
#define MACRO_NUM 12
#define MACRO_EXTRA_SIZE_MAX 28	// 360 / 12 = 30 이지만 28만 사용
#define MACRO_EXTRA_SIZE_MAX_HALF 14
#define MACRO_TOTAL_SIZE_MAX 76
#define MACRO_TOTAL_SIZE_MAX_HALF 38
/*
	퀵 매크로의 칸 (2.1.0). EEPROM 의 퀵 매크로 자리는 그대로(EEPROM_MACRO 12 × 48 + EEPROM_MACRO_EXTRA 12 × 28
	= 912바이트)이고, 이것을 이어 붙인 912바이트(예전의 12칸 × 76바이트 순서)를 16칸 × 56바이트로 다시 나눈다.
	칸 s 의 o 번째 바이트는 이어 붙인 자리의 56 × s + o 번째다(quickmacro.c 의 quickMacroAddress).
	마지막 16바이트(896–911)는 "16칸 배치로 썼다"는 표시 자리다. 설정 프로그램이 올릴 때와 키보드에서 녹화할 때 적는다.
	설정 프로그램이 읽고 쓰는 방법(예전 12칸 × 48 + 28 단위)은 바뀌지 않는다.
	!! 2.0.x 에서 올리면 예전 12칸 배치가 남으므로 Bootmapper-Rust 1.1.0 으로 옮긴다.
*/
#define QUICK_MACRO_NUM         16
#define QUICK_MACRO_SLOT_SIZE   56
#define QUICK_MACRO_MARKER_SIZE 16

// flash macro
/*
	0x6800 ~ 0x6FE0 (2016 bytes). 0x7000 부터는 부트로더라 더 늘릴 수 없다.
	2.0.2 까지: 12칸 × 168바이트(84단계).
	2.1.0 부터: 20칸 × 100바이트(50단계). 같은 자리를 더 잘게 나눴다. 긴 매크로는 칸 이어 쓰기로 다음 칸에 잇는다.
	            앞 2000바이트만 쓰고 뒤 16바이트는 비워 둔다.
	!! 2.0.x 에서 올리면 예전 칸 배치의 바이트를 새 배치로 읽으므로, 매크로를 새 배치로 다시 올려야 한다.
	   (Bootmapper-Rust 1.1.0 이 예전 파일을 새 배치로 바꿔 올린다)
*/
#define CUSTOM_MACRO_NUM 20
#define CUSTOM_MACRO_SIZE_MAX 			100 // = 50 * 2 (키, 쉬는 시간)
// 설정 프로그램이 커스텀 매크로 영역을 읽는 단위. 칸 크기와 상관없이 0x6800 부터 168바이트씩 12번(2016바이트)
// 읽게 해서, 칸 배치가 바뀌어도 읽는 방법은 2.0.x 와 같다. (vusb.c 의 OPTION_GET_REPORT_LENGTH_MACRO1~12)
#define CUSTOM_MACRO_READ_CHUNK         168
#define CUSTOM_MACRO_READ_CHUNKS        12

#endif
