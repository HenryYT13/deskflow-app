#include "audio_manager.h"
#include "audio_output.h"
#include "alarm_tune.h"
#include "melody.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
unsigned long clockMs = 0;
std::vector<int16_t> played;
uint32_t lastSampleRate = 0;
uint8_t lastChannels = 0;
AudioManager* gAudio = nullptr;
}

unsigned long millis() { return clockMs; }

AudioFormatConfig I2sAudioDriver::sanitizeConfig(const AudioFormatConfig& cfg) { return cfg; }
bool I2sAudioDriver::begin(const AudioFormatConfig& cfg) {
  assert(!_ampEnabled);
  _config = cfg;
  lastSampleRate = cfg.sampleRate;
  lastChannels = cfg.channels;
  return _initialized = true;
}
void I2sAudioDriver::end() { _ampEnabled = _initialized = false; }
void I2sAudioDriver::ensureAmpPinSafeLow() { _ampEnabled = false; }
void I2sAudioDriver::setAmplifierEnabled(bool enabled) {
  assert(!enabled || _initialized);
  _ampEnabled = enabled;
}
size_t I2sAudioDriver::writeSamples(const void* buffer, size_t bytes, uint32_t) {
  assert(_initialized);
  const auto* samples = static_cast<const int16_t*>(buffer);
  played.insert(played.end(), samples, samples + bytes / sizeof(int16_t));
  return bytes;
}

void deskflowAudioTone(uint16_t frequencyHz) {
  assert(gAudio != nullptr);
  gAudio->startTone(frequencyHz, false);
}

void deskflowAudioTonePreempt(uint16_t frequencyHz) {
  assert(gAudio != nullptr);
  gAudio->startTone(frequencyHz, true);
}

void deskflowAudioStopTone() {
  assert(gAudio != nullptr);
  gAudio->stopTone();
}

