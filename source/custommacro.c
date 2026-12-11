
#include <avr/pgmspace.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <string.h>
#include "global.h"
#include "common_inc.h"

#include "custommacro.h"
#include "hardwareinfo.h"
#include "macrobuffer.h"
#include "timerinclude.h"
#include "ledrender.h"
#include "oddebug.h"
#include "quickmacro.h"

// #define TICKS_PER_SEC                    1000             // (1/1000)초
#define CUSTOMMACRO_TIMER_COUNT_START   6   //256 - (F_CPU / TICKS_PER_SEC / 64)

// 타이머2는 분주비 32 로 돌고(startTimerCustomMacro) 250 을 세면 넘친다. 12MHz 에서 1초에 1500번이다.
#define TIMER_OVERFLOWS_PER_SEC         (F_CPU / 32 / (256 - CUSTOMMACRO_TIMER_COUNT_START))

// 커스텀 매크로 딜레이 0.1초에 해당하는 타이머 횟수. 12MHz 에서 150 이다.
// 1.5.x 까지는 75 였다. 분주비 64 를 기준으로 계산한 값이라 딜레이가 설정의 절반(0.1초 → 0.05초)으로
// 동작했다(K-06). 클라이언트가 0.1초 단위로 보여 주는 값과 같아지도록 실제 분주비로 계산한다.
#define COUNT_FOR_100_MS                (TIMER_OVERFLOWS_PER_SEC / 10)

// 퀵 매크로의 쉼 0.5초에 해당하는 타이머 횟수. 12MHz 에서 750 이다.
#define COUNT_FOR_HALF_SECOND           (TIMER_OVERFLOWS_PER_SEC / 2)

static uint8_t _currentMacroIndex = 255;
static bool _isActiveCustomMacro = false;
// 재생 중인 매크로가 퀵 매크로의 새 형식(2.0.0)인가. 그렇다면 _currentMacroIndex 는 칸이 넘칠 때마다 1씩 는다.
static bool _isQuickMacroV2 = false;
// 쉼을 시작하기 전에, 앞서 넣은 키가 모두 나가기를 기다리는 중인가.
static bool _isWaitingForEmptyQueue = false;
static int _customMacroDelay;
static int macroCounter;
volatile int _countForMs;

static void pushNextKeyIndex(void);
static void pushNextQuickMacroStep(void);
static void timerActionCustomMacro(void);
static void startTimerCustomMacro(void);
static void stopTimerCustomMacro(void);

void initCustomMacro(void){
    timer2Init();
    timerAttach(TIMER2OVERFLOW_INT, timerActionCustomMacro);
    stopTimerCustomMacro();
}

static void timerActionCustomMacro(void){
    outb(TCNT2, CUSTOMMACRO_TIMER_COUNT_START); /* value counts up from this to zero */

    ++_countForMs;
}

static void startTimerCustomMacro(void){
    // timer2SetPrescaler(TIMERRTC_CLK_DIV64);  /* value counts up from this to zero */

    // atmega32 타이머, 카운터2번 컨트롤 분주비
    // atmega128은 다름.
    // TCCR2 |= (1<<CS20); //  clk/1 (From prescaler) 
    // TCCR2 |= (1<<CS21); //  clk/8 (From prescaler) 
    TCCR2 |= (1<<CS21)|(1<<CS20); // clk/32 (From prescaler)
    // TCCR2 |= (1<<CS22); // clk/64 (From prescaler)
    // TCCR2 |= (1<<CS122)|(1<<CS20); //  clk/128 (From prescaler) 
    // TCCR2 |= (1<<CS122)|(1<<CS21); //  clk/256 (From prescaler)     
    // TCCR2 |= (1<<CS22)|(1<<CS21)|(1<<CS21); // clk/1024 (From prescaler)
}

static void stopTimerCustomMacro(void){
    timer2SetPrescaler(TIMERRTC_CLK_STOP); // No clock source (Timer/Counter stopped).  
    // TCCR2 &= ~((1<<CS22)|(1<<CS21)|(1<<CS20)); // No clock source (Timer/Counter stopped).   
}

bool hasCustomMacroAt(uint8_t xMacroIndex){
    uint8_t gKeyidx = 0;

    if(xMacroIndex >= CUSTOM_MACRO_NUM)    // eeprom macro
    {
        gKeyidx = eeprom_read_byte((uint8_t *)(EEPROM_MACRO+(MACRO_SIZE_MAX * (xMacroIndex - CUSTOM_MACRO_NUM))));
    }else{
        gKeyidx = pgm_read_byte((uint8_t*)CUSTOM_MACRO_ADDRESS+(CUSTOM_MACRO_SIZE_MAX * xMacroIndex));
    }
    // 앞 칸에서 이어 쓴 칸은 그 칸의 키로 재생하지 않는다. 커스텀 매크로도 같다(2.0.0).
    if(gKeyidx == QUICK_MACRO_HEAD_CONTINUE){
        return false;
    }
    // 매크로의 첫번째 byte의 값이 있는지 확인;
    if(gKeyidx > 0 && gKeyidx < 255){
        return true;
    }
    return false;
}

