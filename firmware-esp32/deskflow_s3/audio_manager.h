#ifndef DESKFLOW_AUDIO_MANAGER_H
#define DESKFLOW_AUDIO_MANAGER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "i2s_audio_driver.h"
#include "memory_manager.h"

enum class AudioPowerState : uint8_t {
  Disabled = 0,
  Idle = 1,
  WarmingUp = 2,
  Ready = 3,
  ShuttingDown = 4,
  Fault = 5
};

/**
 * ESP32-S3 AudioManager with muted Class-D sequencing, PSRAM PCM ring staging,
 * and Internal SRAM DMA bounce transfer for glitch-free playback alongside Wi-Fi.
 */
class AudioManager {
 public:
  static constexpr size_t DMA_BOUNCE_SAMPLES = 512;  // 1,024 B Internal DMA SRAM

  explicit AudioManager(I2sAudioDriver& driver);
  ~AudioManager();

  bool begin(const AudioFormatConfig& cfg = AudioFormatConfig{});
  void end();
  void update();
  bool finishPlayback();

  bool requestSpeakerEnable(bool enable);
  bool setFormat(uint32_t sampleRate, uint8_t bitsPerSample = 16, uint8_t channels = 1);

  void setVolumePercent(uint8_t volumePct);
  uint8_t volumePercent() const { return _volumePct; }

  // Direct non-blocking PCM16 submission via internal SRAM bounce chunk
  size_t submitPcm16(const int16_t* samples, size_t sampleCount);

  // Stage larger PCM blocks into PSRAM ring buffer; drained cleanly via bounce chunk
  size_t enqueueRingPcm16(const int16_t* samples, size_t sampleCount);
  size_t ringBufferedSamples() const { return _ringCount; }
  size_t ringCapacitySamples() const { return _ringCapacitySamples; }
  void clearRing();

  AudioPowerState powerState() const { return _powerState; }
  bool isReady() const { return _powerState == AudioPowerState::Ready; }
  bool isSpeakerEnabled() const { return _driver.isAmplifierEnabled(); }
  uint32_t dmaUnderrunCount() const { return _driver.dmaUnderrunCount(); }
  bool dmaUnderrunCallbackArmed() const { return _driver.dmaUnderrunCallbackArmed(); }

  static const char* powerStateName(AudioPowerState state);

 private:
  void allocateBuffers();
  void releaseBuffers();
  void enterFault();
  size_t drainRingToDma();

  I2sAudioDriver& _driver;
  AudioFormatConfig _format;
  AudioPowerState _powerState = AudioPowerState::Disabled;
  unsigned long _stateEnteredMs = 0;
  uint8_t _volumePct = 70;

  int16_t* _pcmRing = nullptr;
  size_t _ringCapacitySamples = 0;
  size_t _ringHead = 0;
  size_t _ringTail = 0;
  size_t _ringCount = 0;

  bool _finishWhenEmpty = false;
  int16_t* _dmaBounce = nullptr;  // Internal DMA SRAM bounce chunk
};

#endif  // DESKFLOW_AUDIO_MANAGER_H
