#ifndef DESKFLOW_I2S_AUDIO_DRIVER_H
#define DESKFLOW_I2S_AUDIO_DRIVER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "hardware_config.h"

#if defined(__has_include)
#if __has_include(<esp_arduino_version.h>)
#include <esp_arduino_version.h>
#endif
#endif

#if DESKFLOW_ENABLE_AUDIO
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
#include <driver/i2s_std.h>
#else
#include <driver/i2s.h>
#endif
#endif

struct AudioFormatConfig {
  uint32_t sampleRate = DESKFLOW_AUDIO_SAMPLE_RATE;
  uint8_t bitsPerSample = DESKFLOW_AUDIO_BITS_PER_SAMPLE;  // 16, 24, or 32
  uint8_t channels = DESKFLOW_AUDIO_CHANNELS;              // 1 = Mono (MAX98357A)
  uint8_t dmaBufCount = DESKFLOW_AUDIO_DMA_BUF_COUNT;
  uint16_t dmaBufLen = DESKFLOW_AUDIO_DMA_BUF_LEN;         // frames per DMA buffer
};

/**
 * Hardware abstraction layer for classic ESP32 I2S TX + GPIO Matrix routing
 * and external Class-D amplifier enable pin (MAX98357A SD_MODE).
 *
 * Strictly decoupled from UI and Focus Mode logic.
 * Defaults to disabled unless DESKFLOW_ENABLE_AUDIO == 1.
 */
class I2sAudioDriver {
 public:
  I2sAudioDriver() = default;

  bool begin(const AudioFormatConfig& cfg);
  void end();
  bool reconfigure(const AudioFormatConfig& cfg);

  // Non-blocking by default (maxWaitMs = 0) so UI and loop() never stall.
  size_t writeSamples(const void* data, size_t byteCount, uint32_t maxWaitMs = 0);
  size_t writeSilenceFrames(size_t frameCount);

  void setAmplifierEnabled(bool enabled);
  void ensureAmpPinSafeLow();

  bool isInitialized() const { return _initialized; }
  bool isAmplifierEnabled() const { return _ampEnabled; }
  const AudioFormatConfig& config() const { return _config; }

  static AudioFormatConfig sanitizeConfig(const AudioFormatConfig& raw);

 private:
  AudioFormatConfig _config;
  bool _initialized = false;
  bool _ampEnabled = false;

#if DESKFLOW_ENABLE_AUDIO && defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  i2s_chan_handle_t _txHandle = nullptr;
#endif
};

#endif  // DESKFLOW_I2S_AUDIO_DRIVER_H
