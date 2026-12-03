#ifndef DESKFLOW_HARDWARE_CONFIG_H
#define DESKFLOW_HARDWARE_CONFIG_H

// ============================================================================
// DeskFlow Station Hardware Configuration & Expansion Feature Flags
// Target MCU: Classic ESP32-WROOM-32 (NodeMCU / ESP32 DevKit, NOT ESP32-S3)
// ============================================================================

// --- Expansion Feature Flags (all disabled by default until hardware installed) ---
#ifndef DESKFLOW_ENABLE_SDCARD
#define DESKFLOW_ENABLE_SDCARD 0
#endif

#ifndef DESKFLOW_ENABLE_AUDIO
#define DESKFLOW_ENABLE_AUDIO 0
#endif

#ifndef DESKFLOW_ENABLE_EXTERNAL_SPEAKER
#define DESKFLOW_ENABLE_EXTERNAL_SPEAKER 0
#endif

#if DESKFLOW_ENABLE_EXTERNAL_SPEAKER && !DESKFLOW_ENABLE_AUDIO
#error "DESKFLOW_ENABLE_EXTERNAL_SPEAKER=1 requires DESKFLOW_ENABLE_AUDIO=1"
#endif

// --- Existing Verified Hardware Pins (Preserved for Original Station Hardware) ---
// Display: ST7789 240x320 SPI (non-touch, fixed 3.3V backlight)
#ifndef TFT_CS
#define TFT_CS 21
#endif
#ifndef TFT_DC
#define TFT_DC 19
#endif
#ifndef TFT_RST
#define TFT_RST 4
#endif
#ifndef TFT_MOSI
#define TFT_MOSI 23
#endif
#ifndef TFT_SCLK
#define TFT_SCLK 18
#endif

// Sensors, Controls, LED Ring & Buzzer
#ifndef PIN_BATTERY
#define PIN_BATTERY 34  // ADC1_CH6 (input-only, 2:1 voltage divider)
#endif
// TTP223 replaces the original physical PLAY button.
// GPIO35 is input-only and reads the TTP223 OUT signal.
#ifndef TOUCH_PLAY_PIN
#define TOUCH_PLAY_PIN 35
#endif

// Backward-compatible alias for existing PLAY-button references.
#ifndef BTN_PLAY
#define BTN_PLAY TOUCH_PLAY_PIN
#endif
#ifndef BTN_NEXT
#define BTN_NEXT 27
#endif
#ifndef BTN_PREV
#define BTN_PREV 26
#endif
#ifndef LED_PIN
// Verified in khkt.ino: physical 24x WS2812B LED ring data line is GPIO2.
// Note: GPIO12 (MTDI boot strapping pin) is intentionally left unassigned/avoided.
#define LED_PIN 2
#endif
#ifndef NUM_LEDS
#define NUM_LEDS 24
#endif
#ifndef BUZZER_PIN
#define BUZZER_PIN 32
#endif

// --- Reserved MicroSD SPI Expansion Pins (SPI Mode, Shared VSPI Bus) ---
// Proposed MISO GPIO19 conflicts with TFT_DC (GPIO19) -> reassigned to GPIO13.
// CS uses GPIO5 (hardware VSPI CS0; requires external 10k pull-up to 3.3V, no pull-down).
#ifndef SD_CS_PIN
#define SD_CS_PIN 5
#endif
#ifndef SD_SCK_PIN
#define SD_SCK_PIN TFT_SCLK  // GPIO18
#endif
#ifndef SD_MOSI_PIN
#define SD_MOSI_PIN TFT_MOSI  // GPIO23
#endif
#ifndef SD_MISO_PIN
#define SD_MISO_PIN 13  // Non-strapping, supports internal pull-up; replaces conflicting GPIO19
#endif
#ifndef SD_SPI_FREQ_HZ
#define SD_SPI_FREQ_HZ 20000000UL  // 20 MHz conservative shared-SPI clock
#endif

