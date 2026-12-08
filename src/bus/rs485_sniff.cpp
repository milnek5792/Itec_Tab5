#include "rs485_sniff.h"

#include "net_mqtt.h"

#include <Arduino.h>
#include <string.h>

namespace {

HardwareSerial& Bus = Serial1;
char s_lastHex[512] = "-";
uint32_t s_frames = 0;
uint8_t s_rx[256];
size_t s_rxLen = 0;
uint32_t s_lastByteMs = 0;

// Beacon frames for TEST mode (loopback / MQTT smoke) — Thermia-shaped hex.
const uint8_t kBeacon0[] = {0x0F, 0x03, 0x07, 0x08, 0x00, 0x06, 0x44, 0x50};
const uint8_t kBeacon1[] = {0x06, 0x03, 0x00, 0x00, 0x00, 0x01, 0x85, 0xBD};
const uint8_t kBeacon2[] = {0x0F, 0x17, 0x07, 0x08, 0x00, 0x06, 0x00, 0x00,
                            0x00, 0x00, 0x00, 0xA1, 0x4F};
const uint8_t* const kBeacons[] = {kBeacon0, kBeacon1, kBeacon2};
const size_t kBeaconLens[] = {sizeof(kBeacon0), sizeof(kBeacon1), sizeof(kBeacon2)};
uint8_t s_beaconIdx = 0;
uint32_t s_lastBeaconMs = 0;

uint16_t modbusCrc(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; ++i) {
    crc ^= data[i];
    for (int b = 0; b < 8; ++b) {
      if (crc & 1) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}

void toHex(const uint8_t* data, size_t len, char* out, size_t outCap) {
  size_t o = 0;
  for (size_t i = 0; i < len && o + 2 < outCap; ++i) {
    static const char* hex = "0123456789abcdef";
    out[o++] = hex[(data[i] >> 4) & 0xF];
    out[o++] = hex[data[i] & 0xF];
  }
  out[o] = '\0';
}

void publishFrame(const uint8_t* data, size_t len) {
  toHex(data, len, s_lastHex, sizeof(s_lastHex));
  s_frames++;
  netMqttPublishSniffHex(s_lastHex, strlen(s_lastHex), millis());
}

void tryEmitComplete() {
  // Minimal RTU: need at least addr+fc+crc (4). Inter-frame gap ~3.5 chars @9600 ≈ 4 ms;
  // use 5 ms quiet.
  if (s_rxLen < 4) {
    return;
  }
  if (millis() - s_lastByteMs < 5) {
    return;
  }
  const size_t len = s_rxLen;
  if (len >= 4) {
    uint16_t got = (uint16_t)s_rx[len - 2] | ((uint16_t)s_rx[len - 1] << 8);
    uint16_t expect = modbusCrc(s_rx, len - 2);
    if (got == expect) {
      publishFrame(s_rx, len);
    } else {
      // Still publish for offline decode; mark in Serial only.
      Serial.printf("[RS485] CRC fail len=%u\n", (unsigned)len);
      publishFrame(s_rx, len);
    }
  }
  s_rxLen = 0;
}

void tickSniff() {
  while (Bus.available()) {
    int c = Bus.read();
    if (c < 0) {
      break;
    }
    if (s_rxLen < sizeof(s_rx)) {
      s_rx[s_rxLen++] = (uint8_t)c;
    } else {
      s_rxLen = 0;
    }
    s_lastByteMs = millis();
  }
  if (s_rxLen > 0) {
    tryEmitComplete();
  }
}

void tickTestBeacon() {
  if (millis() - s_lastBeaconMs < 1000) {
    return;
  }
  s_lastBeaconMs = millis();
  const uint8_t* fr = kBeacons[s_beaconIdx];
  const size_t n = kBeaconLens[s_beaconIdx];
  s_beaconIdx = (uint8_t)((s_beaconIdx + 1) % 3);
  // TEST: no RS485 TX — MQTT-only beacon (safe on live pump).
  publishFrame(fr, n);
}

}  // namespace

void rs485Init(void) {
  // Thermia accessory bus: 9600 8E1 — Tab5 SIT3088 (Windmi pinout)
  pinMode(RS485_DIR_PIN, OUTPUT);
  digitalWrite(RS485_DIR_PIN, LOW);  // receive / passive sniff
  Bus.begin(9600, SERIAL_8E1, RS485_RX_PIN, RS485_TX_PIN);
  Serial.printf(
      "[RS485] Serial1 9600 8E1 RX=%d TX=%d DIR=%d (passive sniff; TEST=no TX)\n",
      RS485_RX_PIN, RS485_TX_PIN, RS485_DIR_PIN);
}

void rs485Tick(void) {
  if (netMqttGetMode() == RS485_MODE_SNIFF) {
    tickSniff();
  } else {
    tickTestBeacon();
  }
}

const char* rs485LastFrameHex(void) {
  return s_lastHex;
}

uint32_t rs485FrameCount(void) {
  return s_frames;
}
