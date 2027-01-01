#include "audio_manager.h"
#include <math.h>
#include <string.h>

namespace {
constexpr float DESKFLOW_TWO_PI = 6.28318530717958647692f;
constexpr float TONE_PEAK_GAIN = 0.62f;
constexpr size_t TONE_CHUNK_SAMPLES = 256;
constexpr unsigned long TONE_IDLE_SHUTDOWN_MS = 650UL;
constexpr unsigned long AMP_WARMUP_MS = 20UL;
constexpr size_t FALLBACK_RING_SAMPLES = 2048;
constexpr size_t MAX_DMA_WRITES_PER_UPDATE = 8;
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
constexpr unsigned long STREAM_IDLE_MUTE_MS = 400UL;
constexpr uint32_t STREAM_I2S_WRITE_TIMEOUT_MS = 25UL;
constexpr uint32_t OUTPUT_TASK_STACK_BYTES = 4096UL;
constexpr uint32_t OUTPUT_TASK_PRIORITY = 4;  // Above Arduino loopTask (prio 1)
#endif
}

AudioManager::AudioManager(I2sAudioDriver& driver) : _driver(driver) {}

AudioManager::~AudioManager() {
  end();
}

const char* AudioManager::powerStateName(AudioPowerState state) {
  switch (state) {
    case AudioPowerState::Disabled:     return "disabled";
    case AudioPowerState::Idle:         return "idle";
    case AudioPowerState::WarmingUp:    return "warming_up";
    case AudioPowerState::Ready:        return "ready";
    case AudioPowerState::ShuttingDown: return "shutting_down";
    case AudioPowerState::Fault:        return "fault";
    default:                            return "unknown";
  }
}

const char* AudioManager::sourceName(AudioSource source) {
  switch (source) {
    case AudioSource::None:             return "none";
    case AudioSource::SystemTone:       return "system_tone";
    case AudioSource::AirPlay:          return "airplay";
    case AudioSource::LocalStorage:     return "local_storage";
    case AudioSource::AndroidWifiAudio: return "android_wifi_audio";
    case AudioSource::DlnaUpnp:         return "dlna_upnp";
    default:                            return "unknown";
  }
}

bool AudioManager::isStreamingSource(AudioSource source) {
  return source == AudioSource::AirPlay ||
         source == AudioSource::LocalStorage ||
         source == AudioSource::AndroidWifiAudio ||
         source == AudioSource::DlnaUpnp;
}

bool AudioManager::lockState(uint32_t timeoutMs) const {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex != nullptr) {
    if (xSemaphoreTakeRecursive(_mutex, pdMS_TO_TICKS(timeoutMs)) != pdTRUE) {
      ++_lockTimeouts;
      return false;
    }
  }
#else
  (void)timeoutMs;
#endif
  return true;
}

void AudioManager::unlockState() const {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex != nullptr) {
    xSemaphoreGiveRecursive(_mutex);
  }
#endif
}

void AudioManager::allocateBuffers() {
#if DESKFLOW_ENABLE_AUDIO
  if (_dmaBounce == nullptr) {
    _dmaBounce = static_cast<int16_t*>(
        MemoryManager::allocateInternal(
            DMA_BOUNCE_SAMPLES * sizeof(int16_t), true, "audio_dma_bounce"));
  }
  if (_pcmRing == nullptr) {
    if (MemoryManager::isPSRAMAvailable()) {
      _pcmRing = static_cast<int16_t*>(
          MemoryManager::allocatePSRAM(DESKFLOW_S3_AUDIO_RING_BYTES, false, "audio_psram_ring"));
      if (_pcmRing) _ringCapacitySamples = DESKFLOW_S3_AUDIO_RING_BYTES / sizeof(int16_t);
    }
    if (!_pcmRing) {
      _pcmRing = static_cast<int16_t*>(MemoryManager::allocateInternal(
          FALLBACK_RING_SAMPLES * sizeof(int16_t), false, "audio_sram_ring"));
      if (_pcmRing) _ringCapacitySamples = FALLBACK_RING_SAMPLES;
    }
  }
  clearRing();
#endif
}

void AudioManager::releaseBuffers() {
  _toneActive = false;
  _toneStopping = false;
  _toneFrequencyHz = 0;
  _tonePhase = 0.0f;
  _toneEnvelope = 0.0f;
  _toneIdleSinceMs = 0;
  clearRing();
  if (_pcmRing != nullptr) {
    MemoryManager::free(_pcmRing);
    _pcmRing = nullptr;
  }
  _ringCapacitySamples = 0;
  if (_dmaBounce != nullptr) {
    MemoryManager::free(_dmaBounce);
    _dmaBounce = nullptr;
  }
}

void AudioManager::clearRing() {
  _finishWhenEmpty = false;
  _ringHead = 0;
  _ringTail = 0;
  _ringCount = 0;
}

size_t AudioManager::ringBufferedSamples() const {
  if (!lockState()) return _ringCount;
  const size_t n = _ringCount;
  unlockState();
  return n;
}

