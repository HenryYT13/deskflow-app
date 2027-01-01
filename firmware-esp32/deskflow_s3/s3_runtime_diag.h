#ifndef DESKFLOW_S3_RUNTIME_DIAG_H
#define DESKFLOW_S3_RUNTIME_DIAG_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
#include <esp_system.h>
#endif

namespace deskflow {
namespace diag {

enum class LoopPhase : uint8_t {
  Idle = 0,
  PortalAp = 1,
  HttpServer = 2,
  Buttons = 3,
  Storage = 4,
  Audio = 5,
  AirPlay = 6,
  AlarmMorse = 7,
  Led = 8,
  Display = 9,
  WifiMqtt = 10,
  Watchdog = 11
};

inline const char* loopPhaseName(LoopPhase phase) {
  switch (phase) {
    case LoopPhase::Idle:       return "idle";
    case LoopPhase::PortalAp:   return "portal_ap";
    case LoopPhase::HttpServer: return "http";
    case LoopPhase::Buttons:    return "buttons";
    case LoopPhase::Storage:    return "storage";
    case LoopPhase::Audio:      return "audio";
    case LoopPhase::AirPlay:    return "airplay";
    case LoopPhase::AlarmMorse: return "alarm_morse";
    case LoopPhase::Led:        return "led";
    case LoopPhase::Display:    return "display";
    case LoopPhase::WifiMqtt:   return "wifi_mqtt";
    case LoopPhase::Watchdog:   return "watchdog";
    default:                    return "unknown";
  }
}

inline const char* resetReasonName(int reason) {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  switch (static_cast<esp_reset_reason_t>(reason)) {
    case ESP_RST_UNKNOWN:   return "UNKNOWN";
    case ESP_RST_POWERON:   return "POWERON";
    case ESP_RST_EXT:       return "EXT";
    case ESP_RST_SW:        return "SW";
    case ESP_RST_PANIC:     return "PANIC";
    case ESP_RST_INT_WDT:   return "INT_WDT";
    case ESP_RST_TASK_WDT:  return "TASK_WDT";
    case ESP_RST_WDT:       return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT:  return "BROWNOUT";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "OTHER";
  }
#else
  switch (reason) {
    case 1:  return "POWERON";
    case 3:  return "SW";
    case 4:  return "PANIC";
    case 5:  return "INT_WDT";
    case 6:  return "TASK_WDT";
    case 7:  return "WDT";
    case 9:  return "BROWNOUT";
    default: return "UNKNOWN";
  }
#endif
}

/**
 * Fixed-capacity circular log buffer (zero dynamic allocation per log entry).
 * Eliminates internal SRAM fragmentation caused by repeated String += / substring().
 */
template <size_t Capacity>
class LogRingBuffer {
 public:
  LogRingBuffer() = default;

  void clear() {
    _head = 0;
    _size = 0;
  }

  void append(const char* data, size_t len) {
    if (data == nullptr || len == 0) return;
    if (len >= Capacity) {
      data += (len - Capacity);
      len = Capacity;
      _head = 0;
      _size = 0;
    }
    for (size_t i = 0; i < len; ++i) {
      size_t writePos = (_head + _size) % Capacity;
      _buf[writePos] = data[i];
      if (_size < Capacity) {
        ++_size;
      } else {
        _head = (_head + 1) % Capacity;
      }
    }
  }

  void appendStr(const char* str) {
    if (str == nullptr) return;
    append(str, strlen(str));
  }

  size_t size() const { return _size; }
  constexpr size_t capacity() const { return Capacity; }

  size_t copyOut(char* out, size_t outCap) const {
    if (out == nullptr || outCap == 0) return 0;
    size_t toCopy = (_size < (outCap - 1)) ? _size : (outCap - 1);
    size_t startOffset = _size - toCopy;
    for (size_t i = 0; i < toCopy; ++i) {
      out[i] = _buf[(_head + startOffset + i) % Capacity];
    }
    out[toCopy] = '\0';
    return toCopy;
  }

 private:
  char _buf[Capacity] = {0};
  size_t _head = 0;
  size_t _size = 0;
};

/**
 * Lightweight loop-iteration timing & subsystem stall attribution.
 * Tracks worst phase durations and slow loop counts (> thresholdMs)
 * without adding reboots, watchdog overrides, or heap allocations.
 */
struct LoopDiagTracker {
  static constexpr uint32_t DEFAULT_SLOW_THRESHOLD_MS = 250UL;

  uint32_t slowThresholdMs = DEFAULT_SLOW_THRESHOLD_MS;
  uint32_t loopCount = 0;
  uint32_t slowLoopCount = 0;
  uint32_t lastLoopMs = 0;
  uint32_t maxLoopMs = 0;
  uint32_t windowMaxLoopMs = 0;
  uint32_t worstPhaseMs = 0;
  uint32_t lastSlowMs = 0;
  LoopPhase currentPhase = LoopPhase::Idle;
  LoopPhase worstPhase = LoopPhase::Idle;
  LoopPhase lastSlowPhase = LoopPhase::Idle;
  uint32_t loopStartMs = 0;
  uint32_t phaseStartMs = 0;

  void beginLoop(uint32_t nowMs) {
    loopStartMs = nowMs;
    phaseStartMs = nowMs;
    currentPhase = LoopPhase::Idle;
  }

  void enterPhase(LoopPhase nextPhase, uint32_t nowMs) {
    finishCurrentPhase(nowMs);
    currentPhase = nextPhase;
    phaseStartMs = nowMs;
  }

  void endLoop(uint32_t nowMs) {
    finishCurrentPhase(nowMs);
    currentPhase = LoopPhase::Idle;
    uint32_t total = nowMs - loopStartMs;
    lastLoopMs = total;
    ++loopCount;
    if (total > maxLoopMs) maxLoopMs = total;
    if (total > windowMaxLoopMs) windowMaxLoopMs = total;
    if (total >= slowThresholdMs) {
      ++slowLoopCount;
      lastSlowMs = total;
      lastSlowPhase = worstPhase;
    }
  }

  uint32_t consumeWindowMaxMs() {
    uint32_t v = windowMaxLoopMs;
    windowMaxLoopMs = 0;
    return v;
  }

 private:
  void finishCurrentPhase(uint32_t nowMs) {
    if (currentPhase == LoopPhase::Idle) return;
    uint32_t dur = nowMs - phaseStartMs;
    if (dur >= worstPhaseMs) {
      worstPhaseMs = dur;
      worstPhase = currentPhase;
    }
    if (dur >= slowThresholdMs) {
      lastSlowMs = dur;
      lastSlowPhase = currentPhase;
    }
  }
};

}  // namespace diag
}  // namespace deskflow

#endif  // DESKFLOW_S3_RUNTIME_DIAG_H
