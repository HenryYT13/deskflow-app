#ifndef DESKFLOW_S3_HARDWARE_CONFIG_H
#define DESKFLOW_S3_HARDWARE_CONFIG_H

// ============================================================================
// DeskFlow ESP32-S3 Station Hardware Configuration & Expansion Flags
// Target MCU: ESP32-S3 (Dual-Core LX7 @ 240 MHz, 16 MB Flash, 8 MB Octal PSRAM)
// Default Reference Board: ESP32-S3-WROOM-1-N16R8 DevKit (USB-C)
//
// IMPORTANT: Dedicated S3 GPIO map. Do NOT reuse Classic ESP32-WROOM-32 pins.
// Classic ESP32 firmware in firmware-esp32/khkt/ remains completely separate.
// ============================================================================

#define DESKFLOW_TARGET_ESP32_S3 1

// --- Supported ESP32-S3 Memory / Hardware Revision Profiles ---
#define DESKFLOW_S3_BOARD_N16R8      1  // DevKit: 16 MB QSPI Flash + 8 MB in-package 3.3V OPI PSRAM (SoC ESP32-S3R8)
#define DESKFLOW_S3_BOARD_N32R16V    2  // Module upgrade: WROOM-2-N32R16V (32 MB OPI Flash + 16 MB 1.8V OPI PSRAM)
#define DESKFLOW_S3_BOARD_CUSTOM_32M 3  // Custom PCB: bare ESP32-S3 SoC + off-package 1.8V OPI Flash + up to 32 MB OPI PSRAM (APS25608N)

#ifndef DESKFLOW_S3_BOARD_PROFILE
#define DESKFLOW_S3_BOARD_PROFILE DESKFLOW_S3_BOARD_N16R8
#endif

// Opt-in DeskFlow Custom PCB Rev 2.1 (Module-First) board target.
// Keep 0 by default so stock ESP32-S3-DevKitC-1 v1.1 builds remain unchanged.
#ifndef DESKFLOW_CUSTOM_PCB_REV2_1
#define DESKFLOW_CUSTOM_PCB_REV2_1 0
#endif

// --- Feature Flags ---
// MicroSD remains opt-in. Speaker-enabled builds use GPIO18 to keep the
// external MAX98357A muted until a notification starts.
// PSRAM framebuffer & scalable memory tracking are enabled by default on S3.
#ifndef DESKFLOW_ENABLE_SDCARD
#define DESKFLOW_ENABLE_SDCARD 0
#endif

#ifndef DESKFLOW_ENABLE_AUDIO
#define DESKFLOW_ENABLE_AUDIO 1
#endif

#ifndef DESKFLOW_ENABLE_EXTERNAL_SPEAKER
#define DESKFLOW_ENABLE_EXTERNAL_SPEAKER DESKFLOW_ENABLE_AUDIO
#endif

#ifndef DESKFLOW_ENABLE_PSRAM_FRAMEBUFFER
#define DESKFLOW_ENABLE_PSRAM_FRAMEBUFFER 1
#endif

#ifndef DESKFLOW_ENABLE_MEM_TRACKING
#define DESKFLOW_ENABLE_MEM_TRACKING 1
#endif

// Native AirPlay 1 (RAOP) Wi-Fi Audio Receiver (ESP32-S3 + PSRAM + MAX98357A I2S)
#ifndef DESKFLOW_ENABLE_AIRPLAY
#if DESKFLOW_ENABLE_AUDIO && DESKFLOW_ENABLE_EXTERNAL_SPEAKER
#define DESKFLOW_ENABLE_AIRPLAY 1
#else
#define DESKFLOW_ENABLE_AIRPLAY 0
#endif
#endif

#if DESKFLOW_ENABLE_EXTERNAL_SPEAKER && !DESKFLOW_ENABLE_AUDIO
#error "DESKFLOW_ENABLE_EXTERNAL_SPEAKER=1 requires DESKFLOW_ENABLE_AUDIO=1"
#endif

#if DESKFLOW_ENABLE_AIRPLAY && (!DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER)
#error "DESKFLOW_ENABLE_AIRPLAY=1 requires DESKFLOW_ENABLE_AUDIO=1 and DESKFLOW_ENABLE_EXTERNAL_SPEAKER=1"
#endif

