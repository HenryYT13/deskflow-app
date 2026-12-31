#ifndef DESKFLOW_AUDIO_MANAGER_H
#define DESKFLOW_AUDIO_MANAGER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "i2s_audio_driver.h"

enum class AudioPowerState : uint8_t {
  Disabled = 0,
  Idle = 1,
  WarmingUp = 2,
  Ready = 3,
  ShuttingDown = 4,
  Fault = 5
};

/**
 * High-level Audio Manager coordinating I2S DMA driver lifecycle,
 * pop-free Class-D amplifier enable sequencing, and PCM gain scaling.
 *
 * Strictly non-blocking; call update() from loop().
 * External speaker remains disabled by default until explicitly enabled.
 */
class AudioManager {
 public:
  explicit AudioManager(I2sAudioDriver& driver);

  bool begin(const AudioFormatConfig& cfg = AudioFormatConfig{});
  void end();
  void update();  // Non-blocking pop-free power state machine

  bool requestSpeakerEnable(bool enable);
  bool setFormat(uint32_t sampleRate, uint8_t bitsPerSample = 16, uint8_t channels = 1);

  void setVolumePercent(uint8_t volumePct);
  uint8_t volumePercent() const { return _volumePct; }
  void setMuted(bool muted);
  bool isMuted() const { return _muted; }

  // Non-blocking synthesized tone support for unified audio output on MAX98357A
  bool startTone(uint16_t frequencyHz);
  void stopTone();
  bool isToneActive() const { return _toneActive; }

  // Non-blocking PCM sample submission (returns bytes accepted by DMA).
  size_t submitPcm16(const int16_t* samples, size_t sampleCount);

  AudioPowerState powerState() const { return _powerState; }
  bool isReady() const { return _powerState == AudioPowerState::Ready; }
  bool isSpeakerEnabled() const { return _driver.isAmplifierEnabled(); }

  static const char* powerStateName(AudioPowerState state);

 private:
  size_t drainToneToDma();

  I2sAudioDriver& _driver;
  AudioFormatConfig _format;
  AudioPowerState _powerState = AudioPowerState::Disabled;
  unsigned long _stateEnteredMs = 0;
  uint8_t _volumePct = 70;
  bool _muted = false;
  bool _toneActive = false;
  bool _toneStopping = false;
  uint16_t _toneFrequencyHz = 0;
  float _tonePhase = 0.0f;
  float _toneEnvelope = 0.0f;
  unsigned long _toneIdleSinceMs = 0;
};

#endif  // DESKFLOW_AUDIO_MANAGER_H
