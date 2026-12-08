#include "ui_diag.h"

#include "net_mqtt.h"
#include "net_wifi.h"
#include "rs485_sniff.h"
#include "storage_nvs.h"

#include <Arduino.h>
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

lv_obj_t* s_scrDiag = nullptr;
lv_obj_t* s_scrSet = nullptr;
lv_obj_t* s_lblWifi = nullptr;
lv_obj_t* s_lblMqtt = nullptr;
lv_obj_t* s_lblMode = nullptr;
lv_obj_t* s_lblFrame = nullptr;
lv_obj_t* s_lblUp = nullptr;

lv_obj_t* s_taSsid = nullptr;
lv_obj_t* s_taWpass = nullptr;
lv_obj_t* s_taHost = nullptr;
lv_obj_t* s_taPort = nullptr;
lv_obj_t* s_taUser = nullptr;
lv_obj_t* s_taMpass = nullptr;
lv_obj_t* s_swTls = nullptr;
lv_obj_t* s_kb = nullptr;

uint32_t s_lastUiMs = 0;

constexpr uint32_t kBg = 0x101418u;
constexpr uint32_t kPanel = 0x1A222Cu;
constexpr uint32_t kText = 0xE8EEF7u;
constexpr uint32_t kMuted = 0x8A96A8u;
constexpr uint32_t kAccent = 0x2A9D8Fu;
constexpr uint32_t kBtn = 0x3A4A5Cu;

lv_obj_t* makeLabel(lv_obj_t* parent, int x, int y, const char* text, uint32_t color,
                    const lv_font_t* font) {
  lv_obj_t* o = lv_label_create(parent);
  lv_obj_set_pos(o, x, y);
  lv_label_set_text(o, text);
  lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_text_font(o, font, 0);
  return o;
}

lv_obj_t* makeBtn(lv_obj_t* parent, int x, int y, int w, int h, const char* text,
                  lv_event_cb_t cb, uint32_t bg) {
  lv_obj_t* b = lv_button_create(parent);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, lv_color_hex(bg), 0);
  lv_obj_set_style_radius(b, 8, 0);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_16, 0);
  lv_obj_center(l);
  return b;
}

void styleTa(lv_obj_t* ta) {
  lv_obj_set_style_bg_color(ta, lv_color_hex(kPanel), 0);
  lv_obj_set_style_border_color(ta, lv_color_hex(0x2C3642), 0);
  lv_obj_set_style_border_width(ta, 1, 0);
  lv_obj_set_style_radius(ta, 6, 0);
  lv_obj_set_style_text_color(ta, lv_color_hex(kText), 0);
  lv_obj_set_style_text_font(ta, &lv_font_montserrat_16, 0);
  lv_obj_set_style_pad_left(ta, 8, 0);
  lv_obj_set_style_pad_right(ta, 8, 0);
}

void onMode(lv_event_t* e) {
  (void)e;
  Rs485Mode m = netMqttGetMode();
  netMqttSetMode(m == RS485_MODE_SNIFF ? RS485_MODE_TEST : RS485_MODE_SNIFF);
}

void onOpenSettings(lv_event_t* e) {
  (void)e;
  uiDiagShowSettings();
}

void onBack(lv_event_t* e) {
  (void)e;
  uiDiagShow();
}

void onFieldFocus(lv_event_t* e) {
  lv_obj_t* kb = static_cast<lv_obj_t*>(lv_event_get_user_data(e));
  lv_obj_t* ta = static_cast<lv_obj_t*>(lv_event_get_target(e));
  if (!kb || !ta) {
    return;
  }
  lv_keyboard_set_textarea(kb, ta);
  if (ta == s_taPort) {
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
  } else if (ta == s_taWpass || ta == s_taMpass) {
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
  } else {
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
  }
}

void onSaveConnect(lv_event_t* e) {
  (void)e;
  const char* ssid = lv_textarea_get_text(s_taSsid);
  const char* wpass = lv_textarea_get_text(s_taWpass);
  const char* host = lv_textarea_get_text(s_taHost);
  const char* portStr = lv_textarea_get_text(s_taPort);
  const char* user = lv_textarea_get_text(s_taUser);
  const char* mpass = lv_textarea_get_text(s_taMpass);
  bool tls = lv_obj_has_state(s_swTls, LV_STATE_CHECKED);

  if (!ssid || ssid[0] == '\0') {
    Serial.println(F("[UI] empty SSID"));
    return;
  }
  uint16_t port = (uint16_t)atoi(portStr ? portStr : "8883");
  if (port == 0) {
    port = 8883;
  }

  netWifiSetCredentials(ssid, wpass ? wpass : "");
  storageSaveMqtt(host ? host : "", port, user ? user : "", mpass ? mpass : "", tls);
  netWifiConnect();
  netMqttReconnectFromNvs();
  uiDiagShow();
}