bool AudioManager::begin(const AudioFormatConfig& cfg) {
  end();
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex == nullptr) {
    _mutex = xSemaphoreCreateRecursiveMutex();
  }
#endif
  _format = I2sAudioDriver::sanitizeConfig(cfg);
  _defaultFormat = _format;
  _activeSource = AudioSource::None;
  _streamPaused = false;
  _ringOverruns = 0;
  _ringUnderruns = 0;
  _framesWritten = 0;
#if DESKFLOW_ENABLE_AUDIO && DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  allocateBuffers();
  if (!_dmaBounce || !_pcmRing) {
    enterFault();
    releaseBuffers();
    return false;
  }
  _powerState = AudioPowerState::Idle;
  return true;
#else
  return false;
#endif
}

bool AudioManager::stopOutputTask() {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_outputTask != nullptr) {
    _outputTaskStop = true;
    // Cooperatively wait for df_audio_tx to finish its current bounded I2S write
    // (STREAM_I2S_WRITE_TIMEOUT_MS = 25ms) and release _mutex cleanly.
    // Never forcibly vTaskDelete() while the task could still hold _mutex
    // (which would permanently deadlock loopTask).
    for (int i = 0; i < 150 && _outputTask != nullptr; ++i) {
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (_outputTask != nullptr) {
      ++_stopTaskTimeouts;
      return false;
    }
    _outputTaskStop = false;
  }
#endif
  return true;
}

void AudioManager::startOutputTaskLocked() {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_outputTask != nullptr) return;
  _outputTaskStop = false;
  // Pin to Core 1 (same core as loopTask prio 1) at higher priority so I2S DMA
  // preempts TFT SPI flushes while keeping Core 0 free for Wi-Fi / LWIP / RTP.
  xTaskCreatePinnedToCore(&AudioManager::outputTaskEntry,
                          "df_audio_tx",
                          OUTPUT_TASK_STACK_BYTES,
                          this,
                          OUTPUT_TASK_PRIORITY,
                          &_outputTask,
                          1);
#endif
}

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
void AudioManager::outputTaskEntry(void* arg) {
  auto* self = static_cast<AudioManager*>(arg);
  if (self != nullptr) {
    self->outputTaskLoop();
    const bool locked = self->lockState(500);
    if (self->_outputTask == xTaskGetCurrentTaskHandle()) {
      self->_outputTask = nullptr;
    }
    if (locked) {
      self->unlockState();
    }
  }
  vTaskDelete(nullptr);
}

