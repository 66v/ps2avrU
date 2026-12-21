
#ifndef USBMAIN_H
#define USBMAIN_H

#include "global.h"
#include <avr/io.h>

void usb_main(void);

/*
 * 자동 복구 기록 (2.0.2)
 *
 * - 메인 루프가 2초 넘게 돌지 않으면 워치독이 칩을 다시 시작한다. 다음에 켜질 때 hangs 를 하나 올린다.
 * - PC 가 USB 신호는 보내는데 키 보고를 3초 넘게 가져가지 않으면 USB 를 뺐다 꽂은 것처럼 다시 연결한다.
 *   같은 일이 이어지면 기다리는 시간을 두 배씩 늘린다(최대 48초). 이어지는 동안은 stalls 를 한 번만 올린다.
 * - 두 횟수는 EEPROM(EEPROM_RECOVERY)에 남아 USB 를 다시 꽂아도 사라지지 않는다.
 *
 * bm info 가 설정 정보(53바이트)와 i2c 상태(8바이트) 뒤에서 이 8바이트를 읽는다.
 */
#define RECOVERY_DIAG_MARKER    0xD2
#define RECOVERY_EEPROM_SIZE    5       // marker, stalls, hangs 만 EEPROM 에 둔다.

typedef struct {
    uint8_t marker;         // RECOVERY_DIAG_MARKER
    uint16_t stalls;        // 키 보고가 쌓여 USB 를 다시 연결한 일 (누적)
    uint16_t hangs;         // 메인 루프가 멈춰 워치독이 다시 시작한 일 (누적)
    uint8_t resetFlags;     // 이번에 켜질 때의 MCUCSR (PORF 0x01, EXTRF 0x02, BORF 0x04, WDRF 0x08)
    uint8_t reconnects;     // 켜진 뒤 USB 를 다시 연결한 횟수 (최대 255)
    uint8_t reserved;
} recovery_diag_t;

extern recovery_diag_t recoveryDiag;

//! 일부러 워치독으로 다시 시작하기 직전에 부른다. 다음에 켜질 때 멈춤으로 세지 않는다.
void prepareIntentionalReset(void);

#endif
