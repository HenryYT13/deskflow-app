#ifndef DESKFLOW_SD_AUDIO_PLAYER_H
#define DESKFLOW_SD_AUDIO_PLAYER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "audio_manager.h"
#include "storage_manager.h"

#if DESKFLOW_ENABLE_SDCARD && !defined(DESKFLOW_HOST_TEST)
#include <FS.h>
#include <SD.h>
#endif

/**
 * Non-blocking MicroSD RIFF/WAV (16-bit PCM, mono/stereo, 8–48 kHz) player.
 * Streams audio through AudioManager's AudioSource::LocalStorage PSRAM ring
 * and dedicated I2S DMA output task without blocking TFT or Wi-Fi callbacks.
 */
class SdAudioPlayer {
 public:
  SdAudioPlayer(StorageManager& storage, AudioManager& audio);
  ~SdAudioPlayer();

  bool playFile(const char* relativeOrFullPath);
  void stop();
  void setPaused(bool paused);
  void update();

  bool isPlaying() const { return _playing; }
  bool isPaused() const { return _paused; }
  const char* currentTrack() const { return _trackName; }
  uint32_t sampleRate() const { return _sampleRate; }
  uint8_t channels() const { return _channels; }
  uint8_t progressPercent() const;
  String listAudioFilesJson() const;

 private:
  StorageManager& _storage;
  AudioManager& _audio;
  bool _playing = false;
  bool _paused = false;
  uint32_t _sampleRate = 0;
  uint8_t _channels = 0;
  uint32_t _dataSizeBytes = 0;
  uint32_t _bytesRead = 0;
  char _trackName[96] = {0};

#if DESKFLOW_ENABLE_SDCARD && !defined(DESKFLOW_HOST_TEST)
  File _file;
#endif
};

#endif  // DESKFLOW_SD_AUDIO_PLAYER_H
