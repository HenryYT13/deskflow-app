#include "audio_manager.h"
#include "speaker_tone.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
unsigned long clockMs = 0;
size_t writeLimit = SIZE_MAX;
bool failInit = false;
bool failWrite = false;
std::vector<int16_t> played;
}

unsigned long millis() { return clockMs; }

AudioFormatConfig I2sAudioDriver::sanitizeConfig(const AudioFormatConfig& cfg) { return cfg; }
bool I2sAudioDriver::begin(const AudioFormatConfig& cfg) {
  assert(!_ampEnabled);
  _config = cfg;
  return _initialized = !failInit;
}
void I2sAudioDriver::end() { _ampEnabled = _initialized = false; }
void I2sAudioDriver::ensureAmpPinSafeLow() { _ampEnabled = false; }
void I2sAudioDriver::setAmplifierEnabled(bool enabled) {
  assert(!enabled || _initialized);
  _ampEnabled = enabled;
}
size_t I2sAudioDriver::writeSamples(const void* buffer, size_t bytes, uint32_t timeout) {
  assert(timeout == 0 && _initialized);
  if (failWrite) {
    end();
    return 0;
  }
  const size_t written = std::min(bytes, writeLimit);
  const auto* samples = static_cast<const int16_t*>(buffer);
  played.insert(played.end(), samples, samples + written / sizeof(int16_t));
  return written;
}

int main() {
  static_assert(DESKFLOW_ENABLE_AUDIO && DESKFLOW_ENABLE_EXTERNAL_SPEAKER);
  static_assert(I2S_AMP_EN_PIN == 18 && I2S_AMP_ACTIVE_HIGH == 1);
  static_assert(I2S_BCLK_PIN == 21 && I2S_LRCLK_PIN == 40 && I2S_DOUT_PIN == 41);

  SpeakerTone tone;
  assert(!tone.begin(0, 1000, 20));
  assert(!tone.begin(22050, 11025, 20));
  assert(!tone.begin(22050, 1000, UINT32_MAX));
  assert(!tone.begin(22050, 1000, 0));
  assert(tone.begin(22050, 1000, 750));
  assert(tone.read(nullptr, 100) == 0);
  std::vector<int16_t> testTone(16538);
  const size_t count = tone.read(testTone.data(), testTone.size());
  assert(count == 16537 && tone.finished());
  assert(testTone.front() == 0 && testTone[count - 1] == 0);
  int64_t sum = 0;
  for (size_t i = 0; i < count; ++i) {
    assert(testTone[i] >= -8192 && testTone[i] <= 8192);
    sum += testTone[i];
  }
  assert(sum > -1000 && sum < 1000);
  assert(*std::max_element(testTone.begin(), testTone.end()) > 8000);

  MemoryManager::begin();
  MemoryManager::resetForTest(true, 8192, 64);
  I2sAudioDriver driver;
  AudioManager audio(driver);
  assert(audio.begin());
  assert(audio.ringCapacitySamples() == 2048); // Forced PSRAM allocation failure.
  assert(!driver.isAmplifierEnabled() && !driver.isInitialized());
  assert(audio.enqueueRingPcm16(testTone.data(), 20) == 0);
  assert(!audio.setFormat(22050, 24, 1));
  failInit = true;
  assert(!audio.requestSpeakerEnable(true) && !driver.isAmplifierEnabled());
  failInit = false;
  assert(audio.requestSpeakerEnable(true) && !driver.isAmplifierEnabled());
  clockMs = 20;
  audio.update();
  assert(!driver.isAmplifierEnabled() && audio.powerState() == AudioPowerState::WarmingUp);
  clockMs = 0;
  assert(audio.enqueueRingPcm16(nullptr, 50) == 0);
  assert(audio.enqueueRingPcm16(testTone.data(), testTone.size()) == 2048);
  assert(audio.enqueueRingPcm16(testTone.data(), 1) == 0);
  audio.setVolumePercent(50);
  clockMs = 19;
  audio.update();
  assert(played.empty());
  clockMs = 20;
  writeLimit = 200;
  audio.update();
  assert(played.size() == 100 && audio.ringBufferedSamples() == 1948);
  assert(audio.enqueueRingPcm16(testTone.data() + 2048, 100) == 100); // Wrap.
  writeLimit = SIZE_MAX;
  assert(audio.finishPlayback());
  assert(audio.enqueueRingPcm16(testTone.data(), 1) == 0);
  audio.update();
  assert(played.size() == 2148 && audio.ringBufferedSamples() == 0);
  for (size_t i = 0; i < played.size(); ++i) assert(played[i] == testTone[i] / 2);
  assert(audio.powerState() == AudioPowerState::ShuttingDown && driver.isAmplifierEnabled());
  clockMs += 200;
  audio.update();
  assert(audio.powerState() == AudioPowerState::Idle && !driver.isAmplifierEnabled());
  assert(audio.requestSpeakerEnable(true));
  assert(audio.requestSpeakerEnable(false) && !driver.isInitialized());
  assert(audio.requestSpeakerEnable(true));
  assert(audio.enqueueRingPcm16(testTone.data(), 100) == 100);
  failWrite = true;
  clockMs += 20;
  audio.update();
  assert(audio.powerState() == AudioPowerState::Fault && !driver.isAmplifierEnabled());

  audio.end();
  MemoryManager::resetForTest(false, 1024, 0);
  assert(!audio.begin() && audio.powerState() == AudioPowerState::Fault);
  assert(!audio.requestSpeakerEnable(true) && !driver.isAmplifierEnabled());
  std::puts("ESP32-S3 speaker PCM and power tests passed");
}
