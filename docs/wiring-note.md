# Accessory RS485 wiring (summary)

Full detail lives in the ITECH project store (`wiring.md` / `protocol-notes.md`).

| Signal | Wire colours (T568B) | Pins |
|--------|----------------------|------|
| **A** | white/brown + brown | 7+8 |
| **B** | white/blue + **green** | 5+6 |
| **GND** | white/green + **blue** | 3+4 |
| **+12 V** | orange + white/orange | 1+2 — **leave disconnected** |

B is **not** the Ethernet blue pair. Parallel sniff on port **123 Ext.** only; do not replace the display on 122.
