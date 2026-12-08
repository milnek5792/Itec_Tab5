#ifndef STORAGE_NVS_H
#define STORAGE_NVS_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** NVS namespace: trs485 (matches existing sniff FW docs). */
void storageInit(void);

bool storageLoadWifiEnabled(void);
void storageSaveWifiEnabled(bool on);
bool storageLoadWifiCredentials(char* ssid, size_t ssidLen, char* pass, size_t passLen);
void storageSaveWifiCredentials(const char* ssid, const char* pass);

bool storageLoadMqttHost(char* host, size_t hostLen);
uint16_t storageLoadMqttPort(void);
bool storageLoadMqttUser(char* user, size_t userLen);
bool storageLoadMqttPass(char* pass, size_t passLen);
bool storageLoadMqttTls(void);
void storageSaveMqtt(const char* host, uint16_t port, const char* user, const char* pass,
                     bool tls);

#ifdef __cplusplus
}
#endif

#endif