void AudioManager::outputTaskLoop() {
  unsigned long emptySinceMs = 0;
  bool ampWarmed = false;
  unsigned long warmupStartMs = millis();
  uint32_t rampPos = 0;
  const uint32_t rampTotal = (_format.sampleRate >= 8000) ? (_format.sampleRate / 4) : 4000;  // 250 ms soft-start

  while (!_outputTaskStop) {
    size_t count = 0;
    uint8_t effVol = 0;
    uint8_t channels = 1;
    bool paused = false;
    bool isToneMode = false;
    bool toneShouldShutdown = false;

    if (!lockState()) {
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }
    const AudioSource src = _activeSource;
    const bool streaming = isStreamingSource(src);
    const bool systemTone = (src == AudioSource::SystemTone);
    const bool active = (streaming || systemTone) &&
                        (_powerState == AudioPowerState::WarmingUp ||
                         _powerState == AudioPowerState::Ready ||
                         _powerState == AudioPowerState::ShuttingDown);
    paused = _streamPaused;
    channels = _format.channels;
    effVol = effectiveVolumePercent();
    isToneMode = systemTone;

    if (active && !ampWarmed) {
      // Stabilize I2S clocks with silence before enabling MAX98357A so short tones
      // (Morse dots, Mini-Piano notes, buzz pulses) never lose their attack while amp=0.
      if (millis() - warmupStartMs >= AMP_WARMUP_MS) {
        if (!_muted) {
          _driver.setAmplifierEnabled(true);
        }
        ampWarmed = true;
        rampPos = 0;
      }
      if (!ampWarmed) {
        unlockState();
        if (_dmaBounce != nullptr) {
          memset(_dmaBounce, 0, TONE_CHUNK_SAMPLES * sizeof(int16_t));
          _driver.writeSamples(_dmaBounce, TONE_CHUNK_SAMPLES * sizeof(int16_t), STREAM_I2S_WRITE_TIMEOUT_MS);
        } else {
          vTaskDelay(pdMS_TO_TICKS(4));
        }
        continue;
      }
    }

    if (active && streaming && !paused && _pcmRing != nullptr && _dmaBounce != nullptr && _ringCount >= channels) {
      count = (_ringCount < DMA_BOUNCE_SAMPLES) ? _ringCount : DMA_BOUNCE_SAMPLES;
      count -= (count % channels);
      for (size_t i = 0; i < count; ++i) {
        int32_t s = static_cast<int32_t>(_pcmRing[_ringTail]) * effVol / 100;
        if (rampPos < rampTotal) {
          s = static_cast<int32_t>((static_cast<int64_t>(s) * rampPos) / rampTotal);
          ++rampPos;
        }
        if (s > 32767) s = 32767;
        else if (s < -32768) s = -32768;
        _dmaBounce[i] = static_cast<int16_t>(s);
        _ringTail = (_ringTail + 1) % _ringCapacitySamples;
      }
      _ringCount -= count;
      if (_powerState == AudioPowerState::WarmingUp) {
        _powerState = AudioPowerState::Ready;
      }
    } else if (active && systemTone && _dmaBounce != nullptr) {
      if ((_toneActive || _toneStopping) && _format.bitsPerSample == 16 && _format.channels == 1) {
        const float sr = (_format.sampleRate >= 8000) ? static_cast<float>(_format.sampleRate) : 22050.0f;
        const float phaseStep = DESKFLOW_TWO_PI * static_cast<float>(_toneFrequencyHz) / sr;
        const float rampStep = 1.0f / (sr * 0.004f);  // 4 ms linear attack/release
        const float peak = 32767.0f * TONE_PEAK_GAIN;
        const size_t n = (TONE_CHUNK_SAMPLES < DMA_BOUNCE_SAMPLES) ? TONE_CHUNK_SAMPLES : DMA_BOUNCE_SAMPLES;
        for (size_t i = 0; i < n; ++i) {
          if (_toneStopping) {
            _toneEnvelope -= rampStep;
            if (_toneEnvelope <= 0.0f) {
              _toneEnvelope = 0.0f;
              _toneActive = false;
              _toneStopping = false;
              _toneFrequencyHz = 0;
              _toneIdleSinceMs = millis();
            }
          } else if (_toneActive && _toneEnvelope < 1.0f) {
            _toneEnvelope += rampStep;
            if (_toneEnvelope > 1.0f) _toneEnvelope = 1.0f;
          }
          int16_t raw = 0;
          if (_toneEnvelope > 0.0f && _toneFrequencyHz > 0) {
            raw = static_cast<int16_t>(sinf(_tonePhase) * peak * _toneEnvelope);
            _tonePhase += phaseStep;
            if (_tonePhase >= DESKFLOW_TWO_PI) _tonePhase -= DESKFLOW_TWO_PI;
          }
          _dmaBounce[i] = static_cast<int16_t>((int32_t(raw) * effVol) / 100);
        }
        count = n;
        if (_powerState == AudioPowerState::WarmingUp || _powerState == AudioPowerState::ShuttingDown) {
          _powerState = AudioPowerState::Ready;
        }
      } else if (_pcmRing != nullptr && _ringCount >= channels) {
        count = (_ringCount < DMA_BOUNCE_SAMPLES) ? _ringCount : DMA_BOUNCE_SAMPLES;
        count -= (count % channels);
        for (size_t i = 0; i < count; ++i) {
          _dmaBounce[i] = static_cast<int16_t>((int32_t(_pcmRing[_ringTail]) * effVol) / 100);
          _ringTail = (_ringTail + 1) % _ringCapacitySamples;
        }
        _ringCount -= count;
        if (_powerState == AudioPowerState::WarmingUp) {
          _powerState = AudioPowerState::Ready;
        }
      } else {
        const unsigned long now = millis();
        if (_powerState == AudioPowerState::Ready &&
            ((_finishWhenEmpty && _ringCount == 0) ||
             (!_toneActive && !_toneStopping && _toneIdleSinceMs != 0 && _ringCount == 0 &&
              (now - _toneIdleSinceMs >= TONE_IDLE_SHUTDOWN_MS)))) {
          _toneIdleSinceMs = 0;
          _powerState = AudioPowerState::ShuttingDown;
          _stateEnteredMs = now;
        } else if (_powerState == AudioPowerState::ShuttingDown) {
          const uint32_t frames = uint32_t(_format.dmaBufCount) * _format.dmaBufLen;
          const uint32_t drainMs = (1000UL * frames + _format.sampleRate - 1) / _format.sampleRate + 1;
          if (now - _stateEnteredMs >= drainMs) {
            toneShouldShutdown = true;
          }
        }
      }
    }
    unlockState();

    if (toneShouldShutdown) {
      if (!lockState()) {
        vTaskDelay(pdMS_TO_TICKS(5));
        continue;
      }
      if (_activeSource == AudioSource::SystemTone && _powerState == AudioPowerState::ShuttingDown &&
          !_toneActive && !_toneStopping && _ringCount == 0) {
        _driver.end();
        clearRing();
        _activeSource = AudioSource::None;
        _format = _defaultFormat;
        if (_powerState != AudioPowerState::Fault && _dmaBounce && _pcmRing) {
          _powerState = AudioPowerState::Idle;
        }
        if (_outputTask == xTaskGetCurrentTaskHandle()) {
          _outputTask = nullptr;
        }
        unlockState();
        break;
      }
      unlockState();
      continue;
    }

    if (!active) {
      rampPos = 0;
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    if (count > 0) {
      emptySinceMs = 0;
      if (!ampWarmed && _dmaBounce != nullptr) {
        if (millis() - warmupStartMs >= AMP_WARMUP_MS) {
          if (!_muted) {
            _driver.setAmplifierEnabled(true);
          }
          ampWarmed = true;
          rampPos = 0;
        }
      } else if (ampWarmed && !_muted && !_driver.isAmplifierEnabled()) {
        _driver.setAmplifierEnabled(true);
        rampPos = 0;
      }
      const size_t bytes = count * sizeof(int16_t);
      const size_t written = _driver.writeSamples(_dmaBounce, bytes, STREAM_I2S_WRITE_TIMEOUT_MS);
      if (!_driver.isInitialized()) {
        if (lockState()) {
          enterFault();
          unlockState();
        }
        break;
      }
      if (written > 0) {
        _framesWritten += static_cast<uint32_t>(written / (sizeof(int16_t) * channels));
      }
    } else {
      // Ring empty, inter-note rest, or stream paused: keep DMA filled with clean silence.
      const unsigned long now = millis();
      if (emptySinceMs == 0) {
        emptySinceMs = now;
        if (!paused && !isToneMode && ampWarmed) {
          ++_ringUnderruns;
        }
      }
      if (_dmaBounce != nullptr) {
        const size_t silenceSamples = isToneMode ? TONE_CHUNK_SAMPLES : DMA_BOUNCE_SAMPLES;
        memset(_dmaBounce, 0, silenceSamples * sizeof(int16_t));
        _driver.writeSamples(_dmaBounce, silenceSamples * sizeof(int16_t), STREAM_I2S_WRITE_TIMEOUT_MS);
      }
      if (!isToneMode && (paused || (now - emptySinceMs >= STREAM_IDLE_MUTE_MS))) {
        if (_driver.isAmplifierEnabled()) {
          _driver.setAmplifierEnabled(false);
          rampPos = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(15));
      } else {
        vTaskDelay(pdMS_TO_TICKS(4));
      }
    }
  }
}
#endif

void AudioManager::end() {
  const bool taskStopped = stopOutputTask();
  const bool locked = lockState(500);
  _driver.ensureAmpPinSafeLow();
  _driver.end();
  releaseBuffers();
  _activeSource = AudioSource::None;
  _streamPaused = false;
  _powerState = AudioPowerState::Disabled;
  if (locked) {
    unlockState();
  }
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (taskStopped && _mutex != nullptr) {
    vSemaphoreDelete(_mutex);
    _mutex = nullptr;
  }
#else
  (void)taskStopped;
#endif
}

void AudioManager::enterFault() {
  _driver.end();
  clearRing();
  _activeSource = AudioSource::None;
  _streamPaused = false;
  _powerState = AudioPowerState::Fault;
}

void AudioManager::update() {
  // Streaming and SystemTone sources are drained by the dedicated FreeRTOS output task on ESP32.
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_outputTask != nullptr) {
    return;
  }
#endif

  if (!lockState()) return;
  const unsigned long now = millis();
  if (_powerState == AudioPowerState::WarmingUp && now - _stateEnteredMs >= AMP_WARMUP_MS &&
      (_ringCount != 0 || _toneActive)) {
    // A valid PCM write must succeed before enabling the amplifier.
    _powerState = AudioPowerState::Ready;
    const size_t written = (_toneActive && _ringCount == 0) ? drainToneToDma() : drainRingToDma();
    if (_powerState == AudioPowerState::Ready && written != 0) {
      _driver.setAmplifierEnabled(true);
    } else if (_powerState == AudioPowerState::Ready) {
      _powerState = AudioPowerState::WarmingUp;
    }
    unlockState();
    return;
  }
  if (_powerState == AudioPowerState::Ready) {
    if (_toneActive || _toneStopping) {
      drainToneToDma();
    } else {
      drainRingToDma();
    }
    if (_powerState == AudioPowerState::Ready &&
        ((_finishWhenEmpty && _ringCount == 0) ||
         (!_toneActive && !_toneStopping && _toneIdleSinceMs != 0 && _ringCount == 0 &&
          _activeSource == AudioSource::SystemTone && (now - _toneIdleSinceMs >= TONE_IDLE_SHUTDOWN_MS)))) {
      _toneIdleSinceMs = 0;
      _powerState = AudioPowerState::ShuttingDown;
      _stateEnteredMs = now;
    }
  } else if (_powerState == AudioPowerState::ShuttingDown) {
    // Empty DMA descriptors transmit zero. Wait a full DMA rotation before
    // muting the amplifier and stopping the clocks.
    const uint32_t frames = uint32_t(_format.dmaBufCount) * _format.dmaBufLen;
    const uint32_t drainMs = (1000UL * frames + _format.sampleRate - 1) / _format.sampleRate + 1;
    if (now - _stateEnteredMs >= drainMs) {
      unlockState();
      requestSpeakerEnable(false);
      return;
    }
  }
  unlockState();
}

