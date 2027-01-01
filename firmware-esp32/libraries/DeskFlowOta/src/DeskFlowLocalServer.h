#pragma once

#include <cstdint>
#include <cstring>

namespace deskflow::localnet {

constexpr uint32_t kDefaultReadWaitMs = 750;
constexpr uint32_t kDefaultCloseWaitMs = 500;
constexpr uint8_t kDefaultMaxStepsPerPass = 4;
constexpr uint32_t kDefaultBudgetMs = 15;

// Pure host-testable policy for bounding single-client HTTP state waits so
// browser speculative preconnect sockets cannot stall Arduino WebServer for 5s.
inline bool shouldDropStalledReadClient(bool isWaitRead,
                                        bool hasDataAvailable,
                                        uint32_t elapsedMs,
                                        uint32_t maxReadWaitMs = kDefaultReadWaitMs) {
  return isWaitRead && !hasDataAvailable && elapsedMs > maxReadWaitMs;
}

inline bool shouldDropStalledCloseClient(bool isWaitClose,
                                         bool isSse,
                                         uint32_t elapsedMs,
                                         uint32_t maxCloseWaitMs = kDefaultCloseWaitMs) {
  return isWaitClose && !isSse && elapsedMs > maxCloseWaitMs;
}

inline bool isCaptivePortalProbePath(const char* uri) {
  if (!uri || uri[0] == '\0') return false;
  return std::strcmp(uri, "/generate_204") == 0 ||
         std::strcmp(uri, "/gen_204") == 0 ||
         std::strcmp(uri, "/hotspot-detect.html") == 0 ||
         std::strcmp(uri, "/library/test/success.html") == 0 ||
         std::strcmp(uri, "/connecttest.txt") == 0 ||
         std::strcmp(uri, "/ncsi.txt") == 0 ||
         std::strcmp(uri, "/redirect") == 0 ||
         std::strcmp(uri, "/fwlink") == 0 ||
         std::strcmp(uri, "/canonical.html") == 0 ||
         std::strcmp(uri, "/success.txt") == 0;
}

struct LocalServerStats {
  uint32_t startCount = 0;
  uint32_t recoveryCount = 0;
  uint32_t staleClientsDropped = 0;
  uint32_t requestsHandled = 0;
  uint32_t lastActivityMs = 0;
};

} // namespace deskflow::localnet

#if defined(ARDUINO_ARCH_ESP32)
#include <Arduino.h>
#include <WebServer.h>

class DeskFlowWebServer : public WebServer {
 public:
  explicit DeskFlowWebServer(int port = 80) : WebServer(port) {
    enableDelay(false);
  }

  bool isListening() {
    return static_cast<bool>(_server);
  }

  bool ensureRunning(bool forceRestart = false) {
    if (!forceRestart && isListening()) {
      return true;
    }
    const bool wasRecovery = (stats_.startCount > 0);
    close();
    begin();
    enableDelay(false);
    const bool ok = isListening();
    if (ok) {
      stats_.startCount++;
      if (wasRecovery) {
        stats_.recoveryCount++;
      }
    }
    return ok;
  }

  // Services up to maxSteps HTTP transitions within maxBudgetMs without allowing
  // idle speculative browser sockets to block the loop for HTTP_MAX_DATA_WAIT (5s).
  void serviceBounded(uint32_t maxReadWaitMs = deskflow::localnet::kDefaultReadWaitMs,
                      uint32_t maxCloseWaitMs = deskflow::localnet::kDefaultCloseWaitMs,
                      uint8_t maxSteps = deskflow::localnet::kDefaultMaxStepsPerPass,
                      uint32_t maxBudgetMs = deskflow::localnet::kDefaultBudgetMs) {
    if (!isListening()) return;
    enableDelay(false);
    const uint32_t startMs = millis();

    for (uint8_t step = 0; step < maxSteps; ++step) {
      const uint32_t now = millis();
      if (step > 0 && (now - startMs) >= maxBudgetMs) break;

      if (_currentStatus == HC_WAIT_READ && _currentClient.connected()) {
        const bool hasData = _currentClient.available() > 0;
        if (deskflow::localnet::shouldDropStalledReadClient(true, hasData, now - _statusChange, maxReadWaitMs)) {
          _currentClient.stop();
          _currentClient = NetworkClient();
          _currentStatus = HC_NONE;
          stats_.staleClientsDropped++;
        }
      } else if (_currentStatus == HC_WAIT_CLOSE && _currentClient.connected()) {
        if (deskflow::localnet::shouldDropStalledCloseClient(true, _currentClient.isSSE(), now - _statusChange, maxCloseWaitMs)) {
          _currentClient.stop();
          _currentClient = NetworkClient();
          _currentStatus = HC_NONE;
          stats_.staleClientsDropped++;
        }
      }

      const HTTPClientStatus before = _currentStatus;
      _responseCode = 0;
      handleClient();

      if (_responseCode != 0) {
        stats_.requestsHandled++;
        stats_.lastActivityMs = millis();
      }
      // If no client was accepted and no request was handled, stop polling immediately.
      if (before == HC_NONE && _currentStatus == HC_NONE && _responseCode == 0) {
        break;
      }
      // If we just accepted a client that hasn't sent bytes yet, let the rest
      // of loop() run instead of spinning synchronously on the same socket.
      if (_currentStatus == HC_WAIT_READ && _currentClient.connected() && _currentClient.available() == 0) {
        break;
      }
    }
  }

  const deskflow::localnet::LocalServerStats& localStats() const { return stats_; }

 private:
  deskflow::localnet::LocalServerStats stats_{};
};

#endif // ARDUINO_ARCH_ESP32
