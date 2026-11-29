#include "sd_card_driver.h"

#if DESKFLOW_ENABLE_SDCARD
#include <FS.h>
#include <SD.h>
#endif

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
  // Ensure both shared-SPI chip-select lines idle HIGH before SD init.
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);

  if (!SD.begin(SD_CS_PIN, spiBus, SD_SPI_FREQ_HZ)) {
    digitalWrite(SD_CS_PIN, HIGH);
    digitalWrite(TFT_CS, HIGH);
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
  // Avoid blocking boot with FATFS f_getfree() cluster table scan; query via refreshStats(true) on demand.
  _info.usedBytes = 0;
  return true;
#endif
}

void SdCardDriver::end() {
#if DESKFLOW_ENABLE_SDCARD
  if (_info.state == SdCardState::Mounted) {
    SD.end();
  }
  digitalWrite(SD_CS_PIN, HIGH);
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
  return SD.exists(path);
#endif
}

bool SdCardDriver::mkdir(const char* path) const {
#if !DESKFLOW_ENABLE_SDCARD
  (void)path;
  return false;
#else
  if (!isMounted() || path == nullptr || path[0] == '\0') return false;
  if (SD.exists(path)) return true;
  return SD.mkdir(path);
#endif
}

bool SdCardDriver::refreshStats(bool includeUsageScan) {
#if !DESKFLOW_ENABLE_SDCARD
  (void)includeUsageScan;
  return false;
#else
  if (!isMounted()) return false;
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    SD.end();
    digitalWrite(SD_CS_PIN, HIGH);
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
  return true;
#endif
}
