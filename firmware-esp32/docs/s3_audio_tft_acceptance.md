# ESP32-S3 MAX98357A / TFT acceptance checklist

This is a hardware checklist. Passing host tests or a successful compile does not complete it.

Board under test: ESP32-S3-WROOM-1-N16R8 (or custom PCB). Firmware variant: record I2S port and `DESKFLOW_TFT_SPI_HZ`.

## Resource notes from firmware (not a hardware proof)

| Resource | Default GPIO / unit | Notes |
|---|---|---|
| TFT ST7789 | CS 10, MOSI 11, SCLK 12, DC 14, RST 15, BLK 2 | SPI2/FSPI. BLK is driven HIGH, not LEDC PWM. |
| MicroSD (opt-in) | CS 16, MISO 13, shared MOSI/SCK | Mutex with TFT. Default S3 builds leave SD off. |
| MAX98357A | BCLK 21, WS 40, DIN 41, SD_MODE 18 | GPIO map unchanged for I2S0 vs I2S1 builds. |
| WS2812B | GPIO 7, Adafruit NeoPixel | RMT. |
| Piezo | GPIO 17 | `tone()` / LEDC. Alarm, Morse, MIDI stay here. |
| I2S | I2S0 or I2S1 via `DESKFLOW_AUDIO_I2S_PORT` | DMA TX; underrun counted in `on_sent`, not from `auto_clear`. |

Display `present()` only takes the SPI mutex and writes RGB. It does not call `AudioManager` or change SD_MODE.

MAX98357A datasheet (shutdown): SD_MODE low places the amplifier in shutdown; SD_MODE high enables it. Firmware drives GPIO18 low when idle **after** `setup()`. Reset-time level depends on board pull-down / module pull-up and is unverified here.

## Pass/fail table (device)

| # | Test | Pass condition | Result |
|---|---|---|---|
| 1 | Idle clock, no audio queued | No speaker noise while seconds update | unverified |
| 2 | Cycle every display view | Same as 1 | unverified |
| 3 | 60 FPS animation | Same as 1 | unverified |
| 4 | LED on/off and brightness | Same as 1 | unverified |
| 5 | TEST SPEAKER while TFT refresh | Tone plays; log `state=ready amp=1`; no extra clicks tied to each frame | unverified |
| 6 | Stop playback | Log `state=idle amp=0`; SD_MODE measured low if probed | unverified |
| 7 | Math alarm | GPIO17 alarm still plays; speaker remains off unless a clip is queued | unverified |
| 8 | Morse | GPIO17 Morse; speaker off | unverified |
| 9 | I2S0 vs I2S1 same GPIOs | Repeat 1–6 on both binaries | unverified |
| 10 | SPI 80 / 40 / 20 MHz | Repeat 1–6; record whether hiss tracks SPI rate | unverified |
| 11 | Serial underrun | `underrun=` only expected during playback starvation, not idle TFT | unverified |

Do not mark the hiss issue fixed until rows 1–6 pass on the physical board.