// 매크로가 실행되면 timer2를 작동시켜서 정해진 delay마다 매크로 버퍼에 keyindex를 넣어 준다.
// 해당 매크로의 실행이 완료되기 전까지 다른 키입력은 막는다.
void readCustomMacroAt(uint8_t xMacroIndex){
    if(_isActiveCustomMacro) return;
    // 매크로 안에 든 매크로 키는 hasCustomMacroAt 을 거치지 않고 여기로 온다.
    // 앞 칸에서 이어지는 칸이면 그 칸의 머리표를 키로 재생하지 않도록 여기서도 막는다.
    if(!hasCustomMacroAt(xMacroIndex)){
        stopRepeat();
        return;
    }

    _isActiveCustomMacro = true;
    _currentMacroIndex = xMacroIndex;
    _customMacroDelay = 0;
    macroCounter = 0;
    _isWaitingForEmptyQueue = false;
    _isQuickMacroV2 = xMacroIndex >= CUSTOM_MACRO_NUM
        && readQuickMacroByte(xMacroIndex - CUSTOM_MACRO_NUM, 0) == QUICK_MACRO_HEAD_START;
    if(_isQuickMacroV2){
        macroCounter = 1;   // 머리표 다음부터 읽는다.
    }

    pushNextKeyIndex();

    startTimerCustomMacro();
}

void closeCustomMacro(void){
    _isActiveCustomMacro = false;
    _isQuickMacroV2 = false;
    _isWaitingForEmptyQueue = false;
    stopTimerCustomMacro();
}

static bool isOverSize(void)
{
    if(_currentMacroIndex >= CUSTOM_MACRO_NUM )
    {   // eeprom
    // extra macro 를 포함한 사이즈
        return MACRO_TOTAL_SIZE_MAX <= macroCounter;
    }
    else
    {
        return CUSTOM_MACRO_SIZE_MAX <= macroCounter;
    }
}

// _countForMs 는 timer2 인터럽트가 올리는 16비트 값이라, 읽고 쓸 때 인터럽트를 잠깐 막는다.
// (막지 않으면 아래 바이트가 넘어가는 순간에 읽어 최대 255 큰 값을 얻는다)
static int getCountForMs(void){
    int gCount;
    uint8_t gSreg = SREG;
    cli();
    gCount = _countForMs;
    SREG = gSreg;
    return gCount;
}

static void clearCountForMs(void){
    uint8_t gSreg = SREG;
    cli();
    _countForMs = 0;
    SREG = gSreg;
}

static void pushNextKeyIndex(void){
    clearCountForMs();
    _customMacroDelay = 0;

    if(_isQuickMacroV2){
        pushNextQuickMacroStep();
        return;
    }

    uint8_t gKeyindex;
    // isDown/delay
    // 0b10000000 : isDown
    // 0b01111111 : delay * 100 ms
    uint8_t gDownDelay;
//    uint8_t gIsDown;
    uint8_t gDelay;
    while(1){
        if(isOverSize()){
            closeCustomMacro();
            break;
        }

//        DBG1(0x73, (void *)&macroCounter, 1);
        // key index
        if(_currentMacroIndex >= CUSTOM_MACRO_NUM )
        {   // eeprom
            // macroCounter 가 MACRO_SIZE_MAX보다 크거나 같다면 extra macro 를 이용한다.
            if(macroCounter >= MACRO_SIZE_MAX) {
                gKeyindex = eeprom_read_byte((uint8_t *)(EEPROM_MACRO_EXTRA + (MACRO_EXTRA_SIZE_MAX * (_currentMacroIndex-CUSTOM_MACRO_NUM)) - MACRO_SIZE_MAX + macroCounter++));
            }
            else {                
                gKeyindex = eeprom_read_byte((uint8_t *)(EEPROM_MACRO + (MACRO_SIZE_MAX * (_currentMacroIndex-CUSTOM_MACRO_NUM)) + macroCounter++));
            }
            gDownDelay = 0;
        }else{
            gKeyindex = pgm_read_byte((uint8_t*)CUSTOM_MACRO_ADDRESS + (CUSTOM_MACRO_SIZE_MAX * _currentMacroIndex) + macroCounter++);
            gDownDelay = pgm_read_byte((uint8_t*)CUSTOM_MACRO_ADDRESS + (CUSTOM_MACRO_SIZE_MAX * _currentMacroIndex) + macroCounter++);
        }
        
        // 커스텀 매크로의 칸 이어 쓰기(2.0.0). 키 자리에 QUICK_MACRO_NEXT 가 있으면 이 칸은 여기서 끝난다.
        // 다음 칸의 첫 쌍이 QUICK_MACRO_HEAD_CONTINUE 이면 그 다음 쌍부터 이어서 읽는다.
        // 누름과 뗌은 매크로 버퍼가 나온 순서로 정하므로 앞 칸에서 누른 키를 다음 칸에서 뗄 수 있다.
        if(gKeyindex == QUICK_MACRO_NEXT && _currentMacroIndex < CUSTOM_MACRO_NUM){
            if(_currentMacroIndex + 1 < CUSTOM_MACRO_NUM
                    && pgm_read_byte((uint8_t*)CUSTOM_MACRO_ADDRESS + (CUSTOM_MACRO_SIZE_MAX * (_currentMacroIndex + 1))) == QUICK_MACRO_HEAD_CONTINUE){
                ++_currentMacroIndex;
                macroCounter = 2;
                continue;
            }
            gKeyindex = 0;  // 이어지지 않으면 끝 표시와 같다.
        }

//        DBG1(0x74, (void *)&_currentMacroIndex, 1);
//        DBG1(0x75, (void *)&gKeyindex, 1);

        if(gKeyindex > 0 && gKeyindex < 255){

            pushMacroKeyIndex(gKeyindex);
            // 현재 사용되지 않음;
//            gIsDown = (gDownDelay>>7)&0x01;
            // delay : 100ms
            gDelay = gDownDelay & 0x7F; // 10 == 1 secound
            if(gDelay > 0){
                _customMacroDelay = gDelay * COUNT_FOR_100_MS;
                break;
            }
        }else{
            closeCustomMacro();
            stopRepeat();

            break;
        }
    }
    
}

