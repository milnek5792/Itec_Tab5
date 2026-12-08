#include "storage_nvs.h"

#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

#if __has_include("wifi_config.h")
#include "wifi_config.h"
#else
#include "wifi_config.example.h"
#endif

#if __has_include("mqtt_config.h")
#include "mqtt_config.h"
#else
#include "mqtt_config.example.h"
#endif

namespace {

Preferences s_prefs;
bool s_open = false;

constexpr const char* kNs = "trs485";
constexpr const char* kWifiEn = "wifi_en";
constexpr const char* kWifiSsid = "wifi_ssid";
constexpr const char* kWifiPass = "wifi_pass";
constexpr const char* kMqttHost = "mqtt_host";
constexpr const char* kMqttPort = "mqtt_port";
constexpr const char* kMqttUser = "mqtt_user";
constexpr const char* kMqttPass = "mqtt_pass";
constexpr const char* kMqttTls = "mqtt_tls";

bool openNs(bool rw) {
  // Preferences cannot upgrade RO→RW in place; reopen when mode changes.
  static bool s_rw = false;
  if (s_open && s_rw == rw) {
    return true;
  }
  if (s_open) {
    s_prefs.end();
    s_open = false;
  }
  s_open = s_prefs.begin(kNs, !rw);
  s_rw = rw;
  return s_open;
}

void seedIfEmpty() {
  if (!openNs(true)) {
    return;
  }
  if (!s_prefs.isKey(kWifiSsid)) {
    s_prefs.putBool(kWifiEn, true);
    s_prefs.putString(kWifiSsid, WIFI_SSID);
    s_prefs.putString(kWifiPass, WIFI_PASSWORD);
  }
  if (!s_prefs.isKey(kMqttHost)) {
    s_prefs.putString(kMqttHost, MQTT_HOST);
    s_prefs.putUShort(kMqttPort, (uint16_t)MQTT_PORT);
    s_prefs.putString(kMqttUser, MQTT_USER);
    s_prefs.putString(kMqttPass, MQTT_PASSWORD);
    s_prefs.putBool(kMqttTls, MQTT_PORT == 8883);
  }
}

}  // namespace

void storageInit(void) {
  seedIfEmpty();
}

bool storageLoadWifiEnabled(void) {
  if (!openNs(false)) {
    return true;
  }
  return s_prefs.getBool(kWifiEn, true);
}

void storageSaveWifiEnabled(bool on) {
  if (!openNs(true)) {
    return;
  }
  s_prefs.putBool(kWifiEn, on);
}

bool storageLoadWifiCredentials(char* ssid, size_t ssidLen, char* pass, size_t passLen) {
  if (!ssid || ssidLen == 0 || !pass || passLen == 0) {
    return false;
  }
  ssid[0] = '\0';
  pass[0] = '\0';
  if (!openNs(false)) {
    return false;
  }
  String s = s_prefs.getString(kWifiSsid, "");
  String p = s_prefs.getString(kWifiPass, "");
  strncpy(ssid, s.c_str(), ssidLen - 1);
  ssid[ssidLen - 1] = '\0';
  strncpy(pass, p.c_str(), passLen - 1);
  pass[passLen - 1] = '\0';
  return ssid[0] != '\0';
}

void storageSaveWifiCredentials(const char* ssid, const char* pass) {
  if (!openNs(true)) {
    return;
  }
  s_prefs.putString(kWifiSsid, ssid ? ssid : "");
  s_prefs.putString(kWifiPass, pass ? pass : "");
  s_prefs.putBool(kWifiEn, true);
}

bool storageLoadMqttHost(char* host, size_t hostLen) {
  if (!host || hostLen == 0) {
    return false;
  }
  host[0] = '\0';
  if (!openNs(false)) {
    return false;
  }
  String h = s_prefs.getString(kMqttHost, MQTT_HOST);
  strncpy(host, h.c_str(), hostLen - 1);
  host[hostLen - 1] = '\0';
  return host[0] != '\0';
}

uint16_t storageLoadMqttPort(void) {
  if (!openNs(false)) {
    return (uint16_t)MQTT_PORT;
  }
  return s_prefs.getUShort(kMqttPort, (uint16_t)MQTT_PORT);
}

bool storageLoadMqttUser(char* user, size_t userLen) {
  if (!user || userLen == 0) {
    return false;
  }
  user[0] = '\0';
  if (!openNs(false)) {
    return false;
  }
  String u = s_prefs.getString(kMqttUser, MQTT_USER);
  strncpy(user, u.c_str(), userLen - 1);
  user[userLen - 1] = '\0';
  return true;
}

bool storageLoadMqttPass(char* pass, size_t passLen) {
  if (!pass || passLen == 0) {
    return false;
  }
  pass[0] = '\0';
  if (!openNs(false)) {
    return false;
  }
  String p = s_prefs.getString(kMqttPass, "");
  strncpy(pass, p.c_str(), passLen - 1);
  pass[passLen - 1] = '\0';
  return true;
}

bool storageLoadMqttTls(void) {
  if (!openNs(false)) {
    return true;
  }
  return s_prefs.getBool(kMqttTls, true);
}

void storageSaveMqtt(const char* host, uint16_t port, const char* user, const char* pass,
                     bool tls) {
  if (!openNs(true)) {
    return;
  }
  s_prefs.putString(kMqttHost, host ? host : "");
  s_prefs.putUShort(kMqttPort, port);
  s_prefs.putString(kMqttUser, user ? user : "");
  s_prefs.putString(kMqttPass, pass ? pass : "");
  s_prefs.putBool(kMqttTls, tls);
}
