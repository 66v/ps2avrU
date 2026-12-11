#ifndef DEVICEID_H
#define DEVICEID_H

/*
 * 키보드 고유 ID (펌웨어 2.0.0 부터)
 *
 * 키보드마다 8바이트 무작위 값을 EEPROM_DEVICE_ID(1000번지)에 한 번 만들어 두고,
 * USB 시리얼 번호 문자열(16자리 16진수)로 내보낸다. 설정 프로그램은 이 값으로
 * 같은 기종의 키보드를 서로 구분하고, 키보드마다 붙인 이름을 PC 에 저장한다.
 *
 * - 처음 켤 때 EEPROM 의 그 자리가 비어 있으면(8바이트가 모두 0xFF 이거나 모두 0x00)
 *   새 값을 만들어 쓴다. 이미 있으면 그대로 쓴다.
 * - 펌웨어를 올려도 EEPROM 은 바뀌지 않으므로 ID 는 유지된다. 부트로더의
 *   "EEPROM 전체 지우기"를 하면 지워지고, 다음에 켤 때 새 값이 생긴다.
 * - ATmega32 에는 난수 발생기가 없다. 그래서 USB 요청이 올 때마다 돌고 있는 타이머
 *   값을 섞어 둔다. 호스트가 키보드를 알아채고 요청을 보내는 시점은 키보드의 시계와
 *   상관이 없어서, 그때의 타이머 값은 키보드마다, 켤 때마다 다르다. 보안용 난수는
 *   아니지만 키보드 몇 대를 구분하기에는 충분하다.
 */

#include "usbdrv/usbdrv.h"

#define DEVICE_ID_SIZE  8

// USB 요청을 받을 때마다 부른다. 그 순간의 타이머 값을 섞는다.
void stirDeviceId(void);

// 시리얼 번호 문자열 디스크립터를 준비해 usbMsgPtr 에 두고 길이를 돌려준다.
// 처음 부를 때 EEPROM 을 읽고, 비어 있으면 새 ID 를 만들어 저장한다.
usbMsgLen_t deviceIdSerialDescriptor(void);

#endif