#ifndef DESKFLOW_AIRPLAY_DEVICE_NAME
#define DESKFLOW_AIRPLAY_DEVICE_NAME "DeskFlow"
#endif

#ifndef DESKFLOW_AIRPLAY_RTSP_PORT
#define DESKFLOW_AIRPLAY_RTSP_PORT 5000
#endif

#ifndef DESKFLOW_AIRPLAY_SAMPLE_RATE
#define DESKFLOW_AIRPLAY_SAMPLE_RATE 44100UL
#endif

// Power-supply safety: temporarily limited USB rail -> cap AirPlay linear gain
// at 25% (~6.25% max Class-D power, ~8x lower peak current than 70%) and start low.
#ifndef DESKFLOW_AIRPLAY_MAX_VOLUME_PCT
#define DESKFLOW_AIRPLAY_MAX_VOLUME_PCT 25
#endif

#ifndef DESKFLOW_AIRPLAY_DEFAULT_VOLUME_PCT
#define DESKFLOW_AIRPLAY_DEFAULT_VOLUME_PCT 12
#endif

// Safe SystemTone volume defaults (melody, MIDI, Morse, alarms, UI feedback).
// Kept separate from AirPlay's low-volume rail cap so AirPlay sessions never
// silently mute synthesized melodies/alarms while staying safe for USB power.
#ifndef DESKFLOW_TONE_MAX_VOLUME_PCT
#define DESKFLOW_TONE_MAX_VOLUME_PCT 60
#endif

#ifndef DESKFLOW_TONE_DEFAULT_VOLUME_PCT
#define DESKFLOW_TONE_DEFAULT_VOLUME_PCT 55
#endif

// Temporarily cap NeoPixel brightness (%) while AirPlay audio is actively playing
// on a limited USB supply to prevent simultaneous LED + Class-D brownout resets.
#ifndef DESKFLOW_AIRPLAY_LED_MAX_BRIGHTNESS
#define DESKFLOW_AIRPLAY_LED_MAX_BRIGHTNESS 15
#endif

#ifndef DESKFLOW_AIRPLAY_JITTER_BUF_BYTES
// 256 KiB PSRAM jitter ring (~180 ALAC frames = ~1.44 s @ 44.1 kHz stereo)
#define DESKFLOW_AIRPLAY_JITTER_BUF_BYTES (256UL * 1024UL)
#endif

#ifndef DESKFLOW_AIRPLAY_DMA_BUF_COUNT
// 12 x 512 x 2 B = 12 KiB Internal SRAM DMA (~139 ms headroom @ 44.1 kHz mono)
#define DESKFLOW_AIRPLAY_DMA_BUF_COUNT 12
#endif

// Diagnostic overrides: keep the same GPIO wiring when comparing configurations.
#ifndef DESKFLOW_AUDIO_I2S_PORT
#define DESKFLOW_AUDIO_I2S_PORT 0
#endif
#if DESKFLOW_AUDIO_I2S_PORT != 0 && DESKFLOW_AUDIO_I2S_PORT != 1
#error "DESKFLOW_AUDIO_I2S_PORT must be 0 or 1"
#endif
#ifndef DESKFLOW_TFT_SPI_HZ
#if DESKFLOW_ENABLE_SDCARD
#define DESKFLOW_TFT_SPI_HZ 40000000UL
#else
#define DESKFLOW_TFT_SPI_HZ 80000000UL
#endif
#endif

// --- Display: ST7789 240x320 SPI on Native FSPI (SPI2) IOMUX Pins ---
// FSPI IOMUX (CS0=10, MOSI=11, SCK=12, MISO=13) allows 80 MHz routing without GPIO Matrix jitter.
#ifndef TFT_CS
#define TFT_CS 10
#endif
#ifndef TFT_MOSI
#define TFT_MOSI 11
#endif
#ifndef TFT_SCLK
#define TFT_SCLK 12  // Safe FSPI CLK on ESP32-S3 (NOT a flash voltage strap like Classic ESP32)
#endif
#ifndef TFT_DC
#define TFT_DC 14
#endif
#ifndef TFT_RST
#define TFT_RST 15
#endif
#ifndef TFT_BLK
// Optional LEDC PWM backlight control (-1 disables PWM control for 3.3V-tied panels).
#define TFT_BLK 2
#endif