/*
 * 퀵 매크로 새 형식(2.0.0)의 재생. 형식은 quickmacro.h 에 있다.
 *
 * 매크로 버퍼는 MACRO_BUFFER_SIZE - 1 개까지만 담는다. 새 형식은 한 바이트가 누름과 뗌 두 개가 되고
 * 여러 칸으로 이어질 수 있어서 한 번에 다 넣으면 넘친다. 그래서 버퍼에 자리가 없으면 멈췄다가
 * 다음 프레임에 이어서 넣는다(_customMacroDelay 가 0 이므로 바로 다시 불린다).
 */
static void finishQuickMacro(void){
    closeCustomMacro();
    stopRepeat();
}

static void pushNextQuickMacroStep(void){
    uint8_t gSlot = _currentMacroIndex - CUSTOM_MACRO_NUM;
    uint8_t gByte;

    while(1){
        if(macroCounter >= MACRO_TOTAL_SIZE_MAX){  // 칸을 다 채운 매크로는 끝 표시가 없다.
            finishQuickMacro();
            return;
        }
        gByte = readQuickMacroByte(gSlot, macroCounter);

        if(gByte > 0 && gByte < KEY_MAX){
            // 조합 키는 한 번 넣으면 누름과 뗌이 번갈아 된다. 다른 키는 두 번 넣어 눌렀다 뗀다.
            uint8_t gCount = isModifierKeyindex(gByte) ? 1 : 2;
            if(getMacroKeyIndexRoom() < gCount){
                return;     // 버퍼가 비기를 기다린다.
            }
            pushMacroKeyIndex(gByte);
            if(gCount == 2) pushMacroKeyIndex(gByte);
            ++macroCounter;
        }else if(isQuickMacroDelayByte(gByte)){
            ++macroCounter;
            _customMacroDelay = (gByte - QUICK_MACRO_DELAY_FIRST + 1) * COUNT_FOR_HALF_SECOND;
            // 앞서 넣은 키가 모두 나간 뒤부터 잰다.
            _isWaitingForEmptyQueue = true;
            return;
        }else if(gByte == QUICK_MACRO_NEXT
                && gSlot + 1 < MACRO_NUM
                && readQuickMacroByte(gSlot + 1, 0) == QUICK_MACRO_HEAD_CONTINUE){
            ++gSlot;
            ++_currentMacroIndex;
            macroCounter = 1;
        }else{
            // 끝 표시, 이어지지 않는 다음 칸 표시, 또는 알 수 없는 값.
            finishQuickMacro();
            return;
        }
    }
}

void enterFrameForCustomMacro(void){
    // timer는 최소한의 시간 체크용도로만 사용하고, 나머지 처리는 메인 loop에서 한다.
    if(_isActiveCustomMacro) {
        // DBG1(0x01, (uchar *)&_countForMs, 5);
        if(_isWaitingForEmptyQueue){
            if(!isEmptyMacroKeyIndex()) return;
            _isWaitingForEmptyQueue = false;
            clearCountForMs();
        }
        if(getCountForMs() >= _customMacroDelay){
            pushNextKeyIndex();
        }
    }
}

// 매크로 실행 중에는 다른 리포트를 하지 않도록 막는다.
bool isActiveCustomMacro(void){
    return _isActiveCustomMacro;
}