bool AudioManager::acquireSource(AudioSource source,
                                 uint32_t sampleRate,
                                 uint8_t bitsPerSample,
                                 uint8_t channels,
                                 bool allowPreempt,
                                 uint8_t dmaBufCount) {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  (void)source;
  (void)sampleRate;
  (void)bitsPerSample;
  (void)channels;
  (void)allowPreempt;
  (void)dmaBufCount;
  return false;
#else
  if (source == AudioSource::None) return false;
  if (sampleRate < 8000 || sampleRate > 48000 || bitsPerSample != 16 ||
      (channels != 1 && channels != 2)) {
    return false;
  }

  // Stop any existing output task before reconfiguring I2S.
  if (_activeSource != AudioSource::None && _activeSource != source) {
    if (!allowPreempt) return false;
    if (!stopOutputTask()) return false;
  }

  if (!lockState()) return false;
  if (!_dmaBounce || !_pcmRing) {
    unlockState();
    return false;
  }
  if (_activeSource != AudioSource::None && _activeSource != source) {
    if (!allowPreempt) {
      unlockState();
      return false;
    }
    _driver.end();
    clearRing();
    _toneActive = false;
    _toneStopping = false;
    _toneFrequencyHz = 0;
    _toneEnvelope = 0.0f;
    _toneIdleSinceMs = 0;
    _activeSource = AudioSource::None;
    _powerState = AudioPowerState::Idle;
  }

  if (_activeSource == source && _driver.isInitialized() &&
      _format.sampleRate == sampleRate && _format.bitsPerSample == bitsPerSample &&
      _format.channels == channels) {
    _streamPaused = false;
    if (source == AudioSource::SystemTone) {
      _volumePct = _toneVolumePct;
      _safeVolumeCapPct = _toneSafeCapPct;
      startOutputTaskLocked();
    }
    unlockState();
    return true;
  }

  if (_driver.isInitialized()) {
    unlockState();
    if (!stopOutputTask()) return false;
    if (!lockState()) return false;
    _driver.end();
  }

  AudioFormatConfig req = _format;
  req.sampleRate = sampleRate;
  req.bitsPerSample = bitsPerSample;
  req.channels = channels;
  req.dmaBufCount = dmaBufCount;
  _format = I2sAudioDriver::sanitizeConfig(req);

  if (!_driver.begin(_format)) {
    enterFault();
    unlockState();
    return false;
  }

  clearRing();
  _activeSource = source;
  _streamPaused = false;
  _ringOverruns = 0;
  _ringUnderruns = 0;
  _framesWritten = 0;
  _powerState = AudioPowerState::WarmingUp;
  _stateEnteredMs = millis();
  if (source == AudioSource::SystemTone) {
    _volumePct = _toneVolumePct;
    _safeVolumeCapPct = _toneSafeCapPct;
  }

  if (isStreamingSource(source) || source == AudioSource::SystemTone) {
    startOutputTaskLocked();
  }
  unlockState();
  return true;
#endif
}