// --- Analog Battery Sense (ADC1 Only — Immune to Wi-Fi ADC2 Contention) ---
#ifndef PIN_BATTERY
#define PIN_BATTERY 1  // ADC1_CH0 (GPIO1-GPIO10 are Wi-Fi-safe ADC1 channels)
#endif

// --- User Controls: TTP223 Capacitive Touch Panel (Default on ESP32-S3) vs Mechanical Tactile Buttons ---
// GPIO4/5/6 are preserved cleanly across both hardware targets.
// Default DESKFLOW_TOUCH_PANEL_TTP223=1 for 3x TTP223 Active-HIGH modules (LOW idle, HIGH touched).
// Override with -DDESKFLOW_TOUCH_PANEL_TTP223=0 for mechanical Active-LOW tactile buttons.
#ifndef DESKFLOW_TOUCH_PANEL_TTP223
#define DESKFLOW_TOUCH_PANEL_TTP223 1
#endif

#ifndef BTN_PLAY
#define BTN_PLAY 4
#endif
#ifndef BTN_NEXT
#define BTN_NEXT 5
#endif
#ifndef BTN_PREV
#define BTN_PREV 6
#endif

// Canonical Touch Panel Signal Aliases (matching J_TOUCH / deskflow-touch-panel)
#define TOUCH_PLAY BTN_PLAY
#define TOUCH_NEXT BTN_NEXT
#define TOUCH_PREV BTN_PREV

// --- RGB LED Ring (24x WS2812B via RMT) & Piezo Buzzer ---
#ifndef LED_PIN
// Uses GPIO7 to avoid contention with DevKitC-1 onboard RGB LEDs (GPIO48 v1.0 / GPIO38 v1.1)
#define LED_PIN 7
#endif
#ifndef NUM_LEDS
#define NUM_LEDS 24
#endif
#ifndef BUZZER_PIN
#define BUZZER_PIN 17
#endif

// --- Future Touch / Sensor Expansion Bus (I2C Reserved) ---
#ifndef I2C_SDA_PIN
#define I2C_SDA_PIN 8
#endif
#ifndef I2C_SCL_PIN
#define I2C_SCL_PIN 9
#endif
#ifndef TOUCH_INT_PIN
// Uses GPIO42 (Header J3; avoids DevKitC-1 v1.1 onboard RGB LED on GPIO38 and v1.0 RGB on GPIO48).
// Optional (-1 disables interrupt when using I2C touch polling).
#define TOUCH_INT_PIN 42
#endif

// --- MicroSD Card Expansion (Shared FSPI IOMUX Bus + Dedicated Non-Strapping CS) ---
#ifndef SD_CS_PIN
#define SD_CS_PIN 16  // Non-strapping GPIO (replaces Classic GPIO5 strapping pin)
#endif
#ifndef SD_MOSI_PIN
#define SD_MOSI_PIN TFT_MOSI  // GPIO11
#endif
#ifndef SD_SCK_PIN
#define SD_SCK_PIN TFT_SCLK   // GPIO12
#endif
#ifndef SD_MISO_PIN
#define SD_MISO_PIN 13        // Native FSPI MISO (external 10k pull-up to 3.3V recommended)
#endif
#ifndef SD_CD_PIN
// Optional Card Detect switch disabled (-1) because SPI MicroSD mode probes via SD.begin()/cardType()
// and frees GPIO42 for TOUCH_INT_PIN without colliding with DevKitC-1 v1.1 RGB LED (GPIO38).
#define SD_CD_PIN -1
#endif
#ifndef SD_SPI_FREQ_HZ
#define SD_SPI_FREQ_HZ 25000000UL  // 25 MHz on native FSPI IOMUX pins
#endif
#ifndef DESKFLOW_S3_SD_CACHE_BYTES
#define DESKFLOW_S3_SD_CACHE_BYTES (64UL * 1024UL)  // 64 KiB PSRAM read/staging cache
#endif

