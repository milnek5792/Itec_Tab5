// ui_board.cpp — LVGL 9 on M5Stack Tab5 via M5Unified (Windmi-aligned)
#include "ui_board.h"

#include "board_tab5.h"
#include "ui_diag.h"

#include <Arduino.h>
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <lvgl.h>

namespace {

// Partial draw buffer lines — keep INTERNAL when possible (Tab5 SDIO/Wi-Fi).
constexpr int kDrawLines = 16;

lv_display_t* s_disp = nullptr;
lv_indev_t* s_indev = nullptr;
lv_color_t* s_drawBuf = nullptr;
size_t s_drawBufBytes = 0;
uint32_t s_lastTickMs = 0;
bool s_ok = false;
int16_t s_touchLastX = 0;
int16_t s_touchLastY = 0;

void dispFlush(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap) {
  const int32_t w = area->x2 - area->x1 + 1;
  const int32_t h = area->y2 - area->y1 + 1;
  // CPU blit only — avoid display DMA competing with SDIO Wi-Fi on Tab5.
  M5.Display.pushImage(area->x1, area->y1, w, h,
                       reinterpret_cast<const uint16_t*>(pxMap));
  lv_display_flush_ready(disp);
}

void touchRead(lv_indev_t* indev, lv_indev_data_t* data) {
  (void)indev;
  M5.update();
  if (M5.Touch.getCount() > 0) {
    auto detail = M5.Touch.getDetail(0);
    if (detail.isPressed()) {
      s_touchLastX = detail.x;
      s_touchLastY = detail.y;
      data->state = LV_INDEV_STATE_PRESSED;
      data->point.x = s_touchLastX;
      data->point.y = s_touchLastY;
      return;
    }
  }
  data->state = LV_INDEV_STATE_RELEASED;
  data->point.x = s_touchLastX;
  data->point.y = s_touchLastY;
}

}  // namespace

bool uiBoardInit(void) {
  Serial.println(F("[UI] M5Stack Tab5 M5Unified + LVGL…"));

  const int horRes = M5.Display.width() > 0 ? M5.Display.width() : BOARD_PANEL_W;
  const int verRes = M5.Display.height() > 0 ? M5.Display.height() : BOARD_PANEL_H;

  s_drawBufBytes = (size_t)BOARD_PANEL_W * (size_t)kDrawLines * sizeof(lv_color_t);
  s_drawBuf = (lv_color_t*)heap_caps_malloc(
      s_drawBufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!s_drawBuf) {
    s_drawBuf = (lv_color_t*)heap_caps_malloc(
        s_drawBufBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  if (!s_drawBuf) {
    Serial.println(F("[UI] draw buffer ALLOC FAIL"));
    return false;
  }

  M5.Display.setBrightness(180);

  lv_init();
  s_disp = lv_display_create(horRes, verRes);
  lv_display_set_default(s_disp);
  lv_display_set_flush_cb(s_disp, dispFlush);
  lv_display_set_buffers(s_disp, s_drawBuf, nullptr, (uint32_t)s_drawBufBytes,
                         LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);

  s_indev = lv_indev_create();
  lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_display(s_indev, s_disp);
  lv_indev_set_read_cb(s_indev, touchRead);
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

  s_ok = true;
  Serial.printf("[UI] OK %dx%d touch=%s\n", horRes, verRes,
                M5.Touch.isEnabled() ? "M5.Touch" : "none");
  return true;
}

void uiBoardTick(void) {
  if (!s_ok) {
    return;
  }
  M5.update();
  uint32_t now = millis();
  if (now != s_lastTickMs) {
    uint32_t dt = now - s_lastTickMs;
    lv_tick_inc(dt > 30 ? 30 : dt);
    s_lastTickMs = now;
  }
  lv_timer_handler();
  uiDiagTick();
}