static std::string readFileText(const char* path) {
  std::ifstream in(path);
  assert(in.good());
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

int main() {
  MemoryManager::begin();
  MemoryManager::resetForTest(true, 65536, 512 * 1024);

  I2sAudioDriver driver;
  AudioManager audio(driver);
  gAudio = &audio;
  assert(audio.begin());

  // 1. Default safe SystemTone volume produces clearly audible non-zero PCM
  audio.setToneVolumePercent(DESKFLOW_TONE_DEFAULT_VOLUME_PCT, DESKFLOW_TONE_MAX_VOLUME_PCT);
  assert(audio.toneVolumePercent() == DESKFLOW_TONE_DEFAULT_VOLUME_PCT);
  assert(audio.toneSafeVolumeCapPercent() == DESKFLOW_TONE_MAX_VOLUME_PCT);
  assert(audio.effectiveVolumePercent() == DESKFLOW_TONE_DEFAULT_VOLUME_PCT);

  played.clear();
  clockMs = 100;
  assert(audio.startTone(880, false));
  assert(audio.activeSource() == AudioSource::SystemTone);
  assert(lastSampleRate == DESKFLOW_AUDIO_SAMPLE_RATE);
  assert(lastChannels == 1);
  clockMs += 25;
  audio.update();
  assert(driver.isAmplifierEnabled());
  clockMs += 15;
  audio.update();
  assert(!played.empty());
  int16_t maxSample = 0;
  for (int16_t s : played) {
    int16_t a = (s < 0) ? static_cast<int16_t>(-s) : s;
    if (a > maxSample) maxSample = a;
  }
  // Peak must be clearly audible (> 8000 at 55% * 0.62 * 32767 ~= 11173), yet safely capped below brownout (< 20000)
  assert(maxSample > 8000 && maxSample < 20000);
  audio.stopTone();

  // 2. AirPlay low-volume cap MUST NOT leak into SystemTone after release or preemption
  assert(audio.acquireSource(AudioSource::AirPlay, 44100, 16, 1, true, 12));
  audio.setSafeVolumeCapPercent(25);
  audio.setVolumePercent(12);
  assert(audio.effectiveVolumePercent() == 12);

  // Non-preemptive tone cannot steal AirPlay
  assert(!audio.startTone(440, false));
  assert(audio.activeSource() == AudioSource::AirPlay);

  // Preemptive tone (alarm or user-commanded audio) cleanly takes over and restores tone volume + 22050 Hz mono
  assert(audio.startTone(1000, true));
  assert(audio.activeSource() == AudioSource::SystemTone);
  assert(lastSampleRate == DESKFLOW_AUDIO_SAMPLE_RATE);
  assert(lastChannels == 1);
  assert(audio.effectiveVolumePercent() == DESKFLOW_TONE_DEFAULT_VOLUME_PCT);
  assert(audio.safeVolumeCapPercent() == DESKFLOW_TONE_MAX_VOLUME_PCT);

  // Release from AirPlay also restores SystemTone volume
  assert(audio.acquireSource(AudioSource::AirPlay, 44100, 16, 1, true, 12));
  audio.setSafeVolumeCapPercent(25);
  audio.setVolumePercent(12);
  audio.releaseSource(AudioSource::AirPlay);
  assert(audio.activeSource() == AudioSource::None);
  assert(audio.effectiveVolumePercent() == DESKFLOW_TONE_DEFAULT_VOLUME_PCT);

  // 3. Built-in SMF MIDI parser & playback with original C-E-G-C jingle (SAMPLE_MELODY_MID)
  // 6 notes + 5 inter-note rests = 11 entries
  assert(melodyStart(SAMPLE_MELODY_MID, sizeof(SAMPLE_MELODY_MID)));
  assert(melodyCount == 11);
  assert(melodyNotes[0].freq >= 260 && melodyNotes[0].freq <= 264);  // C4 = 262 Hz
  assert(melodyNotes[1].freq == 0);                                  // rest
  assert(melodyNotes[2].freq >= 328 && melodyNotes[2].freq <= 332);  // E4 = 330 Hz
  assert(melodyNotes[4].freq >= 390 && melodyNotes[4].freq <= 394);  // G4 = 392 Hz
  assert(melodyNotes[6].freq >= 521 && melodyNotes[6].freq <= 525);  // C5 = 523 Hz

  played.clear();
  clockMs = 1000;
  for (int step = 0; step < 80 && melodyPlaying; ++step) {
    melodyUpdate(true);
    audio.update();
    clockMs += 25;
  }
  assert(!played.empty());
  melodyStop();
  assert(!melodyPlaying);

  // 4. Alarm tune preempts LocalStorage (MicroSD) cleanly
  assert(audio.acquireSource(AudioSource::LocalStorage, 44100, 16, 1, true, 8));
  assert(audio.activeSource() == AudioSource::LocalStorage);
  alarmTuneStart();
  clockMs += 50;
  assert(alarmTuneUpdate(true));
  assert(audio.activeSource() == AudioSource::SystemTone);
  assert(audio.isToneActive());
  alarmTuneStop();
  assert(!alarmTuneIsPlaying());

  // 5. Emergency stopAllAudio() silences everything cleanly and returns to Idle
  assert(audio.startTone(2400, true));
  audio.stopAllAudio();
  assert(audio.activeSource() == AudioSource::None);
  assert(audio.powerState() == AudioPowerState::Idle);
  assert(!audio.isToneActive());
  assert(!driver.isInitialized());
  assert(!driver.isAmplifierEnabled());

  // 6. Source contract checks: recursive mutex API match, SystemTone output task, 16KB MQTT buffer, audio ack
  const std::string audioMgrSrc = readFileText("../deskflow_s3/audio_manager.cpp");
  assert(audioMgrSrc.find("xSemaphoreCreateRecursiveMutex") != std::string::npos);
  assert(audioMgrSrc.find("xSemaphoreTakeRecursive") != std::string::npos);
  assert(audioMgrSrc.find("xSemaphoreGiveRecursive") != std::string::npos);
  assert(audioMgrSrc.find("xSemaphoreTake(_mutex") == std::string::npos);
  assert(audioMgrSrc.find("xSemaphoreGive(_mutex") == std::string::npos);
  assert(audioMgrSrc.find("source == AudioSource::SystemTone") != std::string::npos);

  const std::string s3Ino = readFileText("../deskflow_s3/deskflow_s3.ino");
  assert(s3Ino.find("mqtt.setBufferSize(16384)") != std::string::npos);
  assert(s3Ino.find("deskflow/audio/ack") != std::string::npos);
  assert(s3Ino.find("deskflow/timer") != std::string::npos);
  assert(s3Ino.find("audioManager.stopAllAudio()") != std::string::npos);

  const std::string classicIno = readFileText("../khkt/khkt.ino");
  assert(classicIno.find("mqtt.setBufferSize(16384)") != std::string::npos);
  assert(classicIno.find("deskflow/audio/ack") != std::string::npos);

  const std::string alarmTuneSrc = readFileText("../deskflow_s3/alarm_tune.cpp");
  assert(alarmTuneSrc.find("#if !DESKFLOW_ENABLE_EXTERNAL_SPEAKER") != std::string::npos);

  audio.end();
  std::puts("ESP32-S3 audio playback, melody, alarm tune, arbitration, and source contract tests passed");
  return 0;
}
