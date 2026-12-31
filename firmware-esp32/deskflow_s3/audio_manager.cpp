#include "audio_manager.h"

namespace {
constexpr unsigned long AMP_WARMUP_MS = 20UL;
constexpr size_t FALLBACK_RING_SAMPLES = 2048;
constexpr size_t MAX_DMA_WRITES_PER_UPDATE = 8;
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

bool AudioManager::begin(const AudioFormatConfig& cfg) {
  end();
  _format = I2sAudioDriver::sanitizeConfig(cfg);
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

void AudioManager::end() {
  _driver.ensureAmpPinSafeLow();
  _driver.end();
  releaseBuffers();
  _powerState = AudioPowerState::Disabled;
}

void AudioManager::enterFault() {
  _driver.end();
  clearRing();
  _powerState = AudioPowerState::Fault;
}

void AudioManager::update() {
  const unsigned long now = millis();
  if (_powerState == AudioPowerState::WarmingUp && now - _stateEnteredMs >= AMP_WARMUP_MS && _ringCount != 0) {
    // A valid PCM write must succeed before enabling the amplifier.
    _powerState = AudioPowerState::Ready;
    const size_t written = drainRingToDma();
    if (_powerState == AudioPowerState::Ready && written != 0) {
      _driver.setAmplifierEnabled(true);
    } else if (_powerState == AudioPowerState::Ready) {
      _powerState = AudioPowerState::WarmingUp;
    }
    return;
  }
  if (_powerState == AudioPowerState::Ready) {
    drainRingToDma();
    if (_powerState == AudioPowerState::Ready && _finishWhenEmpty && _ringCount == 0) {
      _powerState = AudioPowerState::ShuttingDown;
      _stateEnteredMs = now;
    }
  } else if (_powerState == AudioPowerState::ShuttingDown) {
    // Empty DMA descriptors transmit zero. Wait a full DMA rotation before
    // muting the amplifier and stopping the clocks.
    const uint32_t frames = uint32_t(_format.dmaBufCount) * _format.dmaBufLen;
    const uint32_t drainMs = (1000UL * frames + _format.sampleRate - 1) / _format.sampleRate + 1;
    if (now - _stateEnteredMs >= drainMs) requestSpeakerEnable(false);
  }
}

bool AudioManager::requestSpeakerEnable(bool enable) {
#if !DESKFLOW_ENABLE_AUDIO || !DESKFLOW_ENABLE_EXTERNAL_SPEAKER
  (void)enable;
  return false;
#else
  if (!enable) {
    _driver.end();
    clearRing();
    if (_powerState != AudioPowerState::Fault && _dmaBounce && _pcmRing) {
      _powerState = AudioPowerState::Idle;
    }
    return true;
  }
  if (_powerState == AudioPowerState::Ready || _powerState == AudioPowerState::WarmingUp) return true;
  if (!_dmaBounce || !_pcmRing || _powerState == AudioPowerState::ShuttingDown) return false;
  if (!_driver.begin(_format)) {
    enterFault();
    return false;
  }
  clearRing();
  _powerState = AudioPowerState::WarmingUp;
  _stateEnteredMs = millis();
  return true;
#endif
}

bool AudioManager::finishPlayback() {
  if (_powerState != AudioPowerState::Ready && _powerState != AudioPowerState::WarmingUp) return false;
  _finishWhenEmpty = true;
  return true;
}

bool AudioManager::setFormat(uint32_t sampleRate, uint8_t bitsPerSample, uint8_t channels) {
#if DESKFLOW_ENABLE_AUDIO
  if (_driver.isInitialized() || sampleRate < 8000 || sampleRate > 48000 ||
      bitsPerSample != 16 || (channels != 1 && channels != 2)) return false;
  _format.sampleRate = sampleRate;
  _format.bitsPerSample = bitsPerSample;
  _format.channels = channels;
  clearRing();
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

size_t AudioManager::submitPcm16(const int16_t* samples, size_t sampleCount) {
  if (!isReady() || !_dmaBounce || !samples || sampleCount == 0 || _format.bitsPerSample != 16 ||
      sampleCount % _format.channels != 0) return 0;

  const size_t count = sampleCount < DMA_BOUNCE_SAMPLES ? sampleCount : DMA_BOUNCE_SAMPLES;
  for (size_t i = 0; i < count; ++i) {
    _dmaBounce[i] = static_cast<int16_t>((int32_t(samples[i]) * _volumePct) / 100);
  }
  const size_t bytes = count * sizeof(int16_t);
  const size_t written = _driver.writeSamples(_dmaBounce, bytes);
  if (!_driver.isInitialized() || written > bytes || written % (sizeof(int16_t) * _format.channels) != 0) {
    enterFault();
    return 0;
  }
  return written;
}

size_t AudioManager::enqueueRingPcm16(const int16_t* samples, size_t sampleCount) {
  if ((_powerState != AudioPowerState::WarmingUp && !isReady()) || _finishWhenEmpty ||
      !_pcmRing || !samples || _format.bitsPerSample != 16 || sampleCount % _format.channels != 0) return 0;

  const size_t space = _ringCapacitySamples - _ringCount;
  size_t count = sampleCount < space ? sampleCount : space;
  count -= count % _format.channels;
  for (size_t i = 0; i < count; ++i) {
    _pcmRing[_ringHead] = samples[i];
    _ringHead = (_ringHead + 1) % _ringCapacitySamples;
  }
  _ringCount += count;
  return count;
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
