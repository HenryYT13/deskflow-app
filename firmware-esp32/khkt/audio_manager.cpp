#include "audio_manager.h"
#include <math.h>

namespace {
constexpr float DESKFLOW_TWO_PI = 6.28318530717958647692f;
constexpr float TONE_PEAK_GAIN = 0.28f;
constexpr size_t TONE_CHUNK_SAMPLES = 128;
constexpr unsigned long TONE_IDLE_SHUTDOWN_MS = 350UL;
// Wait for I2S BCLK/LRCLK + zeroed DMA frames to stabilize before enabling
// MAX98357A SD_MODE (reduces startup click/pop).
constexpr unsigned long AMP_WARMUP_MS = 20UL;
// Keep clocks running briefly after SD_MODE pulls LOW so output stage drains cleanly.
constexpr unsigned long AMP_SHUTDOWN_MS = 15UL;
}

AudioManager::AudioManager(I2sAudioDriver& driver) : _driver(driver) {}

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

bool AudioManager::begin(const AudioFormatConfig& cfg) {
  _format = I2sAudioDriver::sanitizeConfig(cfg);
  _stateEnteredMs = millis();

#if !DESKFLOW_ENABLE_AUDIO
  _driver.begin(_format);
  _powerState = AudioPowerState::Disabled;
  return false;
#else
  // Drive SD_MODE safely LOW at boot before I2S clocks start so MAX98357A cannot float.
  _driver.ensureAmpPinSafeLow();
  _powerState = AudioPowerState::Idle;
  return true;
#endif
}

void AudioManager::end() {
  _driver.ensureAmpPinSafeLow();
  _driver.end();
  _powerState = DESKFLOW_ENABLE_AUDIO ? AudioPowerState::Idle : AudioPowerState::Disabled;
  _stateEnteredMs = millis();
}

void AudioManager::update() {
#if !DESKFLOW_ENABLE_AUDIO
  return;
#else
  unsigned long now = millis();
  if (_powerState == AudioPowerState::WarmingUp) {
    _driver.writeSilenceFrames(64);
    if ((now - _stateEnteredMs) >= AMP_WARMUP_MS) {
      _driver.setAmplifierEnabled(true);
      _powerState = AudioPowerState::Ready;
      _stateEnteredMs = now;
    }
  } else if (_powerState == AudioPowerState::Ready) {
    if (_toneActive || _toneStopping) {
      drainToneToDma();
    } else if (_toneIdleSinceMs != 0 && (now - _toneIdleSinceMs >= TONE_IDLE_SHUTDOWN_MS)) {
      _toneIdleSinceMs = 0;
      requestSpeakerEnable(false);
    }
  } else if (_powerState == AudioPowerState::ShuttingDown) {
    _driver.writeSilenceFrames(32);
    if ((now - _stateEnteredMs) >= AMP_SHUTDOWN_MS) {
      _driver.end();
      _powerState = AudioPowerState::Idle;
      _stateEnteredMs = now;
    }
  }
#endif
}

bool AudioManager::requestSpeakerEnable(bool enable) {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  (void)enable;
  _driver.setAmplifierEnabled(false);
  _powerState = AudioPowerState::Disabled;
  return false;
#else
  if (enable) {
    if (_powerState == AudioPowerState::Ready || _powerState == AudioPowerState::WarmingUp) {
      return true;
    }
    if (!_driver.begin(_format)) {
      _powerState = AudioPowerState::Fault;
      _stateEnteredMs = millis();
      return false;
    }
    // Pre-fill DMA with zero silence frames before asserting SD_MODE HIGH.
    _driver.writeSilenceFrames(_format.dmaBufLen);
    _powerState = AudioPowerState::WarmingUp;
    _stateEnteredMs = millis();
    return true;
  }

  // Graceful pop-free shutdown: silence -> SD_MODE LOW -> stop I2S after delay.
  _driver.writeSilenceFrames(64);
  _driver.setAmplifierEnabled(false);
  if (_driver.isInitialized()) {
    _powerState = AudioPowerState::ShuttingDown;
    _stateEnteredMs = millis();
  } else {
    _powerState = AudioPowerState::Idle;
  }
  return true;
#endif
}

