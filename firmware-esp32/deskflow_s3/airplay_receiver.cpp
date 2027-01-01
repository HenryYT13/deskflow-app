#include "airplay_receiver.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const char* AirPlayReceiver::stateName(AirPlayState state) {
  switch (state) {
    case AirPlayState::Disabled:  return "disabled";
    case AirPlayState::Idle:      return "idle";
    case AirPlayState::Connected: return "connected";
    case AirPlayState::Buffering: return "buffering";
    case AirPlayState::Playing:   return "playing";
    case AirPlayState::Paused:    return "paused";
    default:                      return "unknown";
  }
}

uint8_t AirPlayReceiver::mapAirPlayDbToSafePercent(float db, uint8_t safeMaxPct) {
  if (safeMaxPct > 100) safeMaxPct = 100;
  if (safeMaxPct == 0) return 0;
  if (db <= -140.0f) return 0;  // AirPlay mute (-144.0 dB)
  if (db < -30.0f) db = -30.0f;
  if (db > 0.0f) db = 0.0f;
  // Perceptual quadratic curve mapped onto [1..safeMaxPct] for gentle power draw
  const float norm = (db + 30.0f) / 30.0f;
  const float curved = norm * norm;
  int pct = static_cast<int>(lroundf(curved * static_cast<float>(safeMaxPct)));
  if (pct < 1) pct = 1;
  if (pct > safeMaxPct) pct = safeMaxPct;
  return static_cast<uint8_t>(pct);
}

AirPlayReceiver::~AirPlayReceiver() {
  end();
}

bool AirPlayReceiver::lock(uint32_t timeoutMs) const {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex != nullptr) {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(timeoutMs)) != pdTRUE) {
      ++_lockTimeouts;
      return false;
    }
  }
#else
  (void)timeoutMs;
#endif
  return true;
}

void AirPlayReceiver::unlock() const {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex != nullptr) {
    xSemaphoreGive(_mutex);
  }
#endif
}

bool AirPlayReceiver::begin(AudioManager& audio,
                            const char* deviceName,
                            uint16_t rtspPort,
                            uint8_t safeMaxVolumePct) {
  end();
  _audio = &audio;
  strncpy(_deviceName, (deviceName && deviceName[0]) ? deviceName : "DeskFlow",
          sizeof(_deviceName) - 1);
  _deviceName[sizeof(_deviceName) - 1] = '\0';
  _rtspPort = rtspPort ? rtspPort : DF_RAOP_DEFAULT_PORT;
  _safeMaxVolPct = (safeMaxVolumePct > 100) ? 100 : safeMaxVolumePct;
  _volumePct = (DESKFLOW_AIRPLAY_DEFAULT_VOLUME_PCT <= _safeMaxVolPct)
                   ? DESKFLOW_AIRPLAY_DEFAULT_VOLUME_PCT
                   : _safeMaxVolPct;

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex == nullptr) {
    _mutex = xSemaphoreCreateMutex();
  }
#endif

  if (lock()) {
    _state = AirPlaySnapshot{};
    _state.safeMaxVolumePct = _safeMaxVolPct;
    _state.volumePct = _volumePct;
#if defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY
    _state.enabled = true;
    _state.state = AirPlayState::Idle;
    _initialized = true;
#else
    _state.enabled = false;
    _state.state = AirPlayState::Disabled;
    _initialized = false;
#endif
    unlock();
  }

  return _initialized;
}

void AirPlayReceiver::end() {
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (_raop != nullptr) {
    df_raop_stop(_raop);
    _raop = nullptr;
  }
  releaseJitterBuffer();
#endif
  if (_audio != nullptr) {
    _audio->releaseSource(AudioSource::AirPlay);
  }
  if (lock()) {
    _state.serviceRunning = false;
    _state.mdnsRegistered = false;
    _state.state = _state.enabled ? AirPlayState::Idle : AirPlayState::Disabled;
    _uiDirty = true;
    unlock();
  }
  _initialized = false;
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_mutex != nullptr) {
    vSemaphoreDelete(_mutex);
    _mutex = nullptr;
  }
#endif
}

