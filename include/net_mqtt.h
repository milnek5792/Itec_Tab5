#ifndef NET_MQTT_H
#define NET_MQTT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  RS485_MODE_TEST = 0,
  RS485_MODE_SNIFF = 1,
} Rs485Mode;

void netMqttInit(void);
void netMqttTick(void);
bool netMqttIsConnected(void);
void netMqttReconnectFromNvs(void);
const char* netMqttStatus(void);
const char* netMqttHostPort(void);
uint32_t netMqttPublishCount(void);

Rs485Mode netMqttGetMode(void);
void netMqttSetMode(Rs485Mode mode);
void netMqttPublishMode(void);
bool netMqttPublishSniffHex(const char* hexLower, size_t hexLen, uint32_t frameMs);

#ifdef __cplusplus
}
#endif

#endif
