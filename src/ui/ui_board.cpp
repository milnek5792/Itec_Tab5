#include "ui_board.h"

#include "board_7b.h"
#include "gt911.h"
#include "i2c.h"
#include "io_extension.h"
#include "rgb_lcd_port.h"
#include "touch.h"
#include "ui_diag.h"

#include <Arduino.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <lvgl.h>
#include <string.h>

namespace {

esp_lcd_panel_handle_t s_panel = nullptr;
esp_lcd_touch_handle_t s_touch = nullptr;
lv_display_t* s_disp = nullptr;
lv_indev_t* s_indev = nullptr;
void* s_fb0 = nullptr;
void* s_fb1 = nullptr;
size_t s_fbBytes = 0;
SemaphoreHandle_t s_vsyncSem = nullptr;
uint32_t s_lastTickMs = 0;
bool s_ok = false;
bool s_touchArmed = false;
int16_t s_touchLastX = 0;
int16_t s_touchLastY = 0;

bool onVsync(esp_lcd_panel_handle_t panel, const esp_lcd_rgb_panel_event_data_t* edata,
             void* user_ctx) {
  (void)panel;
  (void)edata;
  (void)user_ctx;
  BaseType_t hp = pdFALSE;
  if (s_vsyncSem) {
    xSemaphoreGiveFromISR(s_vsyncSem, &hp);
  }
  return hp == pdTRUE;
}

void dispFlush(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap) {
  (void)area;
  esp_lcd_panel_handle_t panel =
      static_cast<esp_lcd_panel_handle_t>(lv_display_get_user_data(disp));
  if (panel && lv_display_flush_is_last(disp) && pxMap) {
    esp_lcd_panel_draw_bitmap(panel, 0, 0, BOARD_PANEL_W, BOARD_PANEL_H, pxMap);
    if (s_vsyncSem) {
      xSemaphoreTake(s_vsyncSem, 0);
      xSemaphoreTake(s_vsyncSem, pdMS_TO_TICKS(100));
    }
  }
  lv_display_flush_ready(disp);
}

void touchDrain() {
  if (!s_touch) {
    return;
  }
  for (int i = 0; i < 8; ++i) {
    esp_lcd_touch_read_data(s_touch);
    uint16_t x[1], y[1], s[1];
    uint8_t n = 0;
    esp_lcd_touch_get_coordinates(s_touch, x, y, s, &n, 1);
  }
}

void touchRead(lv_indev_t* indev, lv_indev_data_t* data) {
  (void)indev;
  if (!s_touch || !s_touchArmed) {
    data->state = LV_INDEV_STATE_RELEASED;
    data->point.x = s_touchLastX;
    data->point.y = s_touchLastY;
    return;
  }
  esp_lcd_touch_read_data(s_touch);
  uint16_t x[1] = {0};
  uint16_t y[1] = {0};
  uint16_t strength[1] = {0};
  uint8_t count = 0;
  const bool pressed =
      esp_lcd_touch_get_coordinates(s_touch, x, y, strength, &count, 1) && count > 0;
  if (pressed) {
    int16_t px = (int16_t)x[0];
    int16_t py = (int16_t)y[0];
    if (px < 0) {
      px = 0;
    }
    if (py < 0) {
      py = 0;
    }
    if (px >= BOARD_PANEL_W) {
      px = BOARD_PANEL_W - 1;
    }
    if (py >= BOARD_PANEL_H) {
      py = BOARD_PANEL_H - 1;
    }
    s_touchLastX = px;
    s_touchLastY = py;
    data->state = LV_INDEV_STATE_PRESSED;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
  data->point.x = s_touchLastX;
  data->point.y = s_touchLastY;
}

}  // namespace

bool uiBoardInit(void) {
  Serial.println(F("[UI] Waveshare 7B RGB + GT911 + LVGL…"));

  DEV_I2C_Init();
  IO_EXTENSION_Init();
  IO_EXTENSION_Output(IO_EXTENSION_IO_5, 0);
  IO_EXTENSION_Output(IO_EXTENSION_IO_3, 0);
  delay(20);
  IO_EXTENSION_Output(IO_EXTENSION_IO_3, 1);
  delay(20);

  s_panel = waveshare_esp32_s3_rgb_lcd_init();
  if (!s_panel) {
    Serial.println(F("[UI] RGB LCD init FAILED"));
    return false;
  }
  waveshare_rgb_lcd_set_brightness(70);
  waveshare_get_frame_buffer(&s_fb0, &s_fb1);
  if (!s_fb0 || !s_fb1) {
    Serial.println(F("[UI] framebuffers missing"));
    return false;
  }
  s_fbBytes = (size_t)BOARD_PANEL_W * (size_t)BOARD_PANEL_H * sizeof(uint16_t);
  memset(s_fb0, 0x10, s_fbBytes);
  memset(s_fb1, 0x10, s_fbBytes);

  s_vsyncSem = xSemaphoreCreateBinary();
  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_vsync = onVsync;
  ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(s_panel, &cbs, nullptr));

  s_touch = touch_gt911_init();
  if (!s_touch) {
    Serial.println(F("[UI] GT911 init FAILED (continues without touch)"));
  } else {
    touchDrain();
  }

  lv_init();
  s_disp = lv_display_create(BOARD_PANEL_W, BOARD_PANEL_H);
  lv_display_set_default(s_disp);
  lv_display_set_user_data(s_disp, s_panel);
  lv_display_set_flush_cb(s_disp, dispFlush);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(s_disp, s_fb0, s_fb1, (uint32_t)s_fbBytes,
                         LV_DISPLAY_RENDER_MODE_FULL);

  s_indev = lv_indev_create();
  lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_display(s_indev, s_disp);
  lv_indev_set_read_cb(s_indev, touchRead);
  lv_indev_set_scroll_limit(s_indev, 25);
  lv_indev_enable(s_indev, true);

  uiDiagCreate();
  uiDiagShow();

  s_lastTickMs = millis();
  lv_obj_invalidate(lv_screen_active());
  const uint32_t warmStart = millis();
  while (millis() - warmStart < 400) {
    lv_tick_inc(5);
    lv_timer_handler();
    delay(5);
  }
  touchDrain();
  if (s_indev) {
    lv_indev_reset(s_indev, nullptr);
  }
  s_touchArmed = true;
  s_ok = true;
  Serial.printf("[UI] OK %dx%d touch=%s\n", BOARD_PANEL_W, BOARD_PANEL_H,
                s_touch ? "GT911" : "none");
  return true;
}

void uiBoardTick(void) {
  if (!s_ok) {
    return;
  }
  uint32_t now = millis();
  if (now != s_lastTickMs) {
    uint32_t dt = now - s_lastTickMs;
    lv_tick_inc(dt > 30 ? 30 : dt);
    s_lastTickMs = now;
  }
  lv_timer_handler();
  uiDiagTick();
}
