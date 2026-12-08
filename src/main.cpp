/*
 * Itec_Tab5 — Waveshare ESP32-S3-Touch-LCD-7B
 * Phase A: RS485 9600 8E1 sniff → MQTT thermia/rs485/* + WiFi/MQTT NVS settings UI
 *
 * Official Thermia Online GW: sniff confirm code once, then disconnect.
 * Tab5 will be the sole 0x0F responder (later phases).
 */

#include <Arduino.h>

#include "app_version.h"
#include "attenuation.h"
#include "confirm_code_nvs.h"
#include "dhw_control.h"
#include "meter_uart2.h"
#include "net_mqtt.h"
#include "net_wifi.h"
#include "room_i2c_sensor.h"
#include "rs485_sniff.h"
#include "storage_nvs.h"
#include "thermia_gw_0f.h"
#include "ui_board.h"
#include "whitelist_writes.h"

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0 < 3000)) {
    delay(10);
  }

  Serial.println();
  Serial.printf("=== Itec Tab5 FW %s ===\n", APP_FW_VERSION);
  Serial.println(" Thermia / iTec Total Compact 12 — Phase A scaffold");
  Serial.println(" RS485 sniff 9600 8E1 → MQTT thermia/rs485/*");
  Serial.println(" Official Online GW: one-shot confirm sniff, then disconnect");
  Serial.println("==============================================\n");

  storageInit();
  confirmCodeInit();
  whitelistInit();
  attenuationInit();
  dhwInit();
  meterInit();
  roomSensorInit();
  thermiaGwInit();

  rs485Init();
  netWifiInit();
  netMqttInit();

  if (!uiBoardInit()) {
    Serial.println(F("[BOOT] UI init failed — continuing headless sniff/MQTT"));
  }
}

void loop() {
  netWifiTick();
  netMqttTick();
  rs485Tick();

  // Later-phase stubs (no-op for now)
  thermiaGwTick();
  attenuationTick();
  dhwTick();
  meterTick();
  roomSensorTick();

  uiBoardTick();
  delay(1);
}
