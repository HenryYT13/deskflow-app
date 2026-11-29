#ifndef DESKFLOW_STORAGE_MANAGER_H
#define DESKFLOW_STORAGE_MANAGER_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "sd_card_driver.h"
#include "memory_manager.h"

enum class StorageArea : uint8_t {
  Root = 0,
  Audio = 1,
  Music = 2,
  Logs = 3,
  Cache = 4,
  Offline = 5
};

/**
 * High-level ESP32-S3 StorageManager with optional PSRAM staging cache.
 * Keeps periodic maintenance non-blocking and stages large file reads in PSRAM.
 */
class StorageManager {
 public:
  explicit StorageManager(SdCardDriver& driver);
  ~StorageManager();

  bool begin(SPIClass& spiBus);
  void end();
  void update();

  bool isReady() const;
  SdCardState status() const;
  const char* statusLabel() const;

  bool refreshUsageStats();
  uint64_t totalBytes() const;
  uint64_t usedBytes() const;
  uint64_t freeBytes() const;

  // PSRAM file staging cache (DESKFLOW_S3_SD_CACHE_BYTES)
  uint8_t* cacheBuffer() { return _psramCache; }
  size_t cacheCapacity() const { return _psramCacheBytes; }
  size_t readAreaFileToCache(StorageArea area, const char* relativeName);

  static const char* areaDirectory(StorageArea area);
  bool resolvePath(StorageArea area, const char* relativeName, char* outBuf, size_t outSize) const;

 private:
  void ensureDirectoryLayout();
  void releaseCache();

  SdCardDriver& _driver;
  uint8_t* _psramCache = nullptr;
  size_t _psramCacheBytes = 0;
  bool _layoutVerified = false;
  unsigned long _lastHealthCheckMs = 0;
};

#endif  // DESKFLOW_STORAGE_MANAGER_H