void AudioManager::releaseSource(AudioSource source) {
  if (source == AudioSource::None) return;
  if (!lockState()) return;
  if (_activeSource != source) {
    unlockState();
    return;
  }
  unlockState();

  if (!stopOutputTask()) return;

  if (!lockState()) return;
  if (_activeSource == source) {
    _driver.end();
    clearRing();
    _toneActive = false;
    _toneStopping = false;
    _toneFrequencyHz = 0;
    _toneEnvelope = 0.0f;
    _toneIdleSinceMs = 0;
    _activeSource = AudioSource::None;
    _streamPaused = false;
    _format = _defaultFormat;
    if (isStreamingSource(source)) {
      // Restore SystemTone volume/cap so low-volume AirPlay sessions never mute melodies/alarms.
      _volumePct = _toneVolumePct;
      _safeVolumeCapPct = _toneSafeCapPct;
    }
    if (_powerState != AudioPowerState::Fault && _dmaBounce && _pcmRing) {
      _powerState = AudioPowerState::Idle;
    }
  }
  unlockState();
}

void AudioManager::flushStream(AudioSource source) {
  if (!lockState()) return;
  if (_activeSource == source) {
    clearRing();
  }
  unlockState();
}

void AudioManager::setStreamPaused(AudioSource source, bool paused) {
  if (!lockState()) return;
  if (_activeSource == source) {
    _streamPaused = paused;
    if (paused) {
      clearRing();
      _driver.setAmplifierEnabled(false);
    }
  }
  unlockState();
}

