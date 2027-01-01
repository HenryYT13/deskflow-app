# DeskFlow ESP32 Firmware (`khkt` Classic & `deskflow_s3` ESP32-S3)

This directory contains **two completely independent firmware targets**:

1. **`DeskFlow ESP32 Classic`** ([`khkt/khkt.ino`](khkt/khkt.ino)) — Original production firmware for **ESP32-WROOM-32** (`4 MB` Flash, `min_spiffs`).
2. **`DeskFlow ESP32-S3`** ([`deskflow_s3/deskflow_s3.ino`](deskflow_s3/deskflow_s3.ino)) — Redesigned architecture for **ESP32-S3 N16R8** (`16 MB` Flash, `8 MB` Octal PSRAM) featuring [`MemoryManager`](deskflow_s3/memory_manager.h), PSRAM double/differential display buffering ([`s3_display_manager.h`](deskflow_s3/s3_display_manager.h)), PSRAM JSON/screenshot/audio/SD buffers, and a dedicated S3 GPIO map.

---

## ESP32-S3 speaker

The default S3 build enables the MAX98357A speaker for button and arcade beeps, manual buzzes, and short notifications. The math alarm, Morse, and MIDI keep their existing GPIO17 buzzer timing and take priority over the speaker. The audio path uses 22,050 Hz mono PCM16 and limits synthesized tones to three seconds. The driver clocks zeros while muted at startup and during underruns. It drains queued samples before normal shutdown.

| MAX98357A | ESP32-S3 wiring |
|---|---|
| VIN, GND | Regulated 5 V and common ground |
| BCLK, WS, DIN | GPIO21, GPIO40, GPIO41 |
| SD / EN | GPIO18, active high. Verify the board holds SD_MODE low during reset, including any pull-up fitted to the amplifier module. |
| GAIN | Leave open if supported by the module |
| SPK+ and SPK− | Across the speaker terminals. Both outputs are driven. Keep both isolated from ground. |

Use a speaker and regulated supply rated for the amplifier load. Check the 5 V rail under load on the intended board.

Hold NEXT to open Hardware Settings, select the buzzer settings, then choose **TEST SPEAKER**. PLAY starts a 750 ms, 1 kHz tone. Press PLAY again on the same row to stop it. The AUDIO log reports queueing, completed PCM submission, stop and failure. Listen on the physical speaker to confirm the wiring and output.

For a board with only the GPIO17 buzzer, build S3 with `EXTRA_FLAGS="-DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=0"`. GPIO18 is still driven to the amplifier shutdown level by S3 firmware, including when audio is disabled; verify that this GPIO is safe on the actual board. A reset-time hardware pull-down is still required because firmware cannot control the pin before setup.

For comparative builds set `EXTRA_FLAGS` to `-DDESKFLOW_AUDIO_I2S_PORT=1 -DDESKFLOW_TFT_SPI_HZ=40000000UL` (port 0 or 1; SPI 80000000UL, 40000000UL, or 20000000UL). These flags do not change GPIO wiring. Serial logs report SPI configuration, audio state, and I2S `on_sent` underrun counts when the callback registers. The host PCM and power tests (`bash firmware-esp32/tests/test_s3_speaker.sh`) use a fake I2S sink; they do not validate electrical noise, real DMA, timing, or playback.

Local six-variant compile output (not hardware-verified) is under `artifacts/firmware-s3-audio-matrix/`. Flash offsets and SHA-256 sums are in that directory. Hardware checks are listed in [`docs/s3_audio_tft_acceptance.md`](docs/s3_audio_tft_acceptance.md). Manual CI: `.github/workflows/s3-audio-matrix.yml`.

## OTA security limitation

OTA updates are disabled on both targets. The shared verifier, installer, signed release format and USB/UART recovery steps are documented in [Secure OTA](SECURE_OTA.md).

## ESP32-S3 Target (`deskflow_s3/`) Quick Reference

- **RAM Expansion Research & PCB Options:** [`docs/hardware/esp32_s3_ram_expansion.md`](../docs/hardware/esp32_s3_ram_expansion.md)
- **ESP32-S3 Architecture & Memory Budgets:** [`docs/hardware/esp32_s3_architecture.md`](../docs/hardware/esp32_s3_architecture.md)
- **ESP32-S3 GPIO Map:** [`docs/hardware/esp32_s3_gpio_map.md`](../docs/hardware/esp32_s3_gpio_map.md)
- **Build Scripts:** [`scripts/build_classic.sh`](scripts/build_classic.sh) and [`scripts/build_s3.sh`](scripts/build_s3.sh)

---

## Classic ESP32 Target (`khkt.ino`)

Arduino C++ firmware for the ESP32-WROOM-32 DeskFlow Station (`ST7789 240×320 TFT`, `WS2812B LED ring on GPIO2`, `3-button panel`, `Buzzer GPIO32`).

