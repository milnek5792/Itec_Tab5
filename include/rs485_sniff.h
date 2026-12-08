#ifndef RS485_SNIFF_H
#define RS485_SNIFF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Waveshare 7B onboard SP3485: RX=GPIO15 TX=GPIO16, auto DE/RE. */
#ifndef RS485_RX_PIN
#define RS485_RX_PIN 15
#endif
#ifndef RS485_TX_PIN
#define RS485_TX_PIN 16
#endif

void rs485Init(void);
void rs485Tick(void);
const char* rs485LastFrameHex(void);
uint32_t rs485FrameCount(void);

#ifdef __cplusplus
}
#endif

#endif
