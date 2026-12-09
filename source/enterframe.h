#ifndef ENTERFRAME_H
#define ENTERFRAME_H

#include <stdint.h>

/*
 * 키를 누르고 있는 시간을 재는 단위(틱).
 *
 * 예전에는 메인 루프를 돈 횟수로 셌다. 루프 한 번에 걸리는 시간이 기판마다 달라서
 * (스플릿은 반대쪽 절반을 I2C 로 읽느라 약 2.4배) 퀵 스왑 5초가 12초가 됐다.
 *
 * USB : timer0 을 F_CPU/1024 로 돌리고, 프레임 사이에 흐른 카운트를 틱으로 쓴다.
 *       인터럽트는 쓰지 않는다. (12MHz 에서 1ms 는 약 11.7틱)
 * PS/2: timer0 을 클럭 생성에 쓰므로 예전처럼 프레임당 1틱으로 센다.
 */
#define FRAME_TICKS_PER_SEC     (F_CPU / 1024)
#define MS_TO_FRAME_TICKS(ms)   ((uint16_t)(((uint32_t)(ms) * FRAME_TICKS_PER_SEC) / 1000))

void enterFrame(void);

// 직전 프레임부터 지금까지 흐른 틱 수.
uint8_t getFrameTicks(void);
void setFrameTicks(uint8_t xTicks);

#endif
