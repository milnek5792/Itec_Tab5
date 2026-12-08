#ifndef METER_UART2_H
#define METER_UART2_H

/** Stub — Phase G: IMeterDriver + UART2 energy meter (not PZEM/ESP-NOW). */
#ifdef __cplusplus
extern "C" {
#endif

void meterInit(void);
void meterTick(void);

#ifdef __cplusplus
}
#endif

#endif