bool AudioManager::setFormat(uint32_t sampleRate, uint8_t bitsPerSample, uint8_t channels) {
  AudioFormatConfig requested = _format;
  requested.sampleRate = sampleRate;
  requested.bitsPerSample = bitsPerSample;
  requested.channels = channels;
  _format = I2sAudioDriver::sanitizeConfig(requested);

#if !DESKFLOW_ENABLE_AUDIO
  return false;
#else
  if (_driver.isInitialized()) {
    bool wasAmpOn = _driver.isAmplifierEnabled();
    _driver.setAmplifierEnabled(false);
    if (!_driver.reconfigure(_format)) {
      _powerState = AudioPowerState::Fault;
      return false;
    }
    _format = _driver.config();
    if (wasAmpOn) {
      _driver.writeSilenceFrames(_format.dmaBufLen);
      _powerState = AudioPowerState::WarmingUp;
      _stateEnteredMs = millis();
    }
  }
  return true;
#endif
}

void AudioManager::setVolumePercent(uint8_t volumePct) {
  _volumePct = (volumePct > 100) ? 100 : volumePct;
}

void AudioManager::setMuted(bool muted) {
  _muted = muted;
  if (_muted) {
    _driver.setAmplifierEnabled(false);
  }
}

bool AudioManager::startTone(uint16_t frequencyHz) {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  (void)frequencyHz;
  return false;
#else
  if (frequencyHz == 0) {
    stopTone();
    return true;
  }
  if (_powerState != AudioPowerState::Ready && _powerState != AudioPowerState::WarmingUp) {
    if (!requestSpeakerEnable(true)) return false;
  }
  _toneFrequencyHz = frequencyHz;
  if (!_toneActive) {
    _tonePhase = 0.0f;
    _toneEnvelope = 0.0f;
  }
  _toneActive = true;
  _toneStopping = false;
  _toneIdleSinceMs = 0;
  return true;
#endif
}

void AudioManager::stopTone() {
  if (_toneActive) {
    _toneStopping = true;
  } else {
    _toneStopping = false;
    _toneFrequencyHz = 0;
    _toneEnvelope = 0.0f;
  }
}

size_t AudioManager::drainToneToDma() {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  return 0;
#else
  if ((!_toneActive && !_toneStopping) || _powerState != AudioPowerState::Ready || _format.bitsPerSample != 16) {
    return 0;
  }
  int16_t samples[TONE_CHUNK_SAMPLES];
  const float sr = (_format.sampleRate >= 8000) ? static_cast<float>(_format.sampleRate) : 22050.0f;
  const float phaseStep = DESKFLOW_TWO_PI * static_cast<float>(_toneFrequencyHz) / sr;
  const float rampStep = 1.0f / (sr * 0.004f);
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
#if !DESKFLOW_ENABLE_AUDIO
  (void)samples;
  (void)sampleCount;
  return 0;
#else
  if (_powerState != AudioPowerState::Ready || samples == nullptr || sampleCount == 0) {
    return 0;
  }
  if (_format.bitsPerSample != 16) {
    return 0;
  }
  const uint8_t effVol = _muted ? 0 : _volumePct;
  if (effVol >= 100) {
    return _driver.writeSamples(samples, sampleCount * sizeof(int16_t), 0);
  }

  constexpr size_t CHUNK_SAMPLES = 128;
  int16_t scaled[CHUNK_SAMPLES];
  int32_t scale = static_cast<int32_t>(effVol);
  size_t totalWritten = 0;
  size_t offset = 0;

  while (offset < sampleCount) {
    size_t chunkCount = sampleCount - offset;
    if (chunkCount > CHUNK_SAMPLES) chunkCount = CHUNK_SAMPLES;
    for (size_t i = 0; i < chunkCount; ++i) {
      scaled[i] = static_cast<int16_t>((static_cast<int32_t>(samples[offset + i]) * scale) / 100);
    }
    size_t chunkBytes = chunkCount * sizeof(int16_t);
    size_t written = _driver.writeSamples(scaled, chunkBytes, 0);
    totalWritten += written;
    if (written < chunkBytes) {
      break;
    }
    offset += chunkCount;
  }
  return totalWritten;
#endif
}