bool AudioManager::requestSpeakerEnable(bool enable) {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  (void)enable;
  return false;
#else
  if (!lockState()) return false;
  if (!enable) {
    if (isStreamingSource(_activeSource)) {
      // Do not tear down an active AirPlay/streaming session from SystemTone stop.
      unlockState();
      return false;
    }
    unlockState();
    if (!stopOutputTask()) return false;
    if (!lockState()) return false;
    if (isStreamingSource(_activeSource)) {
      unlockState();
      return false;
    }
    _driver.end();
    clearRing();
    _toneActive = false;
    _toneStopping = false;
    _toneFrequencyHz = 0;
    _toneEnvelope = 0.0f;
    _toneIdleSinceMs = 0;
    _activeSource = AudioSource::None;
    if (_powerState != AudioPowerState::Fault && _dmaBounce && _pcmRing) {
      _powerState = AudioPowerState::Idle;
    }
    unlockState();
    return true;
  }
  // Do not steal I2S from an active streaming source (e.g., AirPlay).
  if (_activeSource != AudioSource::None && _activeSource != AudioSource::SystemTone) {
    unlockState();
    return false;
  }
  if (_powerState == AudioPowerState::Ready || _powerState == AudioPowerState::WarmingUp) {
    startOutputTaskLocked();
    unlockState();
    return true;
  }
  if (!_dmaBounce || !_pcmRing || _powerState == AudioPowerState::ShuttingDown) {
    unlockState();
    return false;
  }
  if (_powerState == AudioPowerState::Fault) {
    _driver.end();
    clearRing();
    _activeSource = AudioSource::None;
    _powerState = AudioPowerState::Idle;
  }
  if (!_driver.begin(_format)) {
    enterFault();
    unlockState();
    return false;
  }
  clearRing();
  _activeSource = AudioSource::SystemTone;
  _volumePct = _toneVolumePct;
  _safeVolumeCapPct = _toneSafeCapPct;
  _powerState = AudioPowerState::WarmingUp;
  _stateEnteredMs = millis();
  startOutputTaskLocked();
  unlockState();
  return true;
#endif
}

bool AudioManager::finishPlayback() {
  if (!lockState()) return false;
  if (_powerState != AudioPowerState::Ready && _powerState != AudioPowerState::WarmingUp) {
    unlockState();
    return false;
  }
  _finishWhenEmpty = true;
  unlockState();
  return true;
}

bool AudioManager::setFormat(uint32_t sampleRate, uint8_t bitsPerSample, uint8_t channels) {
#if DESKFLOW_ENABLE_AUDIO
  if (!lockState()) return false;
  if (_driver.isInitialized() || sampleRate < 8000 || sampleRate > 48000 ||
      bitsPerSample != 16 || (channels != 1 && channels != 2)) {
    unlockState();
    return false;
  }
  _format.sampleRate = sampleRate;
  _format.bitsPerSample = bitsPerSample;
  _format.channels = channels;
  clearRing();
  unlockState();
  return true;
#else
  (void)sampleRate;
  (void)bitsPerSample;
  (void)channels;
  return false;
#endif
}

void AudioManager::setVolumePercent(uint8_t volumePct) {
  _volumePct = (volumePct > 100) ? 100 : volumePct;
}

void AudioManager::setSafeVolumeCapPercent(uint8_t maxPct) {
  _safeVolumeCapPct = (maxPct > 100) ? 100 : maxPct;
}

void AudioManager::setToneVolumePercent(uint8_t volumePct, uint8_t safeCapPct) {
  if (!lockState()) return;
  _toneSafeCapPct = (safeCapPct > 100) ? 100 : safeCapPct;
  _toneVolumePct = (volumePct > 100) ? 100 : volumePct;
  if (!isStreamingSource(_activeSource)) {
    _safeVolumeCapPct = _toneSafeCapPct;
    _volumePct = _toneVolumePct;
  }
  unlockState();
}

void AudioManager::stopAllAudio() {
  stopOutputTask();
  const bool locked = lockState(500);
  _toneActive = false;
  _toneStopping = false;
  _toneFrequencyHz = 0;
  _tonePhase = 0.0f;
  _toneEnvelope = 0.0f;
  _toneIdleSinceMs = 0;
  _driver.end();
  clearRing();
  _activeSource = AudioSource::None;
  _streamPaused = false;
  _format = _defaultFormat;
  _volumePct = _toneVolumePct;
  _safeVolumeCapPct = _toneSafeCapPct;
  if (_powerState != AudioPowerState::Disabled && _powerState != AudioPowerState::Fault && _dmaBounce && _pcmRing) {
    _powerState = AudioPowerState::Idle;
  }
  if (locked) unlockState();
}

void AudioManager::setMuted(bool muted) {
  if (!lockState()) return;
  _muted = muted;
  if (_muted && _driver.isAmplifierEnabled()) {
    _driver.setAmplifierEnabled(false);
  }
  unlockState();
}

uint8_t AudioManager::effectiveVolumePercent() const {
  if (_muted) return 0;
  return (_volumePct > _safeVolumeCapPct) ? _safeVolumeCapPct : _volumePct;
}

