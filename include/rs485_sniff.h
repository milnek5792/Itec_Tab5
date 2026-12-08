#ifndef RS485_SNIFF_H
#define RS485_SNIFF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * M5Stack Tab5 onboard RS485 (SIT3088), same pins as Rotenso_Windmi:
 * TX=G20, RX=G21, DIR/DE-RE=G34. Passive sniff keeps DIR low (receive).
 */
#ifndef RS485_TX_PIN
#define RS485_TX_PIN 20
#endif
#ifndef RS485_RX_PIN
#define RS485_RX_PIN 21
#endif
#ifndef RS485_DIR_PIN
#define RS485_DIR_PIN 34
#endif

void rs485Init(void);
void rs485Tick(void);
const char* rs485LastFrameHex(void);
uint32_t rs485FrameCount(void);

#ifdef __cplusplus
}
#endif

#endif
