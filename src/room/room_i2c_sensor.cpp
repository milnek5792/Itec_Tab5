#include "room_i2c_sensor.h"

// TODO(Phase E): I2C driver + NVS enable/calibration. Connect 1012 remains setpoint.

void roomSensorInit(void) {}
void roomSensorTick(void) {}
bool roomSensorIsEnabled(void) { return false; }
bool roomSensorReadC(float* outC) {
  (void)outC;
  return false;
}
