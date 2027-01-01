#include "sd_card_driver.h"

#if DESKFLOW_ENABLE_SDCARD
#include <FS.h>
#include <SD.h>
#endif

bool SdCardDriver::lockSpi(uint32_t timeoutMs) const {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_spiMutex != nullptr) {
    if (xSemaphoreTake(_spiMutex, pdMS_TO_TICKS(timeoutMs)) != pdTRUE) {
      ++_spiLockTimeouts;
      return false;
    }
  }
#else
  (void)timeoutMs;
#endif
  return true;
}

void SdCardDriver::unlockSpi() const {
#if defined(ESP32) && !defined(DESKFLOW_HOST_TEST)
  if (_spiMutex != nullptr) xSemaphoreGive(_spiMutex);
#endif
}

const char* SdCardDriver::stateName(SdCardState state) {
  switch (state) {
    case SdCardState::Disabled:      return "disabled";
    case SdCardState::Uninitialized: return "uninitialized";
    case SdCardState::NoCard:        return "no_card";
    case SdCardState::MountFailed:   return "mount_failed";
    case SdCardState::Mounted:       return "mounted";
    case SdCardState::IoError:       return "io_error";
    default:                         return "unknown";
  }
}

bool SdCardDriver::begin(SPIClass& spiBus) {
#if !DESKFLOW_ENABLE_SDCARD
  (void)spiBus;
  _info = SdCardInfo{};
  _info.state = SdCardState::Disabled;
  return false;
#else
  if (!lockSpi()) {
    _info.state = SdCardState::IoError;
    _info.lastErrorCode = -2;
    return false;
  }
  digitalWrite(TFT_CS, HIGH);
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);

  if (!SD.begin(SD_CS_PIN, spiBus, SD_SPI_FREQ_HZ)) {
    digitalWrite(SD_CS_PIN, HIGH);
    digitalWrite(TFT_CS, HIGH);
    unlockSpi();
    _info = SdCardInfo{};
    _info.state = SdCardState::MountFailed;
    _info.lastErrorCode = -1;
    return false;
  }

  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    SD.end();
    digitalWrite(SD_CS_PIN, HIGH);
    digitalWrite(TFT_CS, HIGH);
    unlockSpi();
    _info = SdCardInfo{};
    _info.state = SdCardState::NoCard;
    _info.kind = SdCardKind::None;
    return false;
  }

  _info.state = SdCardState::Mounted;
  _info.lastErrorCode = 0;
  switch (cardType) {
    case CARD_MMC:  _info.kind = SdCardKind::Mmc; break;
    case CARD_SD:   _info.kind = SdCardKind::Sdsc; break;
    case CARD_SDHC: _info.kind = SdCardKind::Sdhc; break;
    default:        _info.kind = SdCardKind::Unknown; break;
  }
  _info.totalBytes = SD.totalBytes();
  _info.usedBytes = 0;  // Deferred to explicit refreshStats(true)
  unlockSpi();
  return true;
#endif
}

void SdCardDriver::end() {
#if DESKFLOW_ENABLE_SDCARD
  if (!lockSpi()) {
    _info = SdCardInfo{};
    _info.state = SdCardState::Uninitialized;
    return;
  }
  if (_info.state == SdCardState::Mounted) {
    SD.end();
  }
  digitalWrite(SD_CS_PIN, HIGH);
  unlockSpi();
  _info = SdCardInfo{};
  _info.state = SdCardState::Uninitialized;
#else
  _info = SdCardInfo{};
  _info.state = SdCardState::Disabled;
#endif
}

bool SdCardDriver::exists(const char* path) const {
#if !DESKFLOW_ENABLE_SDCARD
  (void)path;
  return false;
#else
  if (!isMounted() || path == nullptr || path[0] == '\0') return false;
  if (!lockSpi()) return false;
  bool res = SD.exists(path);
  unlockSpi();
  return res;
#endif
}

bool SdCardDriver::mkdir(const char* path) const {
#if !DESKFLOW_ENABLE_SDCARD
  (void)path;
  return false;
#else
  if (!isMounted() || path == nullptr || path[0] == '\0') return false;
  if (!lockSpi()) return false;
  bool res = SD.exists(path) ? true : SD.mkdir(path);
  unlockSpi();
  return res;
#endif
}

size_t SdCardDriver::readFile(const char* path, uint8_t* outBuf, size_t maxBytes) const {
#if !DESKFLOW_ENABLE_SDCARD
  (void)path;
  (void)outBuf;
  (void)maxBytes;
  return 0;
#else
  if (!isMounted() || path == nullptr || outBuf == nullptr || maxBytes == 0) return 0;
  if (!lockSpi()) return 0;
  File f = SD.open(path, "r");
  if (!f) {
    unlockSpi();
    return 0;
  }
  size_t readLen = f.read(outBuf, maxBytes);
  f.close();
  unlockSpi();
  return readLen;
#endif
}

bool SdCardDriver::refreshStats(bool includeUsageScan) {
#if !DESKFLOW_ENABLE_SDCARD
  (void)includeUsageScan;
  return false;
#else
  if (!isMounted()) return false;
  if (!lockSpi()) return false;
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    SD.end();
    digitalWrite(SD_CS_PIN, HIGH);
    unlockSpi();
    _info.state = SdCardState::NoCard;
    _info.kind = SdCardKind::None;
    _info.totalBytes = 0;
    _info.usedBytes = 0;
    return false;
  }
  _info.totalBytes = SD.totalBytes();
  if (includeUsageScan) {
    _info.usedBytes = SD.usedBytes();
  }
  unlockSpi();
  return true;
#endif
}
