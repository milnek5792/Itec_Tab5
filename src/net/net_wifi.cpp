#include "net_wifi.h"

#include "storage_nvs.h"

#include <Arduino.h>
#include <WiFi.h>
#include <string.h>

namespace {

char s_ssid[33] = "";
char s_pass[65] = "";
char s_status[48] = "init";
uint32_t s_lastAttemptMs = 0;
bool s_wantConnect = false;

void loadCreds() {
  storageLoadWifiCredentials(s_ssid, sizeof(s_ssid), s_pass, sizeof(s_pass));
}

}  // namespace

void netWifiInit(void) {
  loadCreds();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  s_wantConnect = storageLoadWifiEnabled() && s_ssid[0] != '\0';
  if (s_wantConnect) {
    netWifiConnect();
  } else {
    strncpy(s_status, "disabled/no-ssid", sizeof(s_status) - 1);
  }
}

void netWifiConnect(void) {
  loadCreds();
  if (s_ssid[0] == '\0') {
    strncpy(s_status, "no-ssid", sizeof(s_status) - 1);
    return;
  }
  s_wantConnect = true;
  s_lastAttemptMs = millis();
  WiFi.disconnect(false, false);
  WiFi.begin(s_ssid, s_pass);
  strncpy(s_status, "connecting", sizeof(s_status) - 1);
  Serial.printf("[WIFI] begin SSID=%s\n", s_ssid);
}

void netWifiTick(void) {
  if (!s_wantConnect) {
    return;
  }
  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) {
    strncpy(s_status, "online", sizeof(s_status) - 1);
    return;
  }
  if (st == WL_IDLE_STATUS || st == WL_DISCONNECTED || st == WL_CONNECTION_LOST ||
      st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL) {
    strncpy(s_status, "retry", sizeof(s_status) - 1);
    if (millis() - s_lastAttemptMs > 8000) {
      netWifiConnect();
    }
  }
}

bool netWifiIsConnected(void) {
  return WiFi.status() == WL_CONNECTED;
}

void netWifiSetCredentials(const char* ssid, const char* pass) {
  strncpy(s_ssid, ssid ? ssid : "", sizeof(s_ssid) - 1);
  s_ssid[sizeof(s_ssid) - 1] = '\0';
  strncpy(s_pass, pass ? pass : "", sizeof(s_pass) - 1);
  s_pass[sizeof(s_pass) - 1] = '\0';
  storageSaveWifiCredentials(s_ssid, s_pass);
}

bool netWifiCopyCredentials(char* ssid, size_t ssidLen, char* pass, size_t passLen) {
  if (!ssid || ssidLen == 0 || !pass || passLen == 0) {
    return false;
  }
  strncpy(ssid, s_ssid, ssidLen - 1);
  ssid[ssidLen - 1] = '\0';
  strncpy(pass, s_pass, passLen - 1);
  pass[passLen - 1] = '\0';
  return s_ssid[0] != '\0';
}

const char* netWifiStatus(void) {
  return s_status;
}

const char* netWifiSsid(void) {
  return s_ssid;
}

const char* netWifiIp(void) {
  static char ip[20];
  if (!netWifiIsConnected()) {
    return "-";
  }
  IPAddress a = WiFi.localIP();
  snprintf(ip, sizeof(ip), "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
  return ip;
}
