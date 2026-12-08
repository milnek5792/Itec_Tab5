#include "net_mqtt.h"

#include "net_wifi.h"
#include "storage_nvs.h"

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <string.h>

#if __has_include("mqtt_config.h")
#include "mqtt_config.h"
#else
#include "mqtt_config.example.h"
#endif

namespace {

WiFiClient s_plain;
WiFiClientSecure s_secure;
PubSubClient s_mqtt;
bool s_useTls = true;
char s_host[96] = "";
uint16_t s_port = 8883;
char s_user[48] = "";
char s_pass[64] = "";
char s_clientId[48] = "";
char s_status[48] = "init";
char s_hostPort[112] = "";
uint32_t s_pubs = 0;
uint32_t s_lastAttemptMs = 0;
Rs485Mode s_mode = RS485_MODE_TEST;

void rebuildHostPort() {
  snprintf(s_hostPort, sizeof(s_hostPort), "%s:%u%s", s_host, (unsigned)s_port,
           s_useTls ? " (TLS)" : "");
}

void loadFromNvs() {
  storageLoadMqttHost(s_host, sizeof(s_host));
  s_port = storageLoadMqttPort();
  storageLoadMqttUser(s_user, sizeof(s_user));
  storageLoadMqttPass(s_pass, sizeof(s_pass));
  s_useTls = storageLoadMqttTls();
  rebuildHostPort();

  uint8_t mac[6] = {};
  WiFi.macAddress(mac);
  snprintf(s_clientId, sizeof(s_clientId), "%s-%02X%02X%02X", MQTT_CLIENT_ID_PREFIX, mac[3],
           mac[4], mac[5]);
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  if (!topic) {
    return;
  }
  char buf[32];
  size_t n = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
  memcpy(buf, payload, n);
  buf[n] = '\0';
  if (strcmp(topic, MQTT_TOPIC_RS485_CMD_MODE) == 0) {
    if (strcasecmp(buf, "SNIFF") == 0) {
      netMqttSetMode(RS485_MODE_SNIFF);
    } else if (strcasecmp(buf, "TEST") == 0) {
      netMqttSetMode(RS485_MODE_TEST);
    }
  }
}

void bindClient() {
  if (s_useTls) {
#if MQTT_TLS_INSECURE
    s_secure.setInsecure();
#endif
    s_mqtt.setClient(s_secure);
  } else {
    s_mqtt.setClient(s_plain);
  }
  s_mqtt.setServer(s_host, s_port);
  s_mqtt.setCallback(onMessage);
  s_mqtt.setBufferSize(1024);
  s_mqtt.setKeepAlive(30);
  s_mqtt.setSocketTimeout(20);
}

bool tryConnect() {
  if (!netWifiIsConnected() || s_host[0] == '\0') {
    strncpy(s_status, "wait-wifi", sizeof(s_status) - 1);
    return false;
  }
  bindClient();
  bool ok = false;
  if (s_user[0] != '\0') {
    ok = s_mqtt.connect(s_clientId, s_user, s_pass, MQTT_TOPIC_RS485_AVAILABILITY, 0, true,
                        "offline");
  } else {
    ok = s_mqtt.connect(s_clientId, MQTT_TOPIC_RS485_AVAILABILITY, 0, true, "offline");
  }
  if (!ok) {
    snprintf(s_status, sizeof(s_status), "fail rc=%d", s_mqtt.state());
    Serial.printf("[MQTT] connect fail rc=%d host=%s\n", s_mqtt.state(), s_hostPort);
    return false;
  }
  s_mqtt.publish(MQTT_TOPIC_RS485_AVAILABILITY, "online", true);
  s_mqtt.subscribe(MQTT_TOPIC_RS485_CMD_MODE);
  netMqttPublishMode();
  strncpy(s_status, "online", sizeof(s_status) - 1);
  Serial.printf("[MQTT] connected %s as %s\n", s_hostPort, s_clientId);
  return true;
}

}  // namespace

void netMqttInit(void) {
  loadFromNvs();
  bindClient();
}

void netMqttReconnectFromNvs(void) {
  if (s_mqtt.connected()) {
    s_mqtt.disconnect();
  }
  loadFromNvs();
  s_lastAttemptMs = 0;
  tryConnect();
}

void netMqttTick(void) {
  if (!netWifiIsConnected()) {
    strncpy(s_status, "wait-wifi", sizeof(s_status) - 1);
    return;
  }
  if (s_mqtt.connected()) {
    s_mqtt.loop();
    strncpy(s_status, "online", sizeof(s_status) - 1);
    return;
  }
  if (millis() - s_lastAttemptMs < 4000) {
    return;
  }
  s_lastAttemptMs = millis();
  tryConnect();
}

bool netMqttIsConnected(void) {
  return s_mqtt.connected();
}

const char* netMqttStatus(void) {
  return s_status;
}

const char* netMqttHostPort(void) {
  return s_hostPort;
}

uint32_t netMqttPublishCount(void) {
  return s_pubs;
}

Rs485Mode netMqttGetMode(void) {
  return s_mode;
}

void netMqttSetMode(Rs485Mode mode) {
  s_mode = mode;
  netMqttPublishMode();
  Serial.printf("[MQTT] mode=%s\n", mode == RS485_MODE_SNIFF ? "SNIFF" : "TEST");
}

void netMqttPublishMode(void) {
  if (!s_mqtt.connected()) {
    return;
  }
  const char* m = (s_mode == RS485_MODE_SNIFF) ? "SNIFF" : "TEST";
  if (s_mqtt.publish(MQTT_TOPIC_RS485_MODE, m, true)) {
    s_pubs++;
  }
}

bool netMqttPublishSniffHex(const char* hexLower, size_t hexLen, uint32_t frameMs) {
  if (!s_mqtt.connected() || !hexLower || hexLen == 0) {
    return false;
  }
  bool ok = s_mqtt.publish(MQTT_TOPIC_RS485_SNIFF, hexLower, false);
  if (ok) {
    s_pubs++;
    char meta[96];
    snprintf(meta, sizeof(meta), "{\"len\":%u,\"ts\":%lu}", (unsigned)(hexLen / 2),
             (unsigned long)frameMs);
    if (s_mqtt.publish(MQTT_TOPIC_RS485_SNIFF_META, meta, false)) {
      s_pubs++;
    }
  }
  return ok;
}
