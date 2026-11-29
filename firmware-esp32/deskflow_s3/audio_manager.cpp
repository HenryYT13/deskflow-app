#include "audio_manager.h"

namespace {
constexpr unsigned long AMP_WARMUP_MS = 20UL;
constexpr unsigned long AMP_SHUTDOWN_MS = 15UL;
}

AudioManager::AudioManager(I2sAudioDriver& driver) : _driver(driver) {}

AudioManager::~AudioManager() {
  releaseBuffers();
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

void AudioManager::allocateBuffers() {
#if DESKFLOW_ENABLE_AUDIO
  if (_dmaBounce == nullptr) {
    _dmaBounce = static_cast<int16_t*>(
        MemoryManager::allocateInternal(
            DMA_BOUNCE_SAMPLES * sizeof(int16_t), true, "audio_dma_bounce"));
  }
  if (_psramRing == nullptr && MemoryManager::isPSRAMAvailable()) {
    size_t ringBytes = DESKFLOW_S3_AUDIO_RING_BYTES;
    _psramRing = static_cast<int16_t*>(
        MemoryManager::allocatePSRAM(ringBytes, false, "audio_psram_ring"));
    _ringCapacitySamples = (_psramRing != nullptr) ? (ringBytes / sizeof(int16_t)) : 0;
  }
  clearRing();
#endif
}

void AudioManager::releaseBuffers() {
  clearRing();
  if (_psramRing != nullptr) {
    MemoryManager::free(_psramRing);
    _psramRing = nullptr;
  }
  _ringCapacitySamples = 0;
  if (_dmaBounce != nullptr) {
    MemoryManager::free(_dmaBounce);
    _dmaBounce = nullptr;
  }
}

void AudioManager::clearRing() {
  _ringHead = 0;
  _ringTail = 0;
  _ringCount = 0;
}

bool AudioManager::begin(const AudioFormatConfig& cfg) {
  _format = I2sAudioDriver::sanitizeConfig(cfg);
  _stateEnteredMs = millis();

#if !DESKFLOW_ENABLE_AUDIO
  _driver.begin(_format);
  _powerState = AudioPowerState::Disabled;
  return false;
#else
  _driver.ensureAmpPinSafeLow();
  allocateBuffers();
  _powerState = AudioPowerState::Idle;
  return true;
#endif
}

void AudioManager::end() {
  _driver.ensureAmpPinSafeLow();
  _driver.end();
  releaseBuffers();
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
    drainRingToDma();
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
    allocateBuffers();
    _driver.writeSilenceFrames(_format.dmaBufLen);
    _powerState = AudioPowerState::WarmingUp;
    _stateEnteredMs = millis();
    return true;
  }

  clearRing();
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
    clearRing();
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

  int16_t stackChunk[128];
  int16_t* bounce = (_dmaBounce != nullptr) ? _dmaBounce : stackChunk;
  size_t bounceCap = (_dmaBounce != nullptr) ? DMA_BOUNCE_SAMPLES : 128U;

  int32_t scale = static_cast<int32_t>(_volumePct);
  size_t totalWritten = 0;
  size_t offset = 0;

  while (offset < sampleCount) {
    size_t chunkCount = sampleCount - offset;
    if (chunkCount > bounceCap) chunkCount = bounceCap;
    for (size_t i = 0; i < chunkCount; ++i) {
      int32_t v = static_cast<int32_t>(samples[offset + i]);
      bounce[i] = (_volumePct >= 100) ? static_cast<int16_t>(v) : static_cast<int16_t>((v * scale) / 100);
    }
    size_t chunkBytes = chunkCount * sizeof(int16_t);
    size_t written = _driver.writeSamples(bounce, chunkBytes, 0);
    totalWritten += written;
    if (written < chunkBytes) break;
    offset += chunkCount;
  }
  return totalWritten;
#endif
}

size_t AudioManager::enqueueRingPcm16(const int16_t* samples, size_t sampleCount) {
#if !DESKFLOW_ENABLE_AUDIO
  (void)samples;
  (void)sampleCount;
  return 0;
#else
  if (_psramRing == nullptr || _ringCapacitySamples == 0 || samples == nullptr || sampleCount == 0) {
    return 0;
  }
  size_t space = _ringCapacitySamples - _ringCount;
  size_t toCopy = (sampleCount < space) ? sampleCount : space;
  for (size_t i = 0; i < toCopy; ++i) {
    _psramRing[_ringHead] = samples[i];
    _ringHead = (_ringHead + 1U) % _ringCapacitySamples;
  }
  _ringCount += toCopy;
  return toCopy;
#endif
}

size_t AudioManager::drainRingToDma() {
#if !DESKFLOW_ENABLE_AUDIO
  return 0;
#else
  if (_powerState != AudioPowerState::Ready || _psramRing == nullptr || _ringCount == 0 || _format.bitsPerSample != 16) {
    return 0;
  }

  int16_t stackChunk[128];
  int16_t* bounce = (_dmaBounce != nullptr) ? _dmaBounce : stackChunk;
  size_t bounceCap = (_dmaBounce != nullptr) ? DMA_BOUNCE_SAMPLES : 128U;

  int32_t scale = static_cast<int32_t>(_volumePct);
  size_t totalBytes = 0;

  while (_ringCount > 0) {
    size_t count = (_ringCount < bounceCap) ? _ringCount : bounceCap;
    for (size_t i = 0; i < count; ++i) {
      size_t idx = (_ringTail + i) % _ringCapacitySamples;
      int32_t v = static_cast<int32_t>(_psramRing[idx]);
      bounce[i] = (_volumePct >= 100) ? static_cast<int16_t>(v) : static_cast<int16_t>((v * scale) / 100);
    }
    size_t reqBytes = count * sizeof(int16_t);
    size_t written = _driver.writeSamples(bounce, reqBytes, 0);
    size_t samplesConsumed = written / sizeof(int16_t);
    _ringTail = (_ringTail + samplesConsumed) % _ringCapacitySamples;
    _ringCount -= samplesConsumed;
    totalBytes += written;
    if (written < reqBytes) break;
  }
  return totalBytes;
#endif
}
