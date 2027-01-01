#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#if defined(ARDUINO_ARCH_ESP32) || defined(ESP_PLATFORM)
#include <qrcode.h>
#endif

namespace deskflow::wifiqr {

constexpr int kMinQrVersionSize = 21;
constexpr int kMaxCachedQrSize = 57; // Up to QR Version 10 (57x57 modules)
constexpr size_t kMaxCachedBitsBytes = ((kMaxCachedQrSize * kMaxCachedQrSize) + 7) / 8;
constexpr size_t kMaxPayloadBytes = 160;
constexpr int kMinQuietModules = 4;

struct QrLayout {
  bool valid = false;
  int qrSize = 0;
  int cellPx = 0;
  int quietModules = kMinQuietModules;
  int quietPx = 0;
  int qrPx = 0;
  int cardSizePx = 0;
  int cardX = 0;
  int cardY = 0;
  int qrOriginX = 0;
  int qrOriginY = 0;
};

// Escape special characters according to the ZXing / Android / iOS Wi-Fi QR spec:
// backslash (\), semicolon (;), comma (,), colon (:), and double-quote (").
inline size_t escapeWifiQrField(const char* src, char* dst, size_t dstCap) {
  if (!dst || dstCap == 0) return 0;
  dst[0] = '\0';
  if (!src) return 0;

  size_t out = 0;
  for (size_t i = 0; src[i] != '\0'; ++i) {
    const char c = src[i];
    const bool needsEscape = (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"');
    const size_t needed = needsEscape ? 2 : 1;
    if (out + needed >= dstCap) {
      dst[0] = '\0';
      return 0;
    }
    if (needsEscape) {
      dst[out++] = '\\';
    }
    dst[out++] = c;
  }
  dst[out] = '\0';
  return out;
}

// Formats a standard Android/iOS-scannable Wi-Fi join QR payload.
// SECURITY: Call ONLY for DeskFlow SoftAP provisioning credentials — NEVER pass
// the user's home Wi-Fi STA password to this function.
inline bool formatWifiApQrPayload(const char* ssid,
                                  const char* password,
                                  const char* securityType,
                                  bool hidden,
                                  char* out,
                                  size_t outCap) {
  if (!out || outCap == 0) return false;
  out[0] = '\0';
  if (!ssid || ssid[0] == '\0') return false;

  char escSsid[96];
  if (escapeWifiQrField(ssid, escSsid, sizeof(escSsid)) == 0) return false;

  const bool hasPass = (password != nullptr && password[0] != '\0');
  const char* sec = (hasPass && securityType && securityType[0] != '\0') ? securityType : "nopass";

  int written = 0;
  if (hasPass) {
    char escPass[128];
    if (escapeWifiQrField(password, escPass, sizeof(escPass)) == 0) return false;
    written = std::snprintf(out, outCap, "WIFI:T:%s;S:%s;P:%s;H:%s;;",
                            sec, escSsid, escPass, hidden ? "true" : "false");
  } else {
    written = std::snprintf(out, outCap, "WIFI:T:nopass;S:%s;H:%s;;",
                            escSsid, hidden ? "true" : "false");
  }
  if (written <= 0 || static_cast<size_t>(written) >= outCap) {
    out[0] = '\0';
    return false;
  }
  return true;
}

inline bool isUsableIpv4(const char* ip) {
  if (!ip || ip[0] == '\0') return false;
  if (std::strcmp(ip, "0.0.0.0") == 0) return false;
  int dots = 0;
  int octet = 0;
  int digits = 0;
  for (size_t i = 0; ip[i] != '\0'; ++i) {
    const char c = ip[i];
    if (c >= '0' && c <= '9') {
      octet = octet * 10 + (c - '0');
      digits++;
      if (digits > 3 || octet > 255) return false;
    } else if (c == '.') {
      if (digits == 0) return false;
      dots++;
      octet = 0;
      digits = 0;
    } else {
      return false;
    }
  }
  return dots == 3 && digits > 0;
}

// Formats the local HTTP portal URL (http://<ip>/) for Station or AP portal QR.
inline bool formatLocalPortalUrl(const char* ip, char* out, size_t outCap) {
  if (!out || outCap == 0) return false;
  out[0] = '\0';
  if (!isUsableIpv4(ip)) return false;
  int written = std::snprintf(out, outCap, "http://%s/", ip);
  if (written <= 0 || static_cast<size_t>(written) >= outCap) {
    out[0] = '\0';
    return false;
  }
  return true;
}

// Computes exact integer-scaled QR geometry with >= 4-module white quiet zone.
inline QrLayout computeQrLayout(int screenW, int topY, int maxBoxPx, int qrSize) {
  QrLayout layout{};
  if (qrSize < kMinQrVersionSize || qrSize > 177 || maxBoxPx < (qrSize + 2 * kMinQuietModules)) {
    return layout;
  }
  const int totalModules = qrSize + 2 * kMinQuietModules;
  int cell = maxBoxPx / totalModules;
  if (cell > 6) cell = 6;
  if (cell < 1) return layout;

  layout.valid = true;
  layout.qrSize = qrSize;
  layout.cellPx = cell;
  layout.quietModules = kMinQuietModules;
  layout.quietPx = kMinQuietModules * cell;
  layout.qrPx = qrSize * cell;
  layout.cardSizePx = layout.qrPx + 2 * layout.quietPx;
  layout.cardX = (screenW - layout.cardSizePx) / 2;
  if (layout.cardX < 0) layout.cardX = 0;
  layout.cardY = topY;
  layout.qrOriginX = layout.cardX + layout.quietPx;
  layout.qrOriginY = layout.cardY + layout.quietPx;
  return layout;
}

// Zero-heap-retention cached QR matrix. Regenerates ONLY when payload changes.
class CachedQrMatrix {
 public:
  void clear() {
    payload_[0] = '\0';
    size_ = 0;
    valid_ = false;
    std::memset(bits_, 0, sizeof(bits_));
  }

  bool valid() const { return valid_ && size_ >= kMinQrVersionSize; }
  int size() const { return size_; }
  const char* payload() const { return payload_; }
  uint32_t generationCount() const { return generationCount_; }

  bool getModule(int x, int y) const {
    if (!valid_ || x < 0 || y < 0 || x >= size_ || y >= size_) return false;
    const size_t idx = static_cast<size_t>(y) * static_cast<size_t>(size_) + static_cast<size_t>(x);
    return ((bits_[idx >> 3] >> (idx & 7)) & 1u) != 0;
  }

  bool matchesPayload(const char* text) const {
    return valid_ && text != nullptr && std::strcmp(payload_, text) == 0;
  }

  // Test/custom generator hook for host-side verification without ESP-IDF.
  template <typename FillFn>
  bool ensurePayloadWithGenerator(const char* text, FillFn&& generator) {
    if (!text || text[0] == '\0' || std::strlen(text) >= kMaxPayloadBytes) {
      clear();
      return false;
    }
    if (matchesPayload(text)) {
      return true;
    }
    clear();
    if (!generator(text, *this)) {
      clear();
      return false;
    }
    if (!valid_) {
      clear();
      return false;
    }
    std::strncpy(payload_, text, sizeof(payload_) - 1);
    payload_[sizeof(payload_) - 1] = '\0';
    generationCount_++;
    return true;
  }

  bool beginPopulate(int qrSize) {
    if (qrSize < kMinQrVersionSize || qrSize > kMaxCachedQrSize) return false;
    size_ = qrSize;
    std::memset(bits_, 0, sizeof(bits_));
    valid_ = true;
    return true;
  }

  void setModule(int x, int y, bool dark) {
    if (!valid_ || x < 0 || y < 0 || x >= size_ || y >= size_) return;
    const size_t idx = static_cast<size_t>(y) * static_cast<size_t>(size_) + static_cast<size_t>(x);
    if (dark) {
      bits_[idx >> 3] |= static_cast<uint8_t>(1u << (idx & 7));
    } else {
      bits_[idx >> 3] &= static_cast<uint8_t>(~(1u << (idx & 7)));
    }
  }

#if defined(ARDUINO_ARCH_ESP32) || defined(ESP_PLATFORM)
  bool ensurePayload(const char* text) {
    return ensurePayloadWithGenerator(text, [](const char* p, CachedQrMatrix& self) -> bool {
      sActiveTarget_ = &self;
      esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
      cfg.display_func = &CachedQrMatrix::onEspQrGenerated;
      cfg.max_qrcode_version = 10;
      cfg.qrcode_ecc_level = ESP_QRCODE_ECC_MED;
      const esp_err_t err = esp_qrcode_generate(&cfg, p);
      sActiveTarget_ = nullptr;
      return err == ESP_OK && self.valid();
    });
  }
#endif

 private:
#if defined(ARDUINO_ARCH_ESP32) || defined(ESP_PLATFORM)
  static void onEspQrGenerated(esp_qrcode_handle_t qrcode) {
    CachedQrMatrix* target = sActiveTarget_;
    if (!target || !qrcode) return;
    const int sz = esp_qrcode_get_size(qrcode);
    if (!target->beginPopulate(sz)) return;
    for (int y = 0; y < sz; ++y) {
      for (int x = 0; x < sz; ++x) {
        if (esp_qrcode_get_module(qrcode, x, y)) {
          target->setModule(x, y, true);
        }
      }
    }
  }
  static inline CachedQrMatrix* sActiveTarget_ = nullptr;
#endif

  char payload_[kMaxPayloadBytes] = {0};
  uint8_t bits_[kMaxCachedBitsBytes] = {0};
  int size_ = 0;
  bool valid_ = false;
  uint32_t generationCount_ = 0;
};

} // namespace deskflow::wifiqr
