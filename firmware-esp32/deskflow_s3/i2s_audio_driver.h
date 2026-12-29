#ifndef DESKFLOW_I2S_AUDIO_DRIVER_H
#define DESKFLOW_I2S_AUDIO_DRIVER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "s3_hardware_config.h"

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
  uint8_t bitsPerSample = DESKFLOW_AUDIO_BITS_PER_SAMPLE;
  uint8_t channels = DESKFLOW_AUDIO_CHANNELS;
  uint8_t dmaBufCount = DESKFLOW_AUDIO_DMA_BUF_COUNT;
  uint16_t dmaBufLen = DESKFLOW_AUDIO_DMA_BUF_LEN;
};

/**
 * ESP32-S3 I2S TX + GPIO Matrix driver targeting external MAX98357A Class-D amplifier.
 * Internal DMA rings live in Internal SRAM; PSRAM staging happens in AudioManager.
 */
class I2sAudioDriver {
 public:
  I2sAudioDriver() = default;

  bool begin(const AudioFormatConfig& cfg);
  void end();
  bool reconfigure(const AudioFormatConfig& cfg);

  size_t writeSamples(const void* data, size_t byteCount, uint32_t maxWaitMs = 0);
  size_t writeSilenceFrames(size_t frameCount);

  void setAmplifierEnabled(bool enabled);
  void ensureAmpPinSafeLow();

  bool isInitialized() const { return _initialized; }
  bool isAmplifierEnabled() const { return _ampEnabled; }
  const AudioFormatConfig& config() const { return _config; }
  uint32_t dmaUnderrunCount() const { return _underrunCount; }
  uint32_t dmaSentCount() const { return _dmaSentCount; }
  bool dmaUnderrunCallbackArmed() const { return _underrunCallbackArmed; }

  static AudioFormatConfig sanitizeConfig(const AudioFormatConfig& raw);

 private:
#if DESKFLOW_ENABLE_AUDIO && defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  static bool IRAM_ATTR onDmaSent(i2s_chan_handle_t handle, i2s_event_data_t* event, void* userCtx);
#endif

  AudioFormatConfig _config;
  bool _initialized = false;
  bool _ampEnabled = false;
  volatile uint32_t _queuedBytes = 0;
  volatile uint32_t _underrunCount = 0;
  volatile uint32_t _dmaSentCount = 0;
  bool _underrunCallbackArmed = false;

#if DESKFLOW_ENABLE_AUDIO && defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  i2s_chan_handle_t _txHandle = nullptr;
#endif
};

#endif  // DESKFLOW_I2S_AUDIO_DRIVER_H