// --- External I2S Audio Output (MAX98357A Class-D Mono Amplifier) ---
// Uses completely free, non-strapping, non-JTAG, non-PSRAM pins:
// AMP_EN=GPIO18 (+100k pull-down to GND), BCLK=GPIO21, LRCLK=GPIO40, DOUT=GPIO41.
#ifndef I2S_AMP_EN_PIN
#define I2S_AMP_EN_PIN 18
#endif
#ifndef I2S_AMP_ACTIVE_HIGH
#define I2S_AMP_ACTIVE_HIGH 1
#endif
#ifndef I2S_BCLK_PIN
#define I2S_BCLK_PIN 21
#endif
#ifndef I2S_LRCLK_PIN
#define I2S_LRCLK_PIN 40
#endif
#ifndef I2S_DOUT_PIN
#define I2S_DOUT_PIN 41
#endif

// --- Power-Loss Early Warning Input (Rev 2.1 Custom PCB Supercap Backup Mux) ---
// TPS2116DRLR ST (open-drain, pulled up to +3V3_MCU via 10k): LOW = switched to supercap backup (V_SCAP).
// Firmware can shed LED ring / TFT backlight / audio amp within milliseconds to stretch supercap hold-up.
#ifndef PWR_FAIL_PIN
#if DESKFLOW_CUSTOM_PCB_REV2_1
#define PWR_FAIL_PIN 38
#else
#define PWR_FAIL_PIN -1
#endif
#endif

// --- Default Audio & Memory Parameters ---
#ifndef DESKFLOW_AUDIO_SAMPLE_RATE
#define DESKFLOW_AUDIO_SAMPLE_RATE 22050UL
#endif
#ifndef DESKFLOW_AUDIO_BITS_PER_SAMPLE
#define DESKFLOW_AUDIO_BITS_PER_SAMPLE 16
#endif
#ifndef DESKFLOW_AUDIO_CHANNELS
#define DESKFLOW_AUDIO_CHANNELS 1
#endif
#ifndef DESKFLOW_AUDIO_DMA_BUF_COUNT
// Internal SRAM DMA ring: 8 x 512 x 2B = 8192 B (~185.8 ms headroom @ 22.05 kHz)
#define DESKFLOW_AUDIO_DMA_BUF_COUNT 8
#endif
#ifndef DESKFLOW_AUDIO_DMA_BUF_LEN
#define DESKFLOW_AUDIO_DMA_BUF_LEN 512
#endif
#ifndef DESKFLOW_S3_AUDIO_RING_BYTES
// PSRAM staging ring for future WAV/MP3 decoding (256 KiB = ~5.9 s @ 22.05 kHz 16-bit mono)
#define DESKFLOW_S3_AUDIO_RING_BYTES (256UL * 1024UL)
#endif

// ============================================================================
// Compile-Time ESP32-S3 N16R8 GPIO Safety & Conflict Enforcement
// ============================================================================
#define DF_S3_IS_MSPI_FLASH_PIN(p)  (((p) >= 26) && ((p) <= 32))
#define DF_S3_IS_OPI_PSRAM_PIN(p)   (((p) >= 33) && ((p) <= 37))
#define DF_S3_IS_USB_PHY_PIN(p)     (((p) == 19) || ((p) == 20))
#define DF_S3_IS_UART0_PIN(p)       (((p) == 43) || ((p) == 44))
#define DF_S3_IS_STRAP_PIN(p)       (((p) == 0) || ((p) == 3) || ((p) == 45) || ((p) == 46))
#define DF_S3_IS_VDD_SPI_IO(p)      (((p) == 47) || ((p) == 48))
#define DF_S3_IS_ADC1_PIN(p)         (((p) >= 1) && ((p) <= 10))
#define DF_S3_IS_JTAG_HIGH_GLITCH(p) ((p) == 39)
// DevKitC-1 v1.1 onboard RGB LED occupies GPIO38; on Rev 2.1 custom PCB GPIO38 is free for PWR_FAIL_PIN.
#define DF_S3_IS_DEVKIT_RGB_V1_1(p)  ((!DESKFLOW_CUSTOM_PCB_REV2_1) && ((p) == 38))