// --- Reserved I2S Audio Output Expansion Pins (MAX98357A Class-D Mono Amp) ---
// Proposed BCLK GPIO26 conflicts with BTN_PREV (GPIO26) -> reassigned to GPIO33.
// Proposed AMP_EN GPIO21 conflicts with TFT_CS (GPIO21) -> reassigned to GPIO17.
#ifndef I2S_BCLK_PIN
#define I2S_BCLK_PIN 33
#endif
#ifndef I2S_LRCLK_PIN
#define I2S_LRCLK_PIN 25
#endif
#ifndef I2S_DOUT_PIN
#define I2S_DOUT_PIN 22
#endif
#ifndef I2S_AMP_EN_PIN
#define I2S_AMP_EN_PIN 17  // Active-HIGH shutdown/enable (SD_MODE); external 100k pull-down recommended
#endif
#ifndef I2S_AMP_ACTIVE_HIGH
#define I2S_AMP_ACTIVE_HIGH 1
#endif

// --- Default Audio Hardware Parameters ---
#ifndef DESKFLOW_AUDIO_SAMPLE_RATE
#define DESKFLOW_AUDIO_SAMPLE_RATE 22050UL
#endif
#ifndef DESKFLOW_AUDIO_BITS_PER_SAMPLE
#define DESKFLOW_AUDIO_BITS_PER_SAMPLE 16
#endif
#ifndef DESKFLOW_AUDIO_CHANNELS
#define DESKFLOW_AUDIO_CHANNELS 1  // Mono output for MAX98357A
#endif
#ifndef DESKFLOW_AUDIO_DMA_BUF_COUNT
#define DESKFLOW_AUDIO_DMA_BUF_COUNT 6
#endif
#ifndef DESKFLOW_AUDIO_DMA_BUF_LEN
#define DESKFLOW_AUDIO_DMA_BUF_LEN 256
#endif

// --- Compile-Time ESP32-WROOM-32 GPIO Safety & Conflict Checks ---
#define DF_IS_FLASH_PIN(p) (((p) >= 6) && ((p) <= 11))
#define DF_IS_UART0_PIN(p) (((p) == 1) || ((p) == 3))
#define DF_IS_INPUT_ONLY(p) (((p) >= 34) && ((p) <= 39))
#define DF_IS_BOOT_RISK_PIN(p) (((p) == 0) || ((p) == 12) || ((p) == 15))

#if DF_IS_FLASH_PIN(SD_CS_PIN) || DF_IS_FLASH_PIN(SD_SCK_PIN) || DF_IS_FLASH_PIN(SD_MOSI_PIN) || DF_IS_FLASH_PIN(SD_MISO_PIN)
#error "MicroSD SPI pin must not use ESP32 internal SPI flash pins (GPIO6-GPIO11)"
#endif

#if DF_IS_FLASH_PIN(I2S_BCLK_PIN) || DF_IS_FLASH_PIN(I2S_LRCLK_PIN) || DF_IS_FLASH_PIN(I2S_DOUT_PIN) || DF_IS_FLASH_PIN(I2S_AMP_EN_PIN)
#error "I2S pin must not use ESP32 internal SPI flash pins (GPIO6-GPIO11)"
#endif

#if DF_IS_UART0_PIN(SD_CS_PIN) || DF_IS_UART0_PIN(SD_MISO_PIN) || DF_IS_UART0_PIN(I2S_BCLK_PIN) || DF_IS_UART0_PIN(I2S_LRCLK_PIN) || DF_IS_UART0_PIN(I2S_DOUT_PIN) || DF_IS_UART0_PIN(I2S_AMP_EN_PIN)
#error "Expansion pin must not collide with USB Serial UART0 (GPIO1/GPIO3)"
#endif

#if DF_IS_INPUT_ONLY(SD_CS_PIN) || DF_IS_INPUT_ONLY(SD_SCK_PIN) || DF_IS_INPUT_ONLY(SD_MOSI_PIN)
#error "SD output signals (CS, SCK, MOSI) cannot be assigned to input-only GPIO34-GPIO39"
#endif