bool AudioManager::startTone(uint16_t frequencyHz, bool preemptStreaming) {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  (void)frequencyHz;
  (void)preemptStreaming;
  return false;
#else
  if (frequencyHz == 0) {
    stopTone();
    return true;
  }
  if (isStreamingSource(_activeSource)) {
    if (!preemptStreaming) return false;
    if (!acquireSource(AudioSource::SystemTone, _defaultFormat.sampleRate, 16, 1, /*allowPreempt=*/true)) {
      return false;
    }
  } else if (_activeSource == AudioSource::SystemTone && _powerState == AudioPowerState::ShuttingDown &&
             _driver.isInitialized() && _format.bitsPerSample == 16 && _format.channels == 1) {
    // Re-arm active I2S channel immediately without tearing down DMA.
    if (!lockState()) return false;
    _powerState = AudioPowerState::Ready;
    _finishWhenEmpty = false;
    _toneIdleSinceMs = 0;
    startOutputTaskLocked();
    unlockState();
  } else if (_activeSource != AudioSource::SystemTone ||
             (_powerState != AudioPowerState::Ready && _powerState != AudioPowerState::WarmingUp) ||
             _format.bitsPerSample != 16 || _format.channels != 1) {
    if (_powerState == AudioPowerState::ShuttingDown || _format.channels != 1 || _format.bitsPerSample != 16) {
      requestSpeakerEnable(false);
      if (lockState()) {
        _format = _defaultFormat;
        unlockState();
      }
    }
    if (!requestSpeakerEnable(true)) return false;
  }
  if (!lockState()) return false;
  _toneFrequencyHz = frequencyHz;
  if (!_toneActive) {
    _tonePhase = 0.0f;
    _toneEnvelope = 0.0f;
  }
  _toneActive = true;
  _toneStopping = false;
  _toneIdleSinceMs = 0;
  _finishWhenEmpty = false;
  unlockState();
  return true;
#endif
}

void AudioManager::stopTone() {
  if (!lockState()) return;
  if (_toneActive) {
    _toneStopping = true;
  } else {
    _toneStopping = false;
    _toneFrequencyHz = 0;
    _toneEnvelope = 0.0f;
  }
  unlockState();
}

size_t AudioManager::drainToneToDma() {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  return 0;
#else
  if ((!_toneActive && !_toneStopping) || !isReady() || _format.bitsPerSample != 16 || _format.channels != 1) {
    return 0;
  }
  int16_t samples[TONE_CHUNK_SAMPLES];
  const float sr = (_format.sampleRate >= 8000) ? static_cast<float>(_format.sampleRate) : 22050.0f;
  const float phaseStep = DESKFLOW_TWO_PI * static_cast<float>(_toneFrequencyHz) / sr;
  const float rampStep = 1.0f / (sr * 0.004f);  // 4 ms linear ramp eliminates start/stop clicks
  const float peak = 32767.0f * TONE_PEAK_GAIN;

  for (size_t i = 0; i < TONE_CHUNK_SAMPLES; ++i) {
    if (_toneStopping) {
      _toneEnvelope -= rampStep;
      if (_toneEnvelope <= 0.0f) {
        _toneEnvelope = 0.0f;
        _toneActive = false;
        _toneStopping = false;
        _toneFrequencyHz = 0;
        _toneIdleSinceMs = millis();
      }
    } else if (_toneActive && _toneEnvelope < 1.0f) {
      _toneEnvelope += rampStep;
      if (_toneEnvelope > 1.0f) _toneEnvelope = 1.0f;
    }
    if (_toneEnvelope > 0.0f && _toneFrequencyHz > 0) {
      samples[i] = static_cast<int16_t>(sinf(_tonePhase) * peak * _toneEnvelope);
      _tonePhase += phaseStep;
      if (_tonePhase >= DESKFLOW_TWO_PI) _tonePhase -= DESKFLOW_TWO_PI;
    } else {
      samples[i] = 0;
    }
  }
  return submitPcm16(samples, TONE_CHUNK_SAMPLES);
#endif
}

size_t AudioManager::submitPcm16(const int16_t* samples, size_t sampleCount) {
  if (!isReady() || !_dmaBounce || !samples || sampleCount == 0 || _format.bitsPerSample != 16 ||
      sampleCount % _format.channels != 0) return 0;

  const uint8_t effVol = effectiveVolumePercent();
  const size_t count = sampleCount < DMA_BOUNCE_SAMPLES ? sampleCount : DMA_BOUNCE_SAMPLES;
  for (size_t i = 0; i < count; ++i) {
    _dmaBounce[i] = static_cast<int16_t>((int32_t(samples[i]) * effVol) / 100);
  }
  const size_t bytes = count * sizeof(int16_t);
  const size_t written = _driver.writeSamples(_dmaBounce, bytes);
  if (!_driver.isInitialized() || written > bytes || written % (sizeof(int16_t) * _format.channels) != 0) {
    enterFault();
    return 0;
  }
  _framesWritten += static_cast<uint32_t>(written / (sizeof(int16_t) * _format.channels));
  return written;
}

