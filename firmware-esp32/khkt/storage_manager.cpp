#include "storage_manager.h"
#include <stdio.h>
#include <string.h>

namespace {
constexpr unsigned long STORAGE_HEALTH_INTERVAL_MS = 15000UL;
}

StorageManager::StorageManager(SdCardDriver& driver) : _driver(driver) {}

const char* StorageManager::areaDirectory(StorageArea area) {
  switch (area) {
    case StorageArea::Root:    return "/deskflow";
    case StorageArea::Audio:   return "/deskflow/audio";
    case StorageArea::Music:   return "/deskflow/music";
    case StorageArea::Logs:    return "/deskflow/logs";
    case StorageArea::Cache:   return "/deskflow/cache";
    case StorageArea::Offline: return "/deskflow/offline";
    default:                   return "/deskflow";
  }
}

bool StorageManager::begin(SPIClass& spiBus) {
  _layoutVerified = false;
  _lastHealthCheckMs = millis();

#if !DESKFLOW_ENABLE_SDCARD
  (void)spiBus;
  return false;
#else
  if (!_driver.begin(spiBus)) {
    return false;
  }
  ensureDirectoryLayout();
  return _driver.isMounted();
#endif
}

void StorageManager::end() {
  _layoutVerified = false;
  _driver.end();
}

void StorageManager::update() {
#if !DESKFLOW_ENABLE_SDCARD
  return;
#else
  if (!_driver.isMounted()) return;
  unsigned long now = millis();
  if ((now - _lastHealthCheckMs) >= STORAGE_HEALTH_INTERVAL_MS) {
    _lastHealthCheckMs = now;
    // Non-blocking periodic check: skip FATFS cluster scan (SD.usedBytes) in loop().
    if (!_driver.refreshStats(false)) {
      _layoutVerified = false;
    }
  }
#endif
}

bool StorageManager::refreshUsageStats() {
#if !DESKFLOW_ENABLE_SDCARD
  return false;
#else
  return _driver.refreshStats(true);
#endif
}

bool StorageManager::isReady() const {
#if !DESKFLOW_ENABLE_SDCARD
  return false;
#else
  return _driver.isMounted() && _layoutVerified;
#endif
}

SdCardState StorageManager::status() const {
  return _driver.state();
}

const char* StorageManager::statusLabel() const {
  return SdCardDriver::stateName(_driver.state());
}

uint64_t StorageManager::totalBytes() const {
  return _driver.info().totalBytes;
}

uint64_t StorageManager::usedBytes() const {
  return _driver.info().usedBytes;
}

uint64_t StorageManager::freeBytes() const {
  SdCardInfo info = _driver.info();
  if (info.totalBytes <= info.usedBytes) return 0;
  return info.totalBytes - info.usedBytes;
}

bool StorageManager::resolvePath(
    StorageArea area,
    const char* relativeName,
    char* outBuf,
    size_t outSize) const {
  if (outBuf == nullptr || outSize == 0) return false;
  outBuf[0] = '\0';

  const char* dir = areaDirectory(area);
  if (relativeName == nullptr || relativeName[0] == '\0') {
    int n = snprintf(outBuf, outSize, "%s", dir);
    return n > 0 && static_cast<size_t>(n) < outSize;
  }

  // Reject path traversal segments before building FATFS paths.
  if (strstr(relativeName, "..") != nullptr) {
    return false;
  }

  const char* trimmed = (relativeName[0] == '/') ? (relativeName + 1) : relativeName;
  int n = snprintf(outBuf, outSize, "%s/%s", dir, trimmed);
  return n > 0 && static_cast<size_t>(n) < outSize;
}

void StorageManager::ensureDirectoryLayout() {
#if DESKFLOW_ENABLE_SDCARD
  if (!_driver.isMounted()) return;
  const StorageArea areas[] = {
    StorageArea::Root,
    StorageArea::Audio,
    StorageArea::Music,
    StorageArea::Logs,
    StorageArea::Cache,
    StorageArea::Offline
  };
  bool allOk = true;
  for (StorageArea area : areas) {
    if (!_driver.mkdir(areaDirectory(area))) {
      allOk = false;
    }
  }
  _layoutVerified = allOk;
#endif
}
