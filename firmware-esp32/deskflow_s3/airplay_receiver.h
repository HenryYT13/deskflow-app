#ifndef DESKFLOW_AIRPLAY_RECEIVER_H
#define DESKFLOW_AIRPLAY_RECEIVER_H

#include <stdint.h>
#include <stddef.h>
#include "audio_manager.h"
#include "airplay_raop.h"

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

enum class AirPlayState : uint8_t {
  Disabled = 0,
  Idle = 1,
  Connected = 2,
  Buffering = 3,
  Playing = 4,
  Paused = 5
};

struct AirPlaySnapshot {
  bool enabled = false;
  bool serviceRunning = false;
  bool mdnsRegistered = false;
  AirPlayState state = AirPlayState::Disabled;
  uint8_t volumePct = 0;
  uint8_t safeMaxVolumePct = 70;
  uint8_t progressPct = 0;
  uint32_t positionSec = 0;
  uint32_t durationSec = 0;
  bool hasMetadata = false;
  char title[96] = {0};
  char artist[96] = {0};
  char album[96] = {0};
  char codec[16] = {0};
  char clientIp[20] = {0};
  uint32_t packetsReceived = 0;
  uint32_t packetsResent = 0;
  uint32_t packetsDropped = 0;
  uint32_t rtpBufferedFrames = 0;
  uint32_t sessionsTotal = 0;
  bool dacpAvailable = false;
  bool dacpDiscovered = false;
  uint16_t dacpPort = 0;
  uint32_t dacpCmdSent = 0;
  uint32_t dacpCmdOk = 0;
  uint32_t dacpCmdFail = 0;
  uint32_t lockTimeouts = 0;
  uint32_t rtspStackHighWaterBytes = 0;
  uint32_t rtpStackHighWaterBytes = 0;
  uint32_t dacpStackHighWaterBytes = 0;
};

enum class AirPlayRemoteCmd : uint8_t {
  PlayPause = 0,
  Play = 1,
  Pause = 2,
  Next = 3,
  Prev = 4,
  VolumeUp = 5,
  VolumeDown = 6
};

/**
 * High-level DeskFlow AirPlay 1 (RAOP) Receiver facade.
 * Bridges RAOP RTSP/RTP/ALAC/DMAP -> DeskFlow AudioManager -> MAX98357A I2S.
 */
class AirPlayReceiver {
 public:
  AirPlayReceiver() = default;
  ~AirPlayReceiver();

  bool begin(AudioManager& audio,
             const char* deviceName = DESKFLOW_AIRPLAY_DEVICE_NAME,
             uint16_t rtspPort = DESKFLOW_AIRPLAY_RTSP_PORT,
             uint8_t safeMaxVolumePct = DESKFLOW_AIRPLAY_MAX_VOLUME_PCT);
  void end();

  // Wi-Fi lifecycle hooks (called from existing Wi-Fi event handler; no competing Wi-Fi manager)
  void onWifiConnected(uint32_t localIpv4NetOrder, const uint8_t mac[6]);
  void onWifiDisconnected();

  // Non-blocking periodic telemetry & state sync from loop()
  void update();

  bool isRunning() const;
  bool isSessionActive() const;
  bool isPlaying() const;
  bool consumeUiDirty();

  void adjustVolumeDelta(int deltaPct);
  bool sendRemoteCommand(AirPlayRemoteCmd cmd);
  void disconnectSession();

  AirPlaySnapshot snapshot() const;

  static const char* stateName(AirPlayState state);
  static const char* protocolVersion() { return "AirPlay 1 (RAOP)"; }
  static uint8_t mapAirPlayDbToSafePercent(float db, uint8_t safeMaxPct);

 private:
#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  static bool onRaopEvent(void* userCtx, const df_raop_event_t* evt);
  static void onRaopPcm(void* userCtx, const int16_t* stereoPcm, size_t stereoFrames);
  bool handleRaopEvent(const df_raop_event_t* evt);
  void handleRaopPcm(const int16_t* stereoPcm, size_t stereoFrames);
  void releaseJitterBuffer();
#endif

  static constexpr uint32_t DEFAULT_LOCK_TIMEOUT_MS = 250UL;

  bool lock(uint32_t timeoutMs = DEFAULT_LOCK_TIMEOUT_MS) const;
  void unlock() const;

  AudioManager* _audio = nullptr;
  char _deviceName[48] = "DeskFlow";
  uint16_t _rtspPort = 5000;
  uint8_t _safeMaxVolPct = 70;
  uint8_t _volumePct = 45;
  bool _initialized = false;
  volatile bool _uiDirty = false;
  AirPlaySnapshot _state;

#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)
  unsigned long _lastDiagMs = 0;
  df_raop_ctx_t* _raop = nullptr;
  uint8_t* _jitterBuf = nullptr;
#endif

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  mutable SemaphoreHandle_t _mutex = nullptr;
#endif
  mutable uint32_t _lockTimeouts = 0;
};

#endif  // DESKFLOW_AIRPLAY_RECEIVER_H
