#include "audio_manager.h"

namespace {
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
  if (_volumePct >= 100) {
    return _driver.writeSamples(samples, sampleCount * sizeof(int16_t), 0);
  }

  constexpr size_t CHUNK_SAMPLES = 128;
  int16_t scaled[CHUNK_SAMPLES];
  int32_t scale = static_cast<int32_t>(_volumePct);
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