#if DF_IS_INPUT_ONLY(I2S_BCLK_PIN) || DF_IS_INPUT_ONLY(I2S_LRCLK_PIN) || DF_IS_INPUT_ONLY(I2S_DOUT_PIN) || DF_IS_INPUT_ONLY(I2S_AMP_EN_PIN)
#error "I2S output signals cannot be assigned to input-only GPIO34-GPIO39"
#endif

#if DF_IS_BOOT_RISK_PIN(SD_CS_PIN) || DF_IS_BOOT_RISK_PIN(SD_MISO_PIN) || DF_IS_BOOT_RISK_PIN(I2S_BCLK_PIN) || DF_IS_BOOT_RISK_PIN(I2S_LRCLK_PIN) || DF_IS_BOOT_RISK_PIN(I2S_DOUT_PIN) || DF_IS_BOOT_RISK_PIN(I2S_AMP_EN_PIN)
#error "Expansion pin must not use restricted boot strapping pins (GPIO0, GPIO12, GPIO15)"
#endif

// Verify expansion GPIOs do not collide with existing TFT, Buttons, LED, Buzzer, or Battery ADC
#define DF_CONFLICTS_EXISTING(p) ( \
    ((p) == TFT_CS) || ((p) == TFT_DC) || ((p) == TFT_RST) || \
    ((p) == BTN_PLAY) || ((p) == BTN_NEXT) || ((p) == BTN_PREV) || \
    ((p) == LED_PIN) || ((p) == BUZZER_PIN) || ((p) == PIN_BATTERY))

#if DF_CONFLICTS_EXISTING(SD_CS_PIN) || DF_CONFLICTS_EXISTING(SD_MISO_PIN) || \
    (SD_CS_PIN == TFT_SCLK) || (SD_CS_PIN == TFT_MOSI) || \
    (SD_MISO_PIN == TFT_SCLK) || (SD_MISO_PIN == TFT_MOSI) || (SD_CS_PIN == SD_MISO_PIN)
#error "MicroSD pin conflicts with existing Station GPIO assignments"
#endif

#if DF_CONFLICTS_EXISTING(I2S_BCLK_PIN) || DF_CONFLICTS_EXISTING(I2S_LRCLK_PIN) || \
    DF_CONFLICTS_EXISTING(I2S_DOUT_PIN) || DF_CONFLICTS_EXISTING(I2S_AMP_EN_PIN) || \
    (I2S_BCLK_PIN == TFT_SCLK) || (I2S_BCLK_PIN == TFT_MOSI) || \
    (I2S_LRCLK_PIN == TFT_SCLK) || (I2S_LRCLK_PIN == TFT_MOSI) || \
    (I2S_DOUT_PIN == TFT_SCLK) || (I2S_DOUT_PIN == TFT_MOSI) || \
    (I2S_AMP_EN_PIN == TFT_SCLK) || (I2S_AMP_EN_PIN == TFT_MOSI)
#error "I2S pin conflicts with existing Station GPIO assignments"
#endif

#if (I2S_BCLK_PIN == SD_CS_PIN) || (I2S_BCLK_PIN == SD_MISO_PIN) || \
    (I2S_LRCLK_PIN == SD_CS_PIN) || (I2S_LRCLK_PIN == SD_MISO_PIN) || \
    (I2S_DOUT_PIN == SD_CS_PIN) || (I2S_DOUT_PIN == SD_MISO_PIN) || \
    (I2S_AMP_EN_PIN == SD_CS_PIN) || (I2S_AMP_EN_PIN == SD_MISO_PIN)
#error "I2S pin conflicts with MicroSD pin assignments"
#endif

#if (I2S_BCLK_PIN == I2S_LRCLK_PIN) || (I2S_BCLK_PIN == I2S_DOUT_PIN) || (I2S_BCLK_PIN == I2S_AMP_EN_PIN) || \
    (I2S_LRCLK_PIN == I2S_DOUT_PIN) || (I2S_LRCLK_PIN == I2S_AMP_EN_PIN) || (I2S_DOUT_PIN == I2S_AMP_EN_PIN)
#error "Duplicate pin detected inside I2S pin assignments"
#endif

#endif  // DESKFLOW_HARDWARE_CONFIG_H