void AirPlayReceiver::onWifiConnected(uint32_t localIpv4NetOrder, const uint8_t mac[6]) {
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (!_initialized || localIpv4NetOrder == 0 || mac == nullptr) return;
  if (_raop == nullptr) {
    df_raop_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.device_name = _deviceName;
    cfg.rtsp_port = _rtspPort;
    cfg.local_ipv4 = localIpv4NetOrder;
    memcpy(cfg.mac, mac, 6);
    cfg.user_ctx = this;
    cfg.event_cb = &AirPlayReceiver::onRaopEvent;
    cfg.pcm_cb = &AirPlayReceiver::onRaopPcm;
    _raop = df_raop_start(&cfg);
  } else {
    df_raop_update_network(_raop, localIpv4NetOrder, mac);
  }
  if (lock()) {
    _state.serviceRunning = (_raop != nullptr);
    _state.mdnsRegistered = df_raop_is_mdns_registered(_raop);
    _uiDirty = true;
    unlock();
  }
#else
  (void)localIpv4NetOrder;
  (void)mac;
#endif
}

void AirPlayReceiver::onWifiDisconnected() {
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (_raop != nullptr) {
    df_raop_disconnect_session(_raop);
  }
  if (lock()) {
    _state.mdnsRegistered = false;
    _uiDirty = true;
    unlock();
  }
#endif
}

void AirPlayReceiver::update() {
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (!_initialized || _raop == nullptr) return;
  const unsigned long now = millis();
  if (now - _lastDiagMs >= 15000UL) {
    _lastDiagMs = now;
    df_raop_stats_t rstats;
    if (df_raop_get_stats(_raop, &rstats)) {
      AirPlayState st = AirPlayState::Idle;
      if (lock()) {
        _state.packetsReceived = rstats.packets_received;
        _state.packetsResent = rstats.packets_resent;
        _state.packetsDropped = rstats.packets_dropped;
        _state.rtpBufferedFrames = rstats.rtp_buffered_frames;
        st = _state.state;
        unlock();
      }

      if (st == AirPlayState::Playing || st == AirPlayState::Buffering) {
        const AudioDiagnostics ad = _audio ? _audio->diagnostics() : AudioDiagnostics{};
        const MemoryStats ms = MemoryManager::getStats();
        Serial.printf("[AIRPLAY] st=%s vol=%u%% rtp=%lu/%lu drop=%lu ring=%u/%u ovr=%lu und=%lu dma_und=%lu int=%u(max=%u) psram=%u\n",
                      stateName(st),
                      static_cast<unsigned>(ad.volumePct),
                      static_cast<unsigned long>(rstats.packets_received),
                      static_cast<unsigned long>(rstats.rtp_buffered_frames),
                      static_cast<unsigned long>(rstats.packets_dropped),
                      static_cast<unsigned>(ad.ringBufferedSamples),
                      static_cast<unsigned>(ad.ringCapacitySamples),
                      static_cast<unsigned long>(ad.ringOverruns),
                      static_cast<unsigned long>(ad.ringUnderruns),
                      static_cast<unsigned long>(ad.dmaUnderruns),
                      static_cast<unsigned>(ms.internalSram.freeBytes),
                      static_cast<unsigned>(ms.internalSram.largestFreeBlock),
                      static_cast<unsigned>(ms.onboardPsram.freeBytes));
      }
    }
  }
#endif
}

bool AirPlayReceiver::isRunning() const {
  if (!lock()) return false;
  bool r = _state.serviceRunning;
  unlock();
  return r;
}

bool AirPlayReceiver::isSessionActive() const {
  if (!lock()) return false;
  bool a = (_state.state == AirPlayState::Connected ||
            _state.state == AirPlayState::Buffering ||
            _state.state == AirPlayState::Playing ||
            _state.state == AirPlayState::Paused);
  unlock();
  return a;
}

bool AirPlayReceiver::isPlaying() const {
  if (!lock()) return false;
  bool p = (_state.state == AirPlayState::Playing);
  unlock();
  return p;
}

bool AirPlayReceiver::consumeUiDirty() {
  if (!lock()) return false;
  bool d = _uiDirty;
  _uiDirty = false;
  unlock();
  return d;
}

void AirPlayReceiver::adjustVolumeDelta(int deltaPct) {
  if (!lock()) return;
  int next = static_cast<int>(_volumePct) + deltaPct;
  if (next < 0) next = 0;
  if (next > _safeMaxVolPct) next = _safeMaxVolPct;
  _volumePct = static_cast<uint8_t>(next);
  _state.volumePct = _volumePct;
  _uiDirty = true;
  unlock();
  if (_audio != nullptr && _audio->isSourceActive(AudioSource::AirPlay)) {
    _audio->setVolumePercent(_volumePct);
  }
}

