// board_tab5.h — M5Stack Tab5 panel constants (ESP32-P4, 1280×720)
#ifndef BOARD_TAB5_H
#define BOARD_TAB5_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Native panel (M5Unified / MIPI-DSI) */
#define BOARD_PANEL_W 1280
#define BOARD_PANEL_H 720

/** EEZ / UI design canvas (1:1 on Tab5) */
#define BOARD_DESIGN_W 1280
#define BOARD_DESIGN_H 720

/** LVGL transform scale: 256 = 100 % */
#define BOARD_SCALE_X ((int32_t)256)
#define BOARD_SCALE_Y ((int32_t)256)

#ifdef __cplusplus
}
#endif

#endif
