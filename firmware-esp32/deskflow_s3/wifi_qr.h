#ifndef DESKFLOW_WIFI_QR_H
#define DESKFLOW_WIFI_QR_H

#include <Adafruit_GFX.h>
#include <Arduino.h>
#include <qrcode.h>
#include <stdint.h>

inline String escapeWifiQrField(const String& value) {
  String escaped;
  escaped.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value.charAt(i);
    if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') {
      escaped += '\\';
    }
    escaped += c;
  }
  return escaped;
}

inline String buildWifiQrPayload(const String& ssid, const String& password) {
  return String("WIFI:T:WPA;S:") + escapeWifiQrField(ssid) +
         ";P:" + escapeWifiQrField(password) + ";;";
}

class DeskFlowWifiQr {
 public:
  bool generate(const char* payload) {
    if (payload == nullptr || payload[0] == '\0') {
      _valid = false;
      return false;
    }

    _valid = false;
    esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
    config.display_func = &DeskFlowWifiQr::capture;
    config.max_qrcode_version = 6;
    config.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
    _active = this;
    const esp_err_t result = esp_qrcode_generate(&config, payload);
    _active = nullptr;
    return result == ESP_OK && _valid;
  }

  bool valid() const { return _valid; }

  void draw(Adafruit_GFX* display, int16_t centerX, int16_t topY, int16_t maxPixels) const {
    if (display == nullptr || !_valid || _size <= 0 || maxPixels <= 0) return;

    const int16_t quietZone = 4;
    const int16_t cell = maxPixels / (_size + quietZone * 2);
    if (cell < 2) return;
    const int16_t qrPixels = (_size + quietZone * 2) * cell;
    const int16_t left = centerX - qrPixels / 2;
    display->fillRect(left, topY, qrPixels, qrPixels, 0xFFFF);
    for (int16_t y = -quietZone; y < _size + quietZone; ++y) {
      for (int16_t x = -quietZone; x < _size + quietZone; ++x) {
        if (x >= 0 && x < _size && y >= 0 && y < _size && _modules[y * MAX_SIZE + x]) {
          display->fillRect(left + (x + quietZone) * cell,
                            topY + (y + quietZone) * cell,
                            cell, cell, 0x0000);
        }
      }
    }
  }

 private:
  static constexpr uint8_t MAX_SIZE = 41;
  static DeskFlowWifiQr* _active;

  static void capture(esp_qrcode_handle_t code) {
    if (_active == nullptr) return;
    const int size = esp_qrcode_get_size(code);
    if (size <= 0 || size > MAX_SIZE) return;
    _active->_size = static_cast<uint8_t>(size);
    for (int y = 0; y < size; ++y) {
      for (int x = 0; x < size; ++x) {
        _active->_modules[y * MAX_SIZE + x] = esp_qrcode_get_module(code, x, y) ? 1 : 0;
      }
    }
    _active->_valid = true;
  }

  bool _valid = false;
  uint8_t _size = 0;
  uint8_t _modules[MAX_SIZE * MAX_SIZE] = {};
};

DeskFlowWifiQr* DeskFlowWifiQr::_active = nullptr;

#endif