bool AirPlayReceiver::sendRemoteCommand(AirPlayRemoteCmd cmd) {
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (!_initialized || _raop == nullptr || !isSessionActive()) return false;
  df_raop_dacp_cmd_t raopCmd = DF_DACP_PLAYPAUSE;
  switch (cmd) {
    case AirPlayRemoteCmd::PlayPause:  raopCmd = DF_DACP_PLAYPAUSE; break;
    case AirPlayRemoteCmd::Play:       raopCmd = DF_DACP_PLAY; break;
    case AirPlayRemoteCmd::Pause:      raopCmd = DF_DACP_PAUSE; break;
    case AirPlayRemoteCmd::Next:       raopCmd = DF_DACP_NEXT; break;
    case AirPlayRemoteCmd::Prev:       raopCmd = DF_DACP_PREV; break;
    case AirPlayRemoteCmd::VolumeUp:   raopCmd = DF_DACP_VOLUME_UP; break;
    case AirPlayRemoteCmd::VolumeDown: raopCmd = DF_DACP_VOLUME_DOWN; break;
    default: return false;
  }
  // Non-blocking enqueue to df_ap_dacp worker; never fakes local playback state.
  return df_raop_send_dacp(_raop, raopCmd);
#else
  (void)cmd;
  return false;
#endif
}

void AirPlayReceiver::disconnectSession() {
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (_raop != nullptr) {
    df_raop_disconnect_session(_raop);
  }
#endif
}

AirPlaySnapshot AirPlayReceiver::snapshot() const {
  AirPlaySnapshot copy;
  if (lock()) {
    copy = _state;
    unlock();
  }
  copy.lockTimeouts = _lockTimeouts;
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  if (_raop != nullptr) {
    df_raop_dacp_status_t ds;
    if (df_raop_get_dacp_status(_raop, &ds)) {
      copy.dacpAvailable = ds.has_headers;
      copy.dacpDiscovered = ds.discovered;
      copy.dacpPort = ds.port;
      copy.dacpCmdSent = ds.cmds_sent;
      copy.dacpCmdOk = ds.cmds_ok;
      copy.dacpCmdFail = ds.cmds_failed;
    }
    df_raop_runtime_diag_t rd;
    if (df_raop_get_runtime_diag(_raop, &rd)) {
      copy.lockTimeouts += rd.lock_timeouts;
      copy.rtspStackHighWaterBytes = rd.rtsp_stack_hwm_bytes;
      copy.rtpStackHighWaterBytes = rd.rtp_stack_hwm_bytes;
      copy.dacpStackHighWaterBytes = rd.dacp_stack_hwm_bytes;
    }
  }
#endif
  return copy;
}

#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
void AirPlayReceiver::releaseJitterBuffer() {
  if (_jitterBuf != nullptr) {
    MemoryManager::free(_jitterBuf);
    _jitterBuf = nullptr;
  }
}

bool AirPlayReceiver::onRaopEvent(void* userCtx, const df_raop_event_t* evt) {
  auto* self = static_cast<AirPlayReceiver*>(userCtx);
  return (self != nullptr && evt != nullptr) ? self->handleRaopEvent(evt) : false;
}

void AirPlayReceiver::onRaopPcm(void* userCtx, const int16_t* stereoPcm, size_t stereoFrames) {
  auto* self = static_cast<AirPlayReceiver*>(userCtx);
  if (self != nullptr) {
    self->handleRaopPcm(stereoPcm, stereoFrames);
  }
}

