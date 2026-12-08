#ifndef ROOM_I2C_SENSOR_H
#define ROOM_I2C_SENSOR_H

#include <stdbool.h>

/** Stub — Phase E: optional I2C room thermometer (IRoomSensor). */
#ifdef __cplusplus
extern "C" {
#endif

void roomSensorInit(void);
void roomSensorTick(void);
bool roomSensorIsEnabled(void);
bool roomSensorReadC(float* outC);

#ifdef __cplusplus
}
#endif

#endif
