# Keezer controller wiring

The keezer controller is a 30-pin ESP32 DevKit (DOIT V1 layout) with no display. It runs the `ESP32_headless` build. Pins come from the `ESP32_HEADLESS` block in `src/driver/pindef.h`.

![Top side of the ESP32 board, showing the pin labels](img/keezer-esp32-top.png)

## Pins in use

All connections are on the header row labelled `3V3 GND D15 D2 D4 RX2 TX2 D5 D18 D19 D21 RX0 TX0 D22 D23`. The `3V3` end is next to the USB socket.

| Board label | GPIO | Connects to | Firmware role |
|---|---|---|---|
| `3V3` | — | DS18B20 power | — |
| `GND` | — | DS18B20 ground, SSR control − | — |
| `D21` | 21 | SSR control + (direct, through a Wago connector) | `actuatorPin1`; assign as cooling, not inverted |
| `D22` | 22 | DS18B20 data (both probes share it) | `oneWirePin` |

The other row (`EN VP VN D34 D35 D32 D33 D25 D26 D27 D14 D12 D13 GND VIN`) is unused. GPIO 35 is the pressure sensor input in the firmware, with nothing connected to it.

```
ESP32 DevKit                     Probes (DS18B20, wired in parallel)
  3V3 ─────────────┬─────────── VDD (both probes)
                   │
                [4.7 kΩ]  pull-up
                   │
  D22 ─────────────┴─────────── DATA (both probes)
  GND ─────────────┬─────────── GND (both probes)
                   │
                   │            SSR
                   └─────────── control −
  D21 ───────────────────────── control +
                                load side: switches the keezer compressor's mains supply
```

## Device assignments

| Slot | Device | Function |
|---|---|---|
| 0 | DS18B20 `288F1CA30600007D` | beer temperature: foam-insulated against the outside of a water jar |
| 1 | DS18B20 `28EE34A2060000C0` | fridge temperature: keezer air |
| 2 | GPIO 21, not inverted | chamber cooling (compressor SSR) |

There is no heater.

To restore the assignments over the WebSocket (`ws://<device>/ws`):

```
j{tempFormat:"C"}
U{i:0,c:1,b:1,f:9,h:2,p:22,a:"288F1CA30600007D"}
U{i:1,c:1,b:0,f:5,h:2,p:22,a:"28EE34A2060000C0"}
U{i:2,c:1,b:0,f:3,h:1,p:21,x:0}
```

The `j{tempFormat:"C"}` line creates the base settings files. Without them, the device keeps assignments only in memory and loses them on restart.

## Flashing

The flash layout (`partition4m_ota.csv`) has two 1.875 MB firmware slots and 192 KB of LittleFS, so the firmware can be updated over WiFi.

- **Over WiFi:** `BPL_OTA_USER=<web username> BPL_OTA_PASSWORD=<web password> pio run -e ESP32_headless_ota -t upload`. This posts the firmware and its MD5 to the device's `/update` page with `curl`. The same page also works from a browser.
- **Over USB:** `pio run -e ESP32_headless -t upload`. A layout change needs USB, and it wipes LittleFS. Back up the files first, and write them back with `PLATFORMIO_DATA_DIR=<backup folder> pio run -e ESP32_headless -t uploadfs`, straight after the firmware upload, before the old firmware can boot.

`espota` (`EnableArduinoOTA`) is left out: a Mac running Microsoft Defender drops the device's UDP replies, and ArduinoOTA replaces the mDNS hostname with `esp32-<mac>`, so `brewpiless.local` stops resolving.

## To confirm

- The wire colour for each pin at the Wago connectors.
