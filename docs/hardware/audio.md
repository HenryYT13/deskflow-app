# DeskFlow Station — I2S Audio & External Speaker Architecture

**Feature Flags (in [`hardware_config.h`](../../firmware-esp32/khkt/hardware_config.h)):**
- `DESKFLOW_ENABLE_AUDIO` (default `0` / disabled)
- `DESKFLOW_ENABLE_EXTERNAL_SPEAKER` (default `0` / disabled; requires `DESKFLOW_ENABLE_AUDIO=1`)

**Driver & Manager:** [`i2s_audio_driver.h`](../../firmware-esp32/khkt/i2s_audio_driver.h) / [`i2s_audio_driver.cpp`](../../firmware-esp32/khkt/i2s_audio_driver.cpp) → [`audio_manager.h`](../../firmware-esp32/khkt/audio_manager.h) / [`audio_manager.cpp`](../../firmware-esp32/khkt/audio_manager.cpp)

---

## 1. I2S Pin Assignment & MAX98357A Wiring

Uses the classic **ESP32 `I2S_NUM_0`** peripheral routed via **GPIO Matrix** to non-strapping pins:

| MAX98357A Pin | Signal | ESP32 GPIO | Macro | Notes |
|---|---|---|---|---|
| **BCLK** | Bit Clock | **GPIO33** | `I2S_BCLK_PIN` | Reassigned from `GPIO26` (used by `BTN_PREV`). |
| **LRC** | LRCLK / Word Select | **GPIO25** | `I2S_LRCLK_PIN` | Verified free, non-strapping. |
| **DIN** | Serial Audio Data Out | **GPIO22** | `I2S_DOUT_PIN` | Verified free, non-strapping. |
| **SD** (`SD_MODE`) | Amplifier Enable / Shutdown | **GPIO17** | `I2S_AMP_EN_PIN` | Reassigned from `GPIO21` (used by `TFT_CS`). Active HIGH; add a **100 kΩ pull-down to GND** so the amp remains off during reset/flash. |
| **GAIN** | Gain Selection | — | — | Leave floating (`9 dB` default) or wire per Adafruit MAX98357A datasheet (`GND` = 12 dB, `VIN` = 6 dB) to prevent clipping on USB 5V. |
| **VIN** | Power Rail | **5V** (or dedicated 5V rail) | — | See Power Requirements below. **Do NOT power from ESP32 3.3V regulator.** |
| **GND** | Ground | **GND** | — | Common ground star-routed to power input. |

> **CRITICAL SAFETY RULE:** Never connect a 4 Ω / 8 Ω speaker directly to any ESP32 GPIO pin. Always drive speakers through an I2S Class-D amplifier (`MAX98357A`) or dedicated audio power stage.

---

## 2. Pop-Free Amplifier Startup & Shutdown Sequencing

`AudioManager` implements a non-blocking `millis()` state machine (`update()` called from `loop()`, zero `delay()` calls):

1. **Default Boot & Reset State:** While ESP32 resets, `GPIO17` is high-Z (`INPUT`), so an external **100 kΩ pull-down resistor to GND** is required to hold MAX98357A `SD_MODE` below `0.16 V` (shutdown). Once `AudioManager::begin()` runs:
   - If `DESKFLOW_ENABLE_AUDIO == 0`: `GPIO17` and `I2S_NUM_0` remain untouched (`Disabled`).
   - If `DESKFLOW_ENABLE_AUDIO == 1 && DESKFLOW_ENABLE_EXTERNAL_SPEAKER == 1`: `ensureAmpPinSafeLow()` immediately configures `I2S_AMP_EN_PIN` (`GPIO17`) as `OUTPUT` `LOW` so `SD_MODE` cannot float into its `(L+R)/2` unmuted threshold (`0.16 V – 0.77 V`) before playback starts.
2. **Startup (`requestSpeakerEnable(true)`):**
   - `Idle` → initializes `I2S_NUM_0` DMA rings and pre-fills **zero PCM silence frames**.
   - `WarmingUp` (`20 ms` non-blocking) → streams zero silence while `BCLK`/`LRCLK` stabilize before asserting `I2S_AMP_EN_PIN = HIGH` (`> 1.4 V`, selecting Left-channel decode on MAX98357A).
   - `Ready` → accepts 16-bit PCM frames via `submitPcm16(const int16_t*, size_t)` without mutating caller buffers.
3. **Shutdown (`requestSpeakerEnable(false)`):**
   - Flushes zero silence frames, pulls `I2S_AMP_EN_PIN = LOW` immediately (`< 0.16 V` shutdown).
   - `ShuttingDown` (`15 ms` non-blocking) → drains zero frames while clocks stop cleanly before uninstalling I2S DMA (`Idle`).

