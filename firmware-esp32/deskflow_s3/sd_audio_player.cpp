#include "sd_audio_player.h"
#include <string.h>

namespace {
constexpr size_t WAV_CHUNK_SAMPLES = 512;

static uint16_t readLe16(const uint8_t* p) {
  return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

static uint32_t readLe32(const uint8_t* p) {
  return static_cast<uint32_t>(p[0]) |
         (static_cast<uint32_t>(p[1]) << 8) |
         (static_cast<uint32_t>(p[2]) << 16) |
         (static_cast<uint32_t>(p[3]) << 24);
}
}  // namespace

SdAudioPlayer::SdAudioPlayer(StorageManager& storage, AudioManager& audio)
    : _storage(storage), _audio(audio) {}

SdAudioPlayer::~SdAudioPlayer() {
  stop();
}

uint8_t SdAudioPlayer::progressPercent() const {
  if (!_playing || _dataSizeBytes == 0) return 0;
  uint64_t pct = (static_cast<uint64_t>(_bytesRead) * 100ULL) / _dataSizeBytes;
  return (pct > 100ULL) ? 100 : static_cast<uint8_t>(pct);
}

bool SdAudioPlayer::playFile(const char* relativeOrFullPath) {
#if DESKFLOW_ENABLE_SDCARD && DESKFLOW_ENABLE_AUDIO && DESKFLOW_ENABLE_EXTERNAL_SPEAKER && !defined(DESKFLOW_HOST_TEST)
  stop();
  if (!relativeOrFullPath || relativeOrFullPath[0] == '\0' || !_storage.isReady()) {
    return false;
  }

  char fullPath[128] = {0};
  if (relativeOrFullPath[0] == '/') {
    strncpy(fullPath, relativeOrFullPath, sizeof(fullPath) - 1);
  } else if (!_storage.resolvePath(StorageArea::Audio, relativeOrFullPath, fullPath, sizeof(fullPath)) ||
             !SD.exists(fullPath)) {
    if (!_storage.resolvePath(StorageArea::Music, relativeOrFullPath, fullPath, sizeof(fullPath))) {
      return false;
    }
  }

  // Reject path traversal
  if (strstr(fullPath, "..") != nullptr) return false;

  _file = SD.open(fullPath, FILE_READ);
  if (!_file || _file.isDirectory()) {
    if (_file) _file.close();
    return false;
  }

  // Parse RIFF/WAVE header cleanly across optional metadata chunks
  uint8_t riff[12];
  if (_file.read(riff, sizeof(riff)) != sizeof(riff) ||
      memcmp(riff, "RIFF", 4) != 0 || memcmp(riff + 8, "WAVE", 4) != 0) {
    _file.close();
    return false;
  }

  bool gotFmt = false;
  bool gotData = false;
  uint16_t audioFmt = 0;
  uint16_t numChannels = 0;
  uint32_t sampleRate = 0;
  uint16_t bitsPerSample = 0;
  uint32_t dataBytes = 0;

  while (_file.available() >= 8) {
    uint8_t hdr[8];
    if (_file.read(hdr, 8) != 8) break;
    const uint32_t chunkSize = readLe32(hdr + 4);
    if (memcmp(hdr, "fmt ", 4) == 0 && chunkSize >= 16) {
      uint8_t fmtBuf[16];
      if (_file.read(fmtBuf, 16) != 16) break;
      audioFmt = readLe16(fmtBuf + 0);
      numChannels = readLe16(fmtBuf + 2);
      sampleRate = readLe32(fmtBuf + 4);
      bitsPerSample = readLe16(fmtBuf + 14);
      if (chunkSize > 16) {
        _file.seek(_file.position() + (chunkSize - 16));
      }
      gotFmt = true;
    } else if (memcmp(hdr, "data", 4) == 0) {
      dataBytes = chunkSize;
      gotData = true;
      break;
    } else {
      const uint32_t skip = chunkSize + (chunkSize & 1U);
      if (!_file.seek(_file.position() + skip)) break;
    }
  }

  if (!gotFmt || !gotData || audioFmt != 1 || bitsPerSample != 16 ||
      (numChannels != 1 && numChannels != 2) || sampleRate < 8000 || sampleRate > 48000 ||
      dataBytes == 0) {
    _file.close();
    return false;
  }

  if (!_audio.acquireSource(AudioSource::LocalStorage, sampleRate, 16, 1, /*allowPreempt=*/true)) {
    _file.close();
    return false;
  }

  _sampleRate = sampleRate;
  _channels = static_cast<uint8_t>(numChannels);
  _dataSizeBytes = dataBytes;
  _bytesRead = 0;
  _paused = false;
  _playing = true;
  const char* base = strrchr(fullPath, '/');
  strncpy(_trackName, base ? (base + 1) : fullPath, sizeof(_trackName) - 1);
  _trackName[sizeof(_trackName) - 1] = '\0';
  return true;
#else
  (void)relativeOrFullPath;
  return false;
#endif
}

void SdAudioPlayer::stop() {
#if DESKFLOW_ENABLE_SDCARD && !defined(DESKFLOW_HOST_TEST)
  if (_file) {
    _file.close();
  }
#endif
  if (_playing) {
    _audio.releaseSource(AudioSource::LocalStorage);
  }
  _playing = false;
  _paused = false;
  _sampleRate = 0;
  _channels = 0;
  _dataSizeBytes = 0;
  _bytesRead = 0;
  _trackName[0] = '\0';
}

void SdAudioPlayer::setPaused(bool paused) {
  if (!_playing) return;
  _paused = paused;
  _audio.setStreamPaused(AudioSource::LocalStorage, paused);
}

void SdAudioPlayer::update() {
#if DESKFLOW_ENABLE_SDCARD && DESKFLOW_ENABLE_AUDIO && DESKFLOW_ENABLE_EXTERNAL_SPEAKER && !defined(DESKFLOW_HOST_TEST)
  if (!_playing) return;
  if (!_audio.isSourceActive(AudioSource::LocalStorage)) {
    // Preempted by a higher-priority source (e.g., Alarm or AirPlay)
    if (_file) _file.close();
    _playing = false;
    _paused = false;
    _trackName[0] = '\0';
    return;
  }
  if (_paused) return;

  // Refill PSRAM ring in bounded chunks so loop() stays responsive
  int16_t raw[WAV_CHUNK_SAMPLES * 2];
  for (int iter = 0; iter < 4; ++iter) {
    const size_t ringFree = _audio.ringCapacitySamples() - _audio.ringBufferedSamples();
    if (ringFree < WAV_CHUNK_SAMPLES) break;

    const uint32_t remaining = (_bytesRead < _dataSizeBytes) ? (_dataSizeBytes - _bytesRead) : 0;
    if (remaining == 0) {
      if (_audio.ringBufferedSamples() == 0) {
        stop();
      }
      break;
    }

    const size_t frameBytes = static_cast<size_t>(_channels) * sizeof(int16_t);
    size_t wantBytes = WAV_CHUNK_SAMPLES * frameBytes;
    if (wantBytes > remaining) wantBytes = remaining;
    wantBytes -= (wantBytes % frameBytes);
    if (wantBytes == 0) {
      stop();
      break;
    }

    const size_t got = _file.read(reinterpret_cast<uint8_t*>(raw), wantBytes);
    if (got < frameBytes) {
      stop();
      break;
    }
    _bytesRead += static_cast<uint32_t>(got);
    const size_t frames = got / frameBytes;
    if (_channels == 2) {
      _audio.enqueueStereoDownmixPcm16(AudioSource::LocalStorage, raw, frames);
    } else {
      _audio.enqueueRingPcm16(raw, frames);
    }
  }
#endif
}

String SdAudioPlayer::listAudioFilesJson() const {
#if DESKFLOW_ENABLE_SDCARD && !defined(DESKFLOW_HOST_TEST)
  if (!_storage.isReady()) return "[]";
  String out = "[";
  bool first = true;
  const StorageArea areas[2] = {StorageArea::Audio, StorageArea::Music};
  for (int a = 0; a < 2; ++a) {
    const char* dirPath = StorageManager::areaDirectory(areas[a]);
    File dir = SD.open(dirPath);
    if (!dir || !dir.isDirectory()) {
      if (dir) dir.close();
      continue;
    }
    File f = dir.openNextFile();
    while (f) {
      if (!f.isDirectory()) {
        String name = String(f.name());
        String lower = name;
        lower.toLowerCase();
        if (lower.endsWith(".wav")) {
          if (!first) out += ",";
          first = false;
          String fullPath = name.startsWith("/") ? name : (String(dirPath) + "/" + name);
          fullPath.replace("\"", "");
          out += "{\"path\":\"" + fullPath + "\",\"size\":" + String(static_cast<unsigned long>(f.size())) + "}";
        }
      }
      f.close();
      f = dir.openNextFile();
    }
    dir.close();
  }
  out += "]";
  return out;
#else
  return "[]";
#endif
}
