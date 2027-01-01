#ifndef DESKFLOW_SD_CARD_DRIVER_H
#define DESKFLOW_SD_CARD_DRIVER_H

#include <Arduino.h>
#include <SPI.h>
#include "s3_hardware_config.h"

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

enum class SdCardState : uint8_t {
  Disabled = 0,
  Uninitialized = 1,
  NoCard = 2,
  MountFailed = 3,
  Mounted = 4,
  IoError = 5
};

enum class SdCardKind : uint8_t {
  Unknown = 0,
  None = 1,
  Mmc = 2,
  Sdsc = 3,
  Sdhc = 4
};

struct SdCardInfo {
  SdCardState state = SdCardState::Disabled;
  SdCardKind kind = SdCardKind::Unknown;
  uint64_t totalBytes = 0;
  uint64_t usedBytes = 0;
  int lastErrorCode = 0;
};

/**
 * Low-level SPI MicroSD FATFS driver for ESP32-S3 shared FSPI (SPI2) bus.
 * Uses optional FreeRTOS SPI mutex arbitration alongside ST7789 display transfers.
 */
class SdCardDriver {
 public:
  SdCardDriver() = default;

  bool begin(SPIClass& spiBus);
  void end();

#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  void setSpiMutex(SemaphoreHandle_t mutex) { _spiMutex = mutex; }
#endif

  bool isMounted() const { return _info.state == SdCardState::Mounted; }
  SdCardState state() const { return _info.state; }
  SdCardInfo info() const { return _info; }

  bool exists(const char* path) const;
  bool mkdir(const char* path) const;
  size_t readFile(const char* path, uint8_t* outBuf, size_t maxBytes) const;
  bool refreshStats(bool includeUsageScan = false);
  uint32_t spiLockTimeouts() const { return _spiLockTimeouts; }

  static const char* stateName(SdCardState state);

 private:
  bool lockSpi(uint32_t timeoutMs = 250UL) const;
  void unlockSpi() const;

  SdCardInfo _info;
  mutable uint32_t _spiLockTimeouts = 0;
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  SemaphoreHandle_t _spiMutex = nullptr;
#endif
};

#endif  // DESKFLOW_SD_CARD_DRIVER_H