#define DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(p) ( \
    ((p) < 0) || ((p) > 48) || \
    DF_S3_IS_MSPI_FLASH_PIN(p) || \
    DF_S3_IS_OPI_PSRAM_PIN(p) || \
    DF_S3_IS_USB_PHY_PIN(p) || \
    DF_S3_IS_UART0_PIN(p) || \
    DF_S3_IS_STRAP_PIN(p) || \
    DF_S3_IS_VDD_SPI_IO(p) || \
    DF_S3_IS_JTAG_HIGH_GLITCH(p) || \
    DF_S3_IS_DEVKIT_RGB_V1_1(p))

#if DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TFT_CS) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TFT_MOSI) || \
    DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TFT_SCLK) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TFT_DC) || \
    DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TFT_RST)
#error "ESP32-S3 TFT pin collides with MSPI Flash/Octal PSRAM (26-37), USB (19-20), UART0 (43-44), or strapping/1.8V risk pins"
#endif

#if (TFT_BLK >= 0) && DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TFT_BLK)
#error "ESP32-S3 TFT_BLK pin is unsafe"
#endif

#if !DF_S3_IS_ADC1_PIN(PIN_BATTERY)
#error "PIN_BATTERY must use an ESP32-S3 ADC1 channel (GPIO1-GPIO10) to avoid Wi-Fi ADC2 lockouts"
#endif

#if DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(BTN_PLAY) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(BTN_NEXT) || \
    DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(BTN_PREV) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(LED_PIN) || \
    DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(BUZZER_PIN)
#error "ESP32-S3 control/LED/buzzer pin collides with restricted S3 system pins"
#endif

#if DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(SD_CS_PIN) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(SD_MISO_PIN)
#error "ESP32-S3 MicroSD pin collides with restricted S3 system pins (26-37, USB, UART0, strap, 47-48)"
#endif

#if DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(I2S_AMP_EN_PIN) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(I2S_BCLK_PIN) || \
    DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(I2S_LRCLK_PIN) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(I2S_DOUT_PIN)
#error "ESP32-S3 I2S audio pin collides with restricted S3 system pins (26-37, USB, UART0, strap, 47-48)"
#endif

#define DF_S3_CONFLICTS_CORE(p) ( \
    ((p) == TFT_CS) || ((p) == TFT_MOSI) || ((p) == TFT_SCLK) || ((p) == TFT_DC) || ((p) == TFT_RST) || \
    ((TFT_BLK >= 0) && ((p) == TFT_BLK)) || ((p) == PIN_BATTERY) || \
    ((p) == BTN_PLAY) || ((p) == BTN_NEXT) || ((p) == BTN_PREV) || \
    ((p) == LED_PIN) || ((p) == BUZZER_PIN))

#if DF_S3_CONFLICTS_CORE(SD_CS_PIN) || DF_S3_CONFLICTS_CORE(SD_MISO_PIN) || (SD_CS_PIN == SD_MISO_PIN)
#error "ESP32-S3 MicroSD pin conflicts with core peripherals"
#endif

#if DF_S3_CONFLICTS_CORE(I2S_AMP_EN_PIN) || DF_S3_CONFLICTS_CORE(I2S_BCLK_PIN) || \
    DF_S3_CONFLICTS_CORE(I2S_LRCLK_PIN) || DF_S3_CONFLICTS_CORE(I2S_DOUT_PIN)
#error "ESP32-S3 I2S pin conflicts with core peripherals"
#endif

#if (I2S_AMP_EN_PIN == SD_CS_PIN) || (I2S_AMP_EN_PIN == SD_MISO_PIN) || \
    (I2S_BCLK_PIN == SD_CS_PIN) || (I2S_BCLK_PIN == SD_MISO_PIN) || \
    (I2S_LRCLK_PIN == SD_CS_PIN) || (I2S_LRCLK_PIN == SD_MISO_PIN) || \
    (I2S_DOUT_PIN == SD_CS_PIN) || (I2S_DOUT_PIN == SD_MISO_PIN)
