#ifndef DESKFLOW_AUDIO_MANAGER_H
#define DESKFLOW_AUDIO_MANAGER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "i2s_audio_driver.h"
#include "memory_manager.h"

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#endif

enum class AudioPowerState : uint8_t {
  Disabled = 0,
  Idle = 1,
  WarmingUp = 2,
  Ready = 3,
  ShuttingDown = 4,
  Fault = 5
};

/**
 * Extensible audio source registry for I2S ownership arbitration.
 * Future sources (MicroSD, custom Android Wi-Fi Audio, DLNA/UPnP) integrate
 * cleanly via acquireSource()/releaseSource() without rewriting the driver.
 */
enum class AudioSource : uint8_t {
  None = 0,
  SystemTone = 1,
  AirPlay = 2,
  LocalStorage = 3,
  AndroidWifiAudio = 4,
  DlnaUpnp = 5
};

struct AudioDiagnostics {
  AudioSource activeSource = AudioSource::None;
  AudioPowerState powerState = AudioPowerState::Disabled;
  uint32_t sampleRate = DESKFLOW_AUDIO_SAMPLE_RATE;
  uint8_t channels = DESKFLOW_AUDIO_CHANNELS;
  uint8_t volumePct = 0;
  uint8_t safeVolumeCapPct = 100;
  size_t ringBufferedSamples = 0;
  size_t ringCapacitySamples = 0;
  uint32_t ringOverruns = 0;
  uint32_t ringUnderruns = 0;
  uint32_t dmaUnderruns = 0;
  uint32_t framesWritten = 0;
  uint32_t lockTimeouts = 0;
  uint32_t stopTaskTimeouts = 0;
  uint32_t outputTaskStackHighWaterBytes = 0;
  bool speakerEnabled = false;
  bool outputTaskRunning = false;
};

/**
 * ESP32-S3 AudioManager with muted Class-D sequencing, multi-source I2S
 * ownership arbitration, PSRAM PCM ring staging, dedicated FreeRTOS streaming
 * task (isolated from display SPI flushes), and Internal SRAM DMA bounce
 * transfer for glitch-free playback alongside Wi-Fi.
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

  // Legacy single-source enable/format helpers (used by SystemTone & host tests)
  bool requestSpeakerEnable(bool enable);
  bool setFormat(uint32_t sampleRate, uint8_t bitsPerSample = 16, uint8_t channels = 1);

  // Multi-source ownership arbitration & streaming control
  bool acquireSource(AudioSource source,
                     uint32_t sampleRate,
                     uint8_t bitsPerSample = 16,
                     uint8_t channels = 1,
                     bool allowPreempt = false,
                     uint8_t dmaBufCount = DESKFLOW_AUDIO_DMA_BUF_COUNT);
  void releaseSource(AudioSource source);
  AudioSource activeSource() const { return _activeSource; }
  bool isSourceActive(AudioSource source) const { return _activeSource == source; }
  void flushStream(AudioSource source);
  void setStreamPaused(AudioSource source, bool paused);

  void setVolumePercent(uint8_t volumePct);
  uint8_t volumePercent() const { return _volumePct; }
  void setSafeVolumeCapPercent(uint8_t maxPct);
  uint8_t safeVolumeCapPercent() const { return _safeVolumeCapPct; }
  void setToneVolumePercent(uint8_t volumePct, uint8_t safeCapPct = DESKFLOW_TONE_MAX_VOLUME_PCT);
  uint8_t toneVolumePercent() const { return _toneVolumePct; }
  uint8_t toneSafeVolumeCapPercent() const { return _toneSafeCapPct; }
  void setMuted(bool muted);
  bool isMuted() const { return _muted; }
  uint8_t effectiveVolumePercent() const;

  // Non-blocking soft-enveloped synthesized tone (alarms, Morse, MIDI, UI feedback)
  bool startTone(uint16_t frequencyHz, bool preemptStreaming = false);
  void stopTone();
  void stopAllAudio();
  bool isToneActive() const { return _toneActive; }

  // Direct non-blocking PCM16 submission via internal SRAM bounce chunk
  size_t submitPcm16(const int16_t* samples, size_t sampleCount);

  // Stage larger PCM blocks into PSRAM ring buffer; drained cleanly via bounce chunk
  size_t enqueueRingPcm16(const int16_t* samples, size_t sampleCount);

  // Thread-safe stereo-to-mono downmix into PSRAM ring for mono MAX98357A
  size_t enqueueStereoDownmixPcm16(AudioSource source,
                                   const int16_t* stereoSamples,
                                   size_t stereoFrameCount);

  size_t ringBufferedSamples() const;
  size_t ringCapacitySamples() const { return _ringCapacitySamples; }
  void clearRing();

  AudioPowerState powerState() const { return _powerState; }
  bool isReady() const { return _powerState == AudioPowerState::Ready; }
  bool isSpeakerEnabled() const { return _driver.isAmplifierEnabled(); }
  uint32_t dmaUnderrunCount() const { return _driver.dmaUnderrunCount(); }
  bool dmaUnderrunCallbackArmed() const { return _driver.dmaUnderrunCallbackArmed(); }
  AudioDiagnostics diagnostics() const;

  static const char* powerStateName(AudioPowerState state);
  static const char* sourceName(AudioSource source);
  static bool isStreamingSource(AudioSource source);

 private:
  static constexpr uint32_t DEFAULT_LOCK_TIMEOUT_MS = 250UL;

  void allocateBuffers();
  void releaseBuffers();
  void enterFault();
  size_t drainRingToDma();
  size_t drainToneToDma();
  bool lockState(uint32_t timeoutMs = DEFAULT_LOCK_TIMEOUT_MS) const;
  void unlockState() const;
  void startOutputTaskLocked();
  bool stopOutputTask();
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  static void outputTaskEntry(void* arg);
  void outputTaskLoop();
#endif

  I2sAudioDriver& _driver;
  AudioFormatConfig _format;
  AudioFormatConfig _defaultFormat;
  AudioPowerState _powerState = AudioPowerState::Disabled;
  AudioSource _activeSource = AudioSource::None;
  unsigned long _stateEnteredMs = 0;
  uint8_t _volumePct = 70;
  uint8_t _safeVolumeCapPct = 100;
  uint8_t _toneVolumePct = 70;
  uint8_t _toneSafeCapPct = 100;
  bool _muted = false;
  bool _toneActive = false;
  bool _toneStopping = false;
  uint16_t _toneFrequencyHz = 0;
  float _tonePhase = 0.0f;
  float _toneEnvelope = 0.0f;
  unsigned long _toneIdleSinceMs = 0;

  int16_t* _pcmRing = nullptr;
  size_t _ringCapacitySamples = 0;
  size_t _ringHead = 0;
  size_t _ringTail = 0;
  size_t _ringCount = 0;

  bool _finishWhenEmpty = false;
  volatile bool _streamPaused = false;
  uint32_t _ringOverruns = 0;
  uint32_t _ringUnderruns = 0;
  uint32_t _framesWritten = 0;
  mutable uint32_t _lockTimeouts = 0;
  uint32_t _stopTaskTimeouts = 0;
  int16_t* _dmaBounce = nullptr;  // Internal DMA SRAM bounce chunk

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  mutable SemaphoreHandle_t _mutex = nullptr;
  TaskHandle_t _outputTask = nullptr;
  volatile bool _outputTaskStop = false;
#endif
};

#endif  // DESKFLOW_AUDIO_MANAGER_H
