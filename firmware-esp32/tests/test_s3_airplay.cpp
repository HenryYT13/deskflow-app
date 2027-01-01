#include "airplay_alac.h"
#include "airplay_dmap.h"
#include "airplay_raop.h"
#include "airplay_receiver.h"
#include "audio_manager.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
unsigned long clockMs = 0;
std::vector<int16_t> played;
uint32_t lastSampleRate = 0;
uint8_t lastChannels = 0;
uint8_t lastDmaBufCount = 0;
}

unsigned long millis() { return clockMs; }

AudioFormatConfig I2sAudioDriver::sanitizeConfig(const AudioFormatConfig& cfg) { return cfg; }
bool I2sAudioDriver::begin(const AudioFormatConfig& cfg) {
  assert(!_ampEnabled);
  _config = cfg;
  lastSampleRate = cfg.sampleRate;
  lastChannels = cfg.channels;
  lastDmaBufCount = cfg.dmaBufCount;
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

static void appendBe32(std::vector<uint8_t>& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  out.push_back(static_cast<uint8_t>(v & 0xFF));
}

static void appendDmapTag(std::vector<uint8_t>& out, const char tag[4], const char* val) {
  out.insert(out.end(), tag, tag + 4);
  const size_t len = std::strlen(val);
  appendBe32(out, static_cast<uint32_t>(len));
  out.insert(out.end(), val, val + len);
}

int main() {
  // 1. Instance name formatting (<12HEXMAC>@DeskFlow)
  const uint8_t mac[6] = {0x1C, 0xE4, 0xCB, 0xAF, 0xD1, 0x7C};
  char inst[64];
  df_raop_format_instance_name(inst, sizeof(inst), mac, "DeskFlow");
  assert(std::strcmp(inst, "1CE4CBAFD17C@DeskFlow") == 0);

  // 2. Safe volume mapping (quadratic perceptual curve + power-supply ceiling enforced)
  assert(AirPlayReceiver::mapAirPlayDbToSafePercent(-144.0f, 25) == 0);
  assert(AirPlayReceiver::mapAirPlayDbToSafePercent(-30.0f, 25) == 1);
  assert(AirPlayReceiver::mapAirPlayDbToSafePercent(-15.0f, 25) == 6);  // 0.5^2 * 25 = 6.25 -> 6
  assert(AirPlayReceiver::mapAirPlayDbToSafePercent(0.0f, 25) == 25);
  assert(AirPlayReceiver::mapAirPlayDbToSafePercent(5.0f, 25) == 25);

  // 3. DMAP metadata parsing (including UTF-8 Vietnamese title & truncated guard)
  std::vector<uint8_t> inner;
  appendDmapTag(inner, "minm", "Nắng Ấm Xa Dần");
  appendDmapTag(inner, "asar", "Sơn Tùng M-TP");
  appendDmapTag(inner, "asal", "DeskFlow Demo");
  std::vector<uint8_t> mlit = {'m', 'l', 'i', 't'};
  appendBe32(mlit, static_cast<uint32_t>(inner.size()));
  mlit.insert(mlit.end(), inner.begin(), inner.end());

  df_dmap_metadata_t meta{};
  assert(df_dmap_parse_metadata(mlit.data(), mlit.size(), &meta));
  assert(meta.has_title && std::strcmp(meta.title, "Nắng Ấm Xa Dần") == 0);
  assert(meta.has_artist && std::strcmp(meta.artist, "Sơn Tùng M-TP") == 0);
  assert(meta.has_album && std::strcmp(meta.album, "DeskFlow Demo") == 0);

  df_dmap_metadata_t bad{};
  const uint8_t trunc[6] = {'m', 'l', 'i', 't', 0, 10};
  assert(!df_dmap_parse_metadata(trunc, sizeof(trunc), &bad));

  // 4. ALAC decoder initialization from standard AirPlay SDP fmtp
  const int fmtp[12] = {96, 352, 0, 16, 40, 10, 14, 2, 255, 0, 0, 44100};
  alac_file* alac = df_alac_create_from_fmtp(fmtp);
  assert(alac != nullptr);
  assert(alac->setinfo_max_samples_per_frame == 352);
  assert(alac->setinfo_sample_size == 16);
  assert(alac->numchannels == 2);
  alac_free(alac);

  // 5. AudioManager multi-source I2S ownership arbitration & stereo->mono downmix
  MemoryManager::begin();
  MemoryManager::resetForTest(true, 32768, 512 * 1024);
  I2sAudioDriver driver;
  AudioManager audio(driver);
  assert(audio.begin());

  // SystemTone acquires I2S at default 22050 Hz
  assert(audio.requestSpeakerEnable(true));
  assert(audio.activeSource() == AudioSource::SystemTone);
  assert(lastSampleRate == DESKFLOW_AUDIO_SAMPLE_RATE);

  // AirPlay without preempt fails while SystemTone owns I2S
  assert(!audio.acquireSource(AudioSource::AirPlay, 44100, 16, 1, false, 12));
  assert(audio.activeSource() == AudioSource::SystemTone);

  // AirPlay with preempt cleanly takes over I2S at 44100 Hz mono, 12 DMA bufs
  assert(audio.acquireSource(AudioSource::AirPlay, 44100, 16, 1, true, 12));
  assert(audio.activeSource() == AudioSource::AirPlay);
  assert(lastSampleRate == 44100);
  assert(lastChannels == 1);
  assert(lastDmaBufCount == 12);

  // While AirPlay owns I2S, SystemTone CANNOT steal or disable I2S
  assert(!audio.requestSpeakerEnable(true));
  assert(!audio.requestSpeakerEnable(false));
  assert(audio.activeSource() == AudioSource::AirPlay);
  assert(driver.isInitialized());

  // Stereo downmix (L=10000, R=2000 -> mono=6000) + safe cap at 50% -> output 3000
  audio.setSafeVolumeCapPercent(50);
  audio.setVolumePercent(100);  // Must be clamped to 50%
  assert(audio.effectiveVolumePercent() == 50);

  const int16_t stereo[4] = {10000, 2000, -8000, -4000};
  // Non-owner source rejected
  assert(audio.enqueueStereoDownmixPcm16(AudioSource::DlnaUpnp, stereo, 2) == 0);
  assert(audio.enqueueStereoDownmixPcm16(AudioSource::AirPlay, stereo, 2) == 2);

  played.clear();
  clockMs = 25;
  audio.update();
  assert(played.size() == 2);
  assert(played[0] == 3000);   // ((10000+2000)/2) * 50% = 3000
  assert(played[1] == -3000);  // ((-8000-4000)/2) * 50% = -3000

  // Pause & flush keep ownership without tearing down I2S
  audio.setStreamPaused(AudioSource::AirPlay, true);
  assert(audio.activeSource() == AudioSource::AirPlay);
  assert(!driver.isAmplifierEnabled());
  assert(driver.isInitialized());

  // Release AirPlay restores Idle + default 22050 Hz for SystemTone
  audio.releaseSource(AudioSource::AirPlay);
  assert(audio.activeSource() == AudioSource::None);
  assert(!driver.isInitialized());
  assert(audio.requestSpeakerEnable(true));
  assert(audio.activeSource() == AudioSource::SystemTone);
  assert(lastSampleRate == DESKFLOW_AUDIO_SAMPLE_RATE);

  // 6. AirPlayReceiver volume clamp behavior
  AirPlayReceiver ap;
  assert(ap.begin(audio, "DeskFlow", 5000, 70));
  ap.adjustVolumeDelta(100);
  assert(ap.snapshot().volumePct == 70);
  ap.adjustVolumeDelta(-200);
  assert(ap.snapshot().volumePct == 0);

  // 7. DACP command names, instance matching (case-insensitive), and HTTP/1.1 request formatting
  assert(std::strcmp(df_raop_dacp_cmd_name(DF_DACP_PLAYPAUSE), "playpause") == 0);
  assert(std::strcmp(df_raop_dacp_cmd_name(DF_DACP_PLAY), "play") == 0);
  assert(std::strcmp(df_raop_dacp_cmd_name(DF_DACP_PAUSE), "pause") == 0);
  assert(std::strcmp(df_raop_dacp_cmd_name(DF_DACP_NEXT), "nextitem") == 0);
  assert(std::strcmp(df_raop_dacp_cmd_name(DF_DACP_PREV), "previtem") == 0);
  assert(df_raop_dacp_instance_matches("iTunes_Ctrl_1A2B3C4D5E6F7890", "1a2b3c4d5e6f7890"));
  assert(!df_raop_dacp_instance_matches("iTunes_Ctrl_DEADBEEF", "1A2B3C4D"));
  char dacpReq[256];
  int reqLen = df_raop_format_dacp_request(dacpReq, sizeof(dacpReq), "nextitem",
                                           "192.168.43.10", 51234, "3249871234");
  assert(reqLen > 0);
  assert(std::strstr(dacpReq, "GET /ctrl-int/1/nextitem HTTP/1.1\r\n") != nullptr);
  assert(std::strstr(dacpReq, "Host: 192.168.43.10:51234\r\n") != nullptr);
  assert(std::strstr(dacpReq, "Active-Remote: 3249871234\r\n") != nullptr);
  assert(std::strstr(dacpReq, "Connection: close\r\n\r\n") != nullptr);
  assert(df_raop_format_dacp_request(dacpReq, sizeof(dacpReq), "nextitem", "", 51234, "123") == -1);

  audio.end();
  std::puts("ESP32-S3 AirPlay RAOP, DACP, ALAC, DMAP, and AudioManager arbitration tests passed");
  return 0;
}