bool AirPlayReceiver::handleRaopEvent(const df_raop_event_t* evt) {
  switch (evt->type) {
    case DF_RAOP_EVT_CONNECTED: {
      if (lock()) {
        _state.state = AirPlayState::Connected;
        _state.hasMetadata = false;
        _state.title[0] = '\0';
        _state.artist[0] = '\0';
        _state.album[0] = '\0';
        _state.progressPct = 0;
        _state.positionSec = 0;
        _state.durationSec = 0;
        if (evt->client_ip) {
          strncpy(_state.clientIp, evt->client_ip, sizeof(_state.clientIp) - 1);
          _state.clientIp[sizeof(_state.clientIp) - 1] = '\0';
        }
        _state.sessionsTotal++;
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    case DF_RAOP_EVT_SETUP: {
      if (_audio == nullptr) return false;
      // Acquire exclusive I2S ownership at 44.1 kHz mono (downmixed from AirPlay stereo)
      // Preempts brief system tones cleanly; protects against simultaneous I2S access.
      if (!_audio->acquireSource(AudioSource::AirPlay,
                                 DESKFLOW_AIRPLAY_SAMPLE_RATE,
                                 16,
                                 1,
                                 true,
                                 DESKFLOW_AIRPLAY_DMA_BUF_COUNT)) {
        return false;
      }
      _audio->setSafeVolumeCapPercent(_safeMaxVolPct);
      _audio->setVolumePercent(_volumePct);

      if (_jitterBuf == nullptr && MemoryManager::isPSRAMAvailable()) {
        _jitterBuf = static_cast<uint8_t*>(
            MemoryManager::allocatePSRAM(DESKFLOW_AIRPLAY_JITTER_BUF_BYTES, false, "airplay_jitter"));
      }
      if (evt->jitter_buf_out && evt->jitter_buf_bytes_out && _jitterBuf != nullptr) {
        *evt->jitter_buf_out = _jitterBuf;
        *evt->jitter_buf_bytes_out = DESKFLOW_AIRPLAY_JITTER_BUF_BYTES;
      }

      if (lock()) {
        _state.state = AirPlayState::Buffering;
        if (evt->codec_name) {
          strncpy(_state.codec, evt->codec_name, sizeof(_state.codec) - 1);
          _state.codec[sizeof(_state.codec) - 1] = '\0';
        }
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    case DF_RAOP_EVT_PLAY: {
      if (_audio != nullptr) {
        _audio->setStreamPaused(AudioSource::AirPlay, false);
      }
      if (lock()) {
        _state.state = AirPlayState::Playing;
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    case DF_RAOP_EVT_PAUSE: {
      if (_audio != nullptr) {
        _audio->setStreamPaused(AudioSource::AirPlay, true);
      }
      if (lock()) {
        if (_state.state == AirPlayState::Playing || _state.state == AirPlayState::Buffering) {
          _state.state = AirPlayState::Paused;
        }
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    case DF_RAOP_EVT_STOP: {
      if (_audio != nullptr) {
        _audio->releaseSource(AudioSource::AirPlay);
      }
      releaseJitterBuffer();
      if (lock()) {
        _state.state = AirPlayState::Idle;
        _state.hasMetadata = false;
        _state.title[0] = '\0';
        _state.artist[0] = '\0';
        _state.album[0] = '\0';
        _state.clientIp[0] = '\0';
        _state.progressPct = 0;
        _state.positionSec = 0;
        _state.durationSec = 0;
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    case DF_RAOP_EVT_VOLUME: {
      const uint8_t mapped = mapAirPlayDbToSafePercent(evt->volume_db, _safeMaxVolPct);
      if (lock()) {
        _volumePct = mapped;
        _state.volumePct = mapped;
        _uiDirty = true;
        unlock();
      }
      if (_audio != nullptr && _audio->isSourceActive(AudioSource::AirPlay)) {
        _audio->setVolumePercent(mapped);
      }
      return true;
    }

    case DF_RAOP_EVT_METADATA: {
      if (lock()) {
        if (evt->meta.has_title) {
          strncpy(_state.title, evt->meta.title, sizeof(_state.title) - 1);
          _state.title[sizeof(_state.title) - 1] = '\0';
        }
        if (evt->meta.has_artist) {
          strncpy(_state.artist, evt->meta.artist, sizeof(_state.artist) - 1);
          _state.artist[sizeof(_state.artist) - 1] = '\0';
        }
        if (evt->meta.has_album) {
          strncpy(_state.album, evt->meta.album, sizeof(_state.album) - 1);
          _state.album[sizeof(_state.album) - 1] = '\0';
        }
        _state.hasMetadata = (_state.title[0] != '\0' || _state.artist[0] != '\0');
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    case DF_RAOP_EVT_PROGRESS: {
      if (lock()) {
        _state.positionSec = evt->position_sec;
        _state.durationSec = evt->duration_sec;
        if (evt->duration_sec > 0) {
          uint32_t pct = (evt->position_sec * 100U) / evt->duration_sec;
          _state.progressPct = (pct > 100U) ? 100U : static_cast<uint8_t>(pct);
        }
        _uiDirty = true;
        unlock();
      }
      return true;
    }

    default:
      return true;
  }
}

void AirPlayReceiver::handleRaopPcm(const int16_t* stereoPcm, size_t stereoFrames) {
  if (_audio == nullptr || stereoPcm == nullptr || stereoFrames == 0) return;
  _audio->enqueueStereoDownmixPcm16(AudioSource::AirPlay, stereoPcm, stereoFrames);
}
#endif
