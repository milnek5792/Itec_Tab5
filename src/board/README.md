# Board bring-up — M5Stack Tab5

Display and touch are provided by **M5Unified / M5GFX** (see `src/ui/ui_board.cpp`),
matching Rotenso_Windmi’s Tab5 path — **not** Waveshare ESP32-S3 RGB LCD 7B drivers.

| Item | Value |
|------|--------|
| MCU | ESP32-P4 (+ ESP32-C6 Wi-Fi via SDIO) |
| Panel | 1280×720 |
| Touch | via `M5.Touch` |
| RS485 | onboard SIT3088 — TX G20, RX G21, DIR/DE-RE G34 (`include/rs485_sniff.h`) |

Do not reintroduce Waveshare `rgb_lcd_port` / GT911 / CH32V003 IO-extension sources here.