---

## 3. Audio Format, DMA & Wi-Fi Coexistence

| Parameter | Default | Supported Range | Notes |
|---|---|---|---|
| **Output Mode** | Mono (`1` ch) | `1` (Mono) / `2` | Sets `I2S_STD_SLOT_LEFT` in ESP-IDF v5 (`v3`) and `I2S_CHANNEL_FMT_ONLY_LEFT` in `v2` to match `SD_MODE = 3.3V` (Left slot). Classic ESP32 (`I2S_HW_VERSION_1`) 16-bit mono DMA may exhibit even/odd 16-bit sample pairing swap on some core versions—verify with hardware test tone. |
| **Sample Rate** | `22050 Hz` | `8000` – `48000 Hz` | Configurable via `AudioFormatConfig` / `AudioManager::setFormat()`. |
| **Bit Depth** | `16-bit PCM` | `16`, `24`, `32-bit` | `submitPcm16()` requires `bitsPerSample == 16`. Both Arduino-ESP32 `v2.x` (`driver/i2s.h`) and `v3.x` (`driver/i2s_std.h`) supported. |
| **DMA Buffering** | `6 × 256` frames | `2–16` bufs × `64–1024` frames (`<= 4092 B/desc`) | `sanitizeConfig()` clamps buffer frames so each descriptor fits classic ESP32's 4092-byte DMA limit. `auto_clear` / `tx_desc_auto_clear` prevents repetitive noise on underflow. |

### Wi-Fi, MQTT & UI Coexistence
- At default `22050 Hz` Mono 16-bit, `6 × 256` DMA frames buffer **`3,072 bytes` (~`69.7 ms`)** (`~34.8 ms` at `44100 Hz`).
- Existing `khkt.ino` `loop()` contains blocking network/UI operations (`autoConnectMultiWiFi()` running synchronous `WiFi.scanNetworks()`, synchronous `reconnectMqtt()`, TLS OTA/screenshot uploads, and full `240×320` ST7789 SPI redraws).
- Therefore, while idle/warmup/shutdown state management safely runs non-blocking inside `loop()` (`maxWaitMs = 0`), **future continuous WAV/MP3 streaming must run in a dedicated FreeRTOS task** with blocking `writeSamples()` (or larger DMA buffers) and SPI mutex arbitration if reading files from MicroSD simultaneously with display updates.

---

## 4. Power, Grounding & Amplifier Safety

- **Speaker Selection & Impedance:**
  - **Preferred Impedance:** **4 Ω** miniature enclosed speaker (or **8 Ω** at reduced output). Select speaker continuous power rating to exceed the chosen supply/gain envelope per the MAX98357A datasheet; **never drive any speaker directly from an ESP32 GPIO**.
  - On USB 5V power, adjust the MAX98357A `GAIN` pin (`VIN` = lower gain / `6 dB`, `GND` = `12 dB`, float = `9 dB`) if clipping or 5V rail brownout occurs.
- **Power Supply & Peak Current Considerations:**
  - **Dedicated / 5V Rail Required:** Power `MAX98357A` `VIN` from `5V` (or a dedicated 5V buck/power supply), **never from the ESP32 DevKit onboard 3.3V LDO**, because Wi-Fi TX bursts, ST7789 backlight, and 24× WS2812B LEDs already share power budget and speaker load transients can brown out the MCU 3.3V rail.
  - Design for an adapter/regulator capable of handling combined ESP32 + Wi-Fi TX bursts + ST7789 + WS2812B LED ring + Class-D speaker peak current headroom rather than an unpowered 500 mA USB 2.0 host port. Actual board current draw varies with volume, gain setting, speaker impedance, LED brightness, and Wi-Fi activity and must be bench-measured during hardware bring-up.
- **Grounding, Decoupling & Noise Isolation:**
  - Tie ESP32 `GND` and `MAX98357A` `GND` in a **star ground** near the power input so high-di/dt Class-D switching and 24-LED PWM currents do not introduce ground-bounce noise into the **`GPIO34` (`PIN_BATTERY`) ADC divider** reference.
  - Place a **100 µF–470 µF low-ESR bulk capacitor + 100 nF ceramic capacitor** directly across `MAX98357A` `VIN` and `GND` close to the amplifier IC.
  - Keep `BCLK` (`GPIO33`), `LRC` (`GPIO25`), `DIN` (`GPIO22`) leads short and away from the ESP32 PCB antenna and high-impedance `PIN_BATTERY` (`GPIO34`) trace. Keep `AudioManager::setVolumePercent()` conservative (default `70%`). Existing piezo buzzer (`GPIO32`) remains independent when external speaker is disabled.