void refreshDiagLabels() {
  char buf[160];
  snprintf(buf, sizeof(buf), "WiFi: %s  IP %s  SSID %s", netWifiStatus(), netWifiIp(),
           netWifiSsid());
  lv_label_set_text(s_lblWifi, buf);

  snprintf(buf, sizeof(buf), "MQTT: %s  %s  pubs=%lu", netMqttStatus(), netMqttHostPort(),
           (unsigned long)netMqttPublishCount());
  lv_label_set_text(s_lblMqtt, buf);

  snprintf(buf, sizeof(buf), "RS485: %s  frames=%lu",
           netMqttGetMode() == RS485_MODE_SNIFF ? "SNIFF" : "TEST",
           (unsigned long)rs485FrameCount());
  lv_label_set_text(s_lblMode, buf);

  snprintf(buf, sizeof(buf), "Last: %.80s", rs485LastFrameHex());
  lv_label_set_text(s_lblFrame, buf);

  snprintf(buf, sizeof(buf), "Uptime: %lu s", (unsigned long)(millis() / 1000));
  lv_label_set_text(s_lblUp, buf);
}

void createDiag() {
  s_scrDiag = lv_obj_create(nullptr);
  lv_obj_set_size(s_scrDiag, 1024, 600);
  lv_obj_set_style_bg_color(s_scrDiag, lv_color_hex(kBg), 0);
  lv_obj_remove_flag(s_scrDiag, LV_OBJ_FLAG_SCROLLABLE);

  makeLabel(s_scrDiag, 24, 16, "Itec Tab5 — Thermia RS485 sniff / MQTT", kText,
            &lv_font_montserrat_22);
  makeLabel(s_scrDiag, 24, 48, "Phase A scaffold — official Online GW: sniff confirm code once, then disconnect",
            kMuted, &lv_font_montserrat_14);

  s_lblWifi = makeLabel(s_scrDiag, 24, 100, "WiFi: …", kText, &lv_font_montserrat_16);
  s_lblMqtt = makeLabel(s_scrDiag, 24, 132, "MQTT: …", kText, &lv_font_montserrat_16);
  s_lblMode = makeLabel(s_scrDiag, 24, 164, "RS485: …", kText, &lv_font_montserrat_16);
  s_lblFrame = makeLabel(s_scrDiag, 24, 196, "Last: …", kMuted, &lv_font_montserrat_14);
  lv_obj_set_width(s_lblFrame, 976);
  lv_label_set_long_mode(s_lblFrame, LV_LABEL_LONG_WRAP);
  s_lblUp = makeLabel(s_scrDiag, 24, 260, "Uptime: …", kMuted, &lv_font_montserrat_14);

  makeBtn(s_scrDiag, 24, 320, 280, 56, "Prepnout TEST/SNIFF", onMode, kAccent);
  makeBtn(s_scrDiag, 320, 320, 300, 56, "Nastaveni WiFi/MQTT", onOpenSettings, kBtn);
}