## Files
| File | Purpose |
|---|---|
| `khkt.ino` | Main sketch: Wi-Fi/MQTT, display, menus, HTTP portal |
| `hardware_config.h` | Centralized GPIO pin definitions, compile-time conflict guards, and expansion flags (`DESKFLOW_ENABLE_SDCARD`, `DESKFLOW_ENABLE_AUDIO`, `DESKFLOW_ENABLE_EXTERNAL_SPEAKER` — all `0` by default) |
| `sd_card_driver.h/.cpp` & `storage_manager.h/.cpp` | Reserved SPI MicroSD FATFS driver and storage manager abstraction |
| `i2s_audio_driver.h/.cpp` & `audio_manager.h/.cpp` | Reserved classic ESP32 I2S HAL and pop-free MAX98357A speaker power manager |
| `clock_styles.cpp/.h` | Seven clock faces + config persistence |
| `melody.h` | Non-blocking MIDI jingle player |
| `alarm_tune.cpp/.h` | Dedicated "DeskFlow Alert" wake-up alarm tune |
| `i18n.cpp/.h` | Vietnamese / English runtime switch for all station screens |

## Hardware Documentation & Expansion Reservation
- **GPIO Map & Restrictions:** [docs/hardware/gpio_map.md](../docs/hardware/gpio_map.md)
- **MicroSD (SPI) Reservation:** [docs/hardware/sdcard.md](../docs/hardware/sdcard.md)
- **I2S Audio & Speaker (MAX98357A) Reservation:** [docs/hardware/audio.md](../docs/hardware/audio.md)

## Compiling with Arduino CLI
```bash
./firmware-esp32/scripts/build_classic.sh
```
Output binaries: `artifacts/firmware-esp32/khkt.ino.bin`, `khkt.ino.elf`, `khkt.ino.merged.bin`

## MIDI melody playback (`melody.h`)
Minimal non-blocking monophonic SMF player on the buzzer pin (`BUZZER_PIN`). Supports format 0/1 files with PPQ timing, tempo meta events, up to 128 notes (first track containing notes; channel 10/drums ignored). Respects the buzzer mute setting.

- Sample melody is embedded as `SAMPLE_MELODY_MID[]` (PROGMEM). To use your own, convert a `.mid` with `xxd -i song.mid` and replace the array (or pass another array to `melodyStart(data, len)`).
- MQTT topic `deskflow/alarm`:
  - `{"action":"melody_play"}` starts the melody
  - `{"action":"melody_stop"}` stops it (`stop_alarm` also stops it)
  - `{"action":"morse_play","pattern":".-","unit_ms":60,"freq":1000}` (defaults 60 ms / 1000 Hz)

## Alarm tune (`alarm_tune.cpp`)
`math_alarm_trigger` plays a dedicated two-phrase motif instead of the old 2600 Hz
beep, and strobes the WS2812B ring red. It is non-blocking (`alarmTuneUpdate()` from
`loop()`), loops until `stop_alarm`, and respects the buzzer mute setting (the LED
strobe keeps working while muted).

## Station menus (hold NEXT to open, hold again to leave)
Main list: LED ring on/off · LED brightness (0-100%) · Buzzer · Spotify volume ·
Dark mode · Language (VI/EN). `PREV`/`NEXT` change the value, `PLAY` confirms.

## LED control
MQTT `deskflow/display` → `{"action":"led","act":"on"|"off"|"toggle"|"blink"}` and
`{"action":"dim","led_bright":0-100}`. Screen brightness was removed: the ST7789
backlight is hard-wired to 3.3 V.

## Wi-Fi provisioning

Both firmware targets start the password-protected `DeskFlow` access point when the
station is disconnected and stop the automatic AP after it connects. The red
on-device popup shows the SSID, generated password and `192.168.4.1` for 15 seconds;
press any button to dismiss it. In AP mode, the popup also renders a Wi-Fi QR using
the actual SSID, password and WPA security. After DHCP assigns a station address,
the popup regenerates as a portal URL QR containing only the LAN IP; the home
Wi-Fi password is never exposed by the display, logs, MQTT or API. Hold NEXT for
settings, select **WIFI AP**, and press PLAY to enable or disable manual AP mode;
this can keep the AP running while connected. The password is stored in NVS and
is not logged. If NVS cannot store it, the AP does not start. The HTTP portal is
advertised as `deskflow.local` with `_http._tcp` mDNS and remains accessible on
the station's LAN address without portal login; the AP password does not protect
access from the existing LAN.

## HTTP portal
`http://<station-ip>/` now exposes LED on/off, a 0-100% brightness slider, Spotify
volume +/-5% (relayed to the backend) and a VI/EN switch, alongside the live screen
mirror, telemetry and Wi-Fi manager.
- Backend hook: `alarm_engine.play_melody()` / `stop_melody()` publish these commands.
- Use the target build scripts to include the local DeskFlowOta library. The S3 build uses its sketch-local partition table.
