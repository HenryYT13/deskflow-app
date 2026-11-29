#ifndef DESKFLOW_STORAGE_MANAGER_H
#define DESKFLOW_STORAGE_MANAGER_H

#include <Arduino.h>
#include <stddef.h>
#include "sd_card_driver.h"

enum class StorageArea : uint8_t {
  Root = 0,
  Audio = 1,
  Music = 2,
  Logs = 3,
  Cache = 4,
  Offline = 5
};

/**
 * High-level storage manager abstraction over SdCardDriver.
 *
 * Reserves directory structure and capacity/status helpers for future
 * FATFS audio, music, logs, cached data, and offline files.
 */
class StorageManager {
 public:
  explicit StorageManager(SdCardDriver& driver);

  bool begin(SPIClass& spiBus);
  void end();
  void update();  // Non-blocking periodic maintenance hook

  bool isReady() const;
  SdCardState status() const;
  const char* statusLabel() const;

  bool refreshUsageStats();
  uint64_t totalBytes() const;
  uint64_t usedBytes() const;
  uint64_t freeBytes() const;

  static const char* areaDirectory(StorageArea area);
  bool resolvePath(StorageArea area, const char* relativeName, char* outBuf, size_t outSize) const;

 private:
  void ensureDirectoryLayout();

  SdCardDriver& _driver;
  bool _layoutVerified = false;
  unsigned long _lastHealthCheckMs = 0;
};

#endif  // DESKFLOW_STORAGE_MANAGER_H
