
#include <stdio.h>
#include <stdbool.h>
#include <avr/eeprom.h>

#include "numlocklayer.h"
#include "ledrender.h"
#include "hardwareinfo.h"

static uint8_t _numlockLayer;

void initNumlockLayer(void)
{
    _numlockLayer = eeprom_read_byte((uint8_t *)EEPROM_NUMLOCK_LAYER);
    // 레이어 수를 넘는 값은 키맵 밖을 읽게 하므로 쓰지 않는다. (0xFF 는 저장된 적 없음)
    if(_numlockLayer >= LAYERS)
    {
        _numlockLayer = 0;
    }
}

uint8_t getNumlockLayer(void)
{
//    if(getLEDState() & LED_STATE_NUM)
//    {
        return _numlockLayer;
//    }
//    else
//    {
//        return 0;
//    }
}

void setNumlockLayer(uint8_t xNumlockLayer)
{
    // 호스트가 보낸 값을 그대로 저장하지 않는다.
    if(xNumlockLayer >= LAYERS) return;

    _numlockLayer = xNumlockLayer;
    eeprom_update_byte((uint8_t *)EEPROM_NUMLOCK_LAYER, _numlockLayer);
}
