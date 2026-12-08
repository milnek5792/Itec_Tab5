#ifndef NET_WIFI_H
#define NET_WIFI_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void netWifiInit(void);
void netWifiTick(void);
void netWifiConnect(void);
bool netWifiIsConnected(void);
void netWifiSetCredentials(const char* ssid, const char* pass);
bool netWifiCopyCredentials(char* ssid, size_t ssidLen, char* pass, size_t passLen);
const char* netWifiStatus(void);
const char* netWifiSsid(void);
const char* netWifiIp(void);

#ifdef __cplusplus
}
#endif

#endif