void createSettings() {
  s_scrSet = lv_obj_create(nullptr);
  lv_obj_set_size(s_scrSet, 1024, 600);
  lv_obj_set_style_bg_color(s_scrSet, lv_color_hex(kBg), 0);
  lv_obj_remove_flag(s_scrSet, LV_OBJ_FLAG_SCROLLABLE);

  makeLabel(s_scrSet, 24, 8, "Nastaveni WiFi / MQTT (NVS trs485)", kText,
            &lv_font_montserrat_22);
  makeBtn(s_scrSet, 820, 4, 180, 40, "Zpet", onBack, kBtn);

  makeLabel(s_scrSet, 24, 52, "WiFi SSID", kMuted, &lv_font_montserrat_14);
  s_taSsid = lv_textarea_create(s_scrSet);
  lv_obj_set_pos(s_taSsid, 24, 72);
  lv_obj_set_size(s_taSsid, 480, 40);
  lv_textarea_set_one_line(s_taSsid, true);
  lv_textarea_set_max_length(s_taSsid, 32);
  styleTa(s_taSsid);

  makeLabel(s_scrSet, 520, 52, "WiFi heslo", kMuted, &lv_font_montserrat_14);
  s_taWpass = lv_textarea_create(s_scrSet);
  lv_obj_set_pos(s_taWpass, 520, 72);
  lv_obj_set_size(s_taWpass, 480, 40);
  lv_textarea_set_one_line(s_taWpass, true);
  lv_textarea_set_max_length(s_taWpass, 64);
  lv_textarea_set_password_mode(s_taWpass, true);
  styleTa(s_taWpass);

  makeLabel(s_scrSet, 24, 120, "MQTT host", kMuted, &lv_font_montserrat_14);
  s_taHost = lv_textarea_create(s_scrSet);
  lv_obj_set_pos(s_taHost, 24, 140);
  lv_obj_set_size(s_taHost, 360, 40);
  lv_textarea_set_one_line(s_taHost, true);
  lv_textarea_set_max_length(s_taHost, 80);
  styleTa(s_taHost);

  makeLabel(s_scrSet, 400, 120, "Port", kMuted, &lv_font_montserrat_14);
  s_taPort = lv_textarea_create(s_scrSet);
  lv_obj_set_pos(s_taPort, 400, 140);
  lv_obj_set_size(s_taPort, 120, 40);
  lv_textarea_set_one_line(s_taPort, true);
  lv_textarea_set_max_length(s_taPort, 5);
  styleTa(s_taPort);

  makeLabel(s_scrSet, 540, 120, "TLS", kMuted, &lv_font_montserrat_14);
  s_swTls = lv_switch_create(s_scrSet);
  lv_obj_set_pos(s_swTls, 540, 144);

  makeLabel(s_scrSet, 640, 120, "MQTT user (thermia)", kMuted, &lv_font_montserrat_14);
  s_taUser = lv_textarea_create(s_scrSet);
  lv_obj_set_pos(s_taUser, 640, 140);
  lv_obj_set_size(s_taUser, 160, 40);
  lv_textarea_set_one_line(s_taUser, true);
  lv_textarea_set_max_length(s_taUser, 32);
  styleTa(s_taUser);

  makeLabel(s_scrSet, 820, 120, "MQTT heslo", kMuted, &lv_font_montserrat_14);
  s_taMpass = lv_textarea_create(s_scrSet);
  lv_obj_set_pos(s_taMpass, 820, 140);
  lv_obj_set_size(s_taMpass, 180, 40);
  lv_textarea_set_one_line(s_taMpass, true);
  lv_textarea_set_max_length(s_taMpass, 64);
  lv_textarea_set_password_mode(s_taMpass, true);
  styleTa(s_taMpass);

  makeBtn(s_scrSet, 24, 196, 280, 44, "Ulozit a pripojit", onSaveConnect, kAccent);

  s_kb = lv_keyboard_create(s_scrSet);
  lv_obj_set_size(s_kb, 1024, 320);
  lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_text_font(s_kb, &lv_font_montserrat_16, LV_PART_ITEMS);
  lv_keyboard_set_mode(s_kb, LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_keyboard_set_textarea(s_kb, s_taSsid);

  lv_obj_add_event_cb(s_taSsid, onFieldFocus, LV_EVENT_FOCUSED, s_kb);
  lv_obj_add_event_cb(s_taSsid, onFieldFocus, LV_EVENT_CLICKED, s_kb);
  lv_obj_add_event_cb(s_taWpass, onFieldFocus, LV_EVENT_FOCUSED, s_kb);
  lv_obj_add_event_cb(s_taWpass, onFieldFocus, LV_EVENT_CLICKED, s_kb);
  lv_obj_add_event_cb(s_taHost, onFieldFocus, LV_EVENT_FOCUSED, s_kb);
  lv_obj_add_event_cb(s_taHost, onFieldFocus, LV_EVENT_CLICKED, s_kb);
  lv_obj_add_event_cb(s_taPort, onFieldFocus, LV_EVENT_FOCUSED, s_kb);
  lv_obj_add_event_cb(s_taPort, onFieldFocus, LV_EVENT_CLICKED, s_kb);
  lv_obj_add_event_cb(s_taUser, onFieldFocus, LV_EVENT_FOCUSED, s_kb);
  lv_obj_add_event_cb(s_taUser, onFieldFocus, LV_EVENT_CLICKED, s_kb);
  lv_obj_add_event_cb(s_taMpass, onFieldFocus, LV_EVENT_FOCUSED, s_kb);
  lv_obj_add_event_cb(s_taMpass, onFieldFocus, LV_EVENT_CLICKED, s_kb);
}

void loadSettingsFields() {
  char ssid[33] = "";
  char wpass[65] = "";
  char host[96] = "";
  char user[48] = "";
  char mpass[64] = "";
  netWifiCopyCredentials(ssid, sizeof(ssid), wpass, sizeof(wpass));
  storageLoadMqttHost(host, sizeof(host));
  storageLoadMqttUser(user, sizeof(user));
  storageLoadMqttPass(mpass, sizeof(mpass));
  uint16_t port = storageLoadMqttPort();
  bool tls = storageLoadMqttTls();

  lv_textarea_set_text(s_taSsid, ssid);
  lv_textarea_set_text(s_taWpass, wpass);
  lv_textarea_set_text(s_taHost, host);
  char portBuf[8];
  snprintf(portBuf, sizeof(portBuf), "%u", (unsigned)port);
  lv_textarea_set_text(s_taPort, portBuf);
  lv_textarea_set_text(s_taUser, user);
  lv_textarea_set_text(s_taMpass, mpass);
  if (tls) {
    lv_obj_add_state(s_swTls, LV_STATE_CHECKED);
  } else {
    lv_obj_clear_state(s_swTls, LV_STATE_CHECKED);
  }
}

}  // namespace

void uiDiagCreate(void) {
  createDiag();
  createSettings();
}

void uiDiagShow(void) {
  if (s_scrDiag) {
    lv_screen_load(s_scrDiag);
    refreshDiagLabels();
  }
}

void uiDiagShowSettings(void) {
  if (s_scrSet) {
    loadSettingsFields();
    lv_screen_load(s_scrSet);
  }
}

void uiDiagTick(void) {
  if (!s_scrDiag || lv_screen_active() != s_scrDiag) {
    return;
  }
  if (millis() - s_lastUiMs < 500) {
    return;
  }
  s_lastUiMs = millis();
  refreshDiagLabels();
}
