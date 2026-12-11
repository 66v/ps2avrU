/*
 * 키보드 고유 ID. 설명은 deviceid.h 에 있다.
 */

#include <stdint.h>
#include <stdbool.h>
#include <avr/io.h>
#include <avr/eeprom.h>
#include "deviceid.h"
#include "eeprominfo.h"

static uint8_t _pool[DEVICE_ID_SIZE];
static uint8_t _stirCount;
static bool _isReady = false;

// USB 문자열 디스크립터: 머리 1개(길이, 종류) + 글자 16개. V-USB 는 UTF-16 한 글자를 int 하나로 쓴다.
static int _serialDescriptor[1 + DEVICE_ID_SIZE * 2];

// 한 바이트를 풀 전체에 퍼뜨린다. 암호용은 아니고, 입력의 작은 차이가 모든 바이트에 퍼지게만 한다.
static void mix(uint8_t xValue){
    uint8_t carry = xValue;
    uint8_t i;
    for(i = 0; i < DEVICE_ID_SIZE; ++i){
        uint8_t x = _pool[i] ^ carry;
        x = (uint8_t)((x << 3) | (x >> 5));
        x += (uint8_t)(0x9D + i * 0x3B);
        carry ^= x;
        _pool[i] = x;
    }
}

void stirDeviceId(void){
    if(_isReady) return;
    mix(TCNT2);     // 커스텀 매크로 타이머, F_CPU/32 (2.7us 마다 1)
    mix(TCNT1L);    // LED 타이머 (켜져 있을 때 F_CPU/8)
    mix(TCNT0);     // 프레임 시간 타이머 (F_CPU/1024)
    mix(++_stirCount);
}

static bool isBlank(const uint8_t *xId){
    uint8_t ones = 0xFF;
    uint8_t zeros = 0x00;
    uint8_t i;
    for(i = 0; i < DEVICE_ID_SIZE; ++i){
        ones &= xId[i];
        zeros |= xId[i];
    }
    return ones == 0xFF || zeros == 0x00;
}

static int hexDigit(uint8_t xNibble){
    return xNibble < 10 ? ('0' + xNibble) : ('A' + xNibble - 10);
}

static void prepare(void){
    uint8_t id[DEVICE_ID_SIZE];
    uint8_t i;

    eeprom_read_block(id, (const void *)EEPROM_DEVICE_ID, DEVICE_ID_SIZE);
    if(isBlank(id)){
        stirDeviceId();
        for(i = 0; i < DEVICE_ID_SIZE; ++i){
            id[i] = _pool[i];
        }
        if(isBlank(id)){
            id[0] ^= 0x5A;
        }
        // 한 번만 쓴다. 8바이트 쓰기는 약 30ms 걸리고, 그동안 USB 인터럽트는 계속 동작한다.
        eeprom_update_block(id, (void *)EEPROM_DEVICE_ID, DEVICE_ID_SIZE);
    }

    _serialDescriptor[0] = USB_STRING_DESCRIPTOR_HEADER(DEVICE_ID_SIZE * 2);
    for(i = 0; i < DEVICE_ID_SIZE; ++i){
        _serialDescriptor[1 + i * 2] = hexDigit(id[i] >> 4);
        _serialDescriptor[2 + i * 2] = hexDigit(id[i] & 0x0F);
    }
    _isReady = true;
}

usbMsgLen_t deviceIdSerialDescriptor(void){
    if(!_isReady){
        prepare();
    }
    usbMsgPtr = (usbMsgPtr_t)_serialDescriptor;
    return sizeof(_serialDescriptor);
}