#error "ESP32-S3 I2S pin conflicts with MicroSD pin assignments"
#endif

#if (I2S_AMP_EN_PIN == I2S_BCLK_PIN) || (I2S_AMP_EN_PIN == I2S_LRCLK_PIN) || (I2S_AMP_EN_PIN == I2S_DOUT_PIN) || \
    (I2S_BCLK_PIN == I2S_LRCLK_PIN) || (I2S_BCLK_PIN == I2S_DOUT_PIN) || (I2S_LRCLK_PIN == I2S_DOUT_PIN)
#error "Duplicate pin detected inside ESP32-S3 I2S assignments"
#endif

// Verify reserved I2C, Touch INT, and optional SD Card Detect pins do not collide
#if DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(I2C_SDA_PIN) || DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(I2C_SCL_PIN) || \
    DF_S3_CONFLICTS_CORE(I2C_SDA_PIN) || DF_S3_CONFLICTS_CORE(I2C_SCL_PIN) || (I2C_SDA_PIN == I2C_SCL_PIN)
#error "ESP32-S3 I2C pin conflicts with system or core pins"
#endif

#if (TOUCH_INT_PIN >= 0) && (DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(TOUCH_INT_PIN) || DF_S3_CONFLICTS_CORE(TOUCH_INT_PIN) || \
    (TOUCH_INT_PIN == SD_CS_PIN) || (TOUCH_INT_PIN == SD_MISO_PIN) || (TOUCH_INT_PIN == I2S_AMP_EN_PIN) || \
    (TOUCH_INT_PIN == I2S_BCLK_PIN) || (TOUCH_INT_PIN == I2S_LRCLK_PIN) || (TOUCH_INT_PIN == I2S_DOUT_PIN) || \
    (TOUCH_INT_PIN == I2C_SDA_PIN) || (TOUCH_INT_PIN == I2C_SCL_PIN))
#error "ESP32-S3 TOUCH_INT_PIN conflicts with DevKit RGB LED (GPIO38/48), PSRAM, Flash, or peripherals"
#endif

#if (SD_CD_PIN >= 0) && (DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(SD_CD_PIN) || DF_S3_CONFLICTS_CORE(SD_CD_PIN) || \
    (SD_CD_PIN == SD_CS_PIN) || (SD_CD_PIN == SD_MISO_PIN) || (SD_CD_PIN == TOUCH_INT_PIN) || \
    (SD_CD_PIN == I2S_AMP_EN_PIN) || (SD_CD_PIN == I2S_BCLK_PIN) || (SD_CD_PIN == I2S_LRCLK_PIN) || \
    (SD_CD_PIN == I2S_DOUT_PIN) || (SD_CD_PIN == I2C_SDA_PIN) || (SD_CD_PIN == I2C_SCL_PIN))
#error "ESP32-S3 SD_CD_PIN conflicts with reserved system or peripheral pins"
#endif

#if (PWR_FAIL_PIN >= 0) && (DF_S3_PIN_UNSAFE_FOR_PERIPHERAL(PWR_FAIL_PIN) || DF_S3_CONFLICTS_CORE(PWR_FAIL_PIN) || \
    (PWR_FAIL_PIN == SD_CS_PIN) || (PWR_FAIL_PIN == SD_MISO_PIN) || (PWR_FAIL_PIN == TOUCH_INT_PIN) || \
    (PWR_FAIL_PIN == I2S_AMP_EN_PIN) || (PWR_FAIL_PIN == I2S_BCLK_PIN) || (PWR_FAIL_PIN == I2S_LRCLK_PIN) || \
    (PWR_FAIL_PIN == I2S_DOUT_PIN) || (PWR_FAIL_PIN == I2C_SDA_PIN) || (PWR_FAIL_PIN == I2C_SCL_PIN) || \
    ((SD_CD_PIN >= 0) && (PWR_FAIL_PIN == SD_CD_PIN)))
#error "ESP32-S3 PWR_FAIL_PIN conflicts with reserved system or peripheral pins"
#endif

#endif  // DESKFLOW_S3_HARDWARE_CONFIG_H
