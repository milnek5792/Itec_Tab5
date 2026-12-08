# Itec_Tab5

Ovládání / sniff **Thermia / IVAR iTec Total Compact 12** z panelu **M5Stack Tab5** (ESP32-P4).

M5Stack Tab5 control and RS485 sniff for Thermia iTec Total Compact 12.

## Board

| Item | Value |
|------|--------|
| MCU panel | **M5Stack Tab5** — ESP32-P4 + ESP32-C6 (Wi-Fi SDIO), 1280×720, M5Unified |
| RS485 | Onboard SIT3088 — UART1 `TX=G20`, `RX=G21`, `DIR/DE-RE=G34` (receive = DIR low) |
| Link | **9600 8E1** (Thermia accessory bus, indoor port **123 Ext.**) |
| Wiring | See project docs: A = white/brown+brown; **B = white/blue+green**; GND = white/green+blue; **+12 V leave disconnected** |

Board JSON / PlatformIO board id: `m5stack-tab5-p4` (from Rotenso_Windmi). This is **not** an ESP32-S3 Waveshare 7B LCD panel.

## Official Thermia Online gateway (policy)

1. Briefly connect the **official Online GW** on the accessory bus (ideally at session / cold-start).
2. **Passively sniff** the confirm / challenge code (FC23-related frames).
3. Store it (NVS) for the Tab5 `0x0F` driver (Phase B+).
4. **Disconnect the official GW permanently** — Tab5 must be the **sole** `0x0F` responder.

Do **not** run official GW and Tab5 as `0x0F` at the same time.

## Phase A (this scaffold)

- Passive RS485 sniff (mode **SNIFF**) or MQTT-only TEST beacons (no bus TX)
- MQTT topics under `thermia/rs485/*`
- On-screen Wi‑Fi / MQTT settings with soft keyboard → NVS namespace `trs485`
- Stub modules for later: `0x0F` GW, confirm-code NVS, whitelist writes, attenuation, DHW, UART2 meter, I2C room sensor

Not included yet: full gateway parity, whitelist writes UI, attenuation/DHW control, meter body, Windmi branding/art, Rotenso bus protocol.

## Build / flash

```bash
cp include/wifi_config.example.h include/wifi_config.h
cp include/mqtt_config.example.h include/mqtt_config.h
# edit local copies — do not commit passwords

pio run -e m5stack_tab5
pio run -e m5stack_tab5 -t upload
pio device monitor -e m5stack_tab5
```

VS Code / Cursor: `.vscode/settings.json` sets default env `m5stack_tab5` so **Upload** uses Tab5. Extension recommendation: `platformio.platformio-ide`.

Alias env: `tab5` (`pio run -e tab5`).

Set `upload_port` in `platformio.ini` if the IDE does not auto-detect the Tab5 USB CDC port.

## MQTT (Phase A)

| Topic | Direction |
|-------|-----------|
| `thermia/rs485/sniff` | tele — lowercase hex frame |
| `thermia/rs485/sniff/meta` | tele — JSON `{len,ts}` |
| `thermia/rs485/mode` | tele retain — `TEST` / `SNIFF` |
| `thermia/rs485/availability` | LWT — `online` / `offline` |
| `thermia/rs485/cmd/mode` | cmd — `TEST` / `SNIFF` |

Username on EMQX is typically lowercase `thermia`.

## Secrets

Commit only `*.example.h`. Real `wifi_config.h` / `mqtt_config.h` are gitignored. Runtime values live in NVS and can be edited on the panel.

## Relation to Rotenso_Windmi

Windmi is a **pattern catalog** (PlatformIO `m5stack-tab5-p4` board/variant, M5Unified LVGL path, Wi‑Fi/MQTT/NVS settings). This repo is a **fresh** Thermia project — not a fork of Rotenso protocol, splash art, or PZEM/ESP-NOW energy path.