size_t AudioManager::enqueueRingPcm16(const int16_t* samples, size_t sampleCount) {
  if (!lockState()) return 0;
  if ((_powerState != AudioPowerState::WarmingUp && !isReady()) || _finishWhenEmpty ||
      !_pcmRing || !samples || _format.bitsPerSample != 16 || sampleCount % _format.channels != 0) {
    unlockState();
    return 0;
  }

  const size_t space = _ringCapacitySamples - _ringCount;
  size_t count = sampleCount < space ? sampleCount : space;
  count -= count % _format.channels;
  if (count < sampleCount) {
    ++_ringOverruns;
  }
  for (size_t i = 0; i < count; ++i) {
    _pcmRing[_ringHead] = samples[i];
    _ringHead = (_ringHead + 1) % _ringCapacitySamples;
  }
  _ringCount += count;
  unlockState();
  return count;
}

size_t AudioManager::enqueueStereoDownmixPcm16(AudioSource source,
                                               const int16_t* stereoSamples,
                                               size_t stereoFrameCount) {
  if (stereoSamples == nullptr || stereoFrameCount == 0) return 0;
  if (!lockState()) return 0;
  if (_activeSource != source ||
      (_powerState != AudioPowerState::WarmingUp && _powerState != AudioPowerState::Ready) ||
      !_pcmRing || _format.bitsPerSample != 16) {
    unlockState();
    return 0;
  }

  const size_t space = _ringCapacitySamples - _ringCount;
  if (_format.channels == 1) {
    const size_t frames = (stereoFrameCount < space) ? stereoFrameCount : space;
    if (frames < stereoFrameCount) {
      ++_ringOverruns;
    }
    for (size_t i = 0; i < frames; ++i) {
      const int32_t left = stereoSamples[i * 2];
      const int32_t right = stereoSamples[i * 2 + 1];
      _pcmRing[_ringHead] = static_cast<int16_t>((left + right) >> 1);
      _ringHead = (_ringHead + 1) % _ringCapacitySamples;
    }
    _ringCount += frames;
    unlockState();
    return frames;
  } else {
    const size_t maxFrames = space / 2;
    const size_t frames = (stereoFrameCount < maxFrames) ? stereoFrameCount : maxFrames;
    if (frames < stereoFrameCount) {
      ++_ringOverruns;
    }
    for (size_t i = 0; i < frames * 2; ++i) {
      _pcmRing[_ringHead] = stereoSamples[i];
      _ringHead = (_ringHead + 1) % _ringCapacitySamples;
    }
    _ringCount += frames * 2;
    unlockState();
    return frames;
  }
}

size_t AudioManager::drainRingToDma() {
  size_t total = 0;
  alignas(4) int16_t chunk[DMA_BOUNCE_SAMPLES];
  for (size_t n = 0; n < MAX_DMA_WRITES_PER_UPDATE && _ringCount != 0; ++n) {
    const size_t count = _ringCount < DMA_BOUNCE_SAMPLES ? _ringCount : DMA_BOUNCE_SAMPLES;
    for (size_t i = 0; i < count; ++i) chunk[i] = _pcmRing[(_ringTail + i) % _ringCapacitySamples];
    const size_t written = submitPcm16(chunk, count);
    if (!isReady()) break;
    const size_t consumed = written / sizeof(int16_t);
    _ringTail = (_ringTail + consumed) % _ringCapacitySamples;
    _ringCount -= consumed;
    total += written;
    if (consumed < count) break;
  }
  return total;
}

AudioDiagnostics AudioManager::diagnostics() const {
  AudioDiagnostics d;
  if (!lockState()) {
    d.lockTimeouts = _lockTimeouts;
    d.stopTaskTimeouts = _stopTaskTimeouts;
    return d;
  }
  d.activeSource = _activeSource;
  d.powerState = _powerState;
  d.sampleRate = _format.sampleRate;
  d.channels = _format.channels;
  d.volumePct = _volumePct;
  d.safeVolumeCapPct = _safeVolumeCapPct;
  d.ringBufferedSamples = _ringCount;
  d.ringCapacitySamples = _ringCapacitySamples;
  d.ringOverruns = _ringOverruns;
  d.ringUnderruns = _ringUnderruns;
  d.dmaUnderruns = _driver.dmaUnderrunCount();
  d.framesWritten = _framesWritten;
  d.lockTimeouts = _lockTimeouts;
  d.stopTaskTimeouts = _stopTaskTimeouts;
  d.speakerEnabled = _driver.isAmplifierEnabled();
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  d.outputTaskRunning = (_outputTask != nullptr);
  if (_outputTask != nullptr) {
    d.outputTaskStackHighWaterBytes =
        static_cast<uint32_t>(uxTaskGetStackHighWaterMark(_outputTask)) * sizeof(StackType_t);
  }
#else
  d.outputTaskRunning = false;
#endif
  unlockState();
  return d;
}
