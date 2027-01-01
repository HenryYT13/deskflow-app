# DeskFlow v4.0.8 — Local Web Server Recovery, Wi-Fi QR, Freeze Fixes & Wireless OTA

## Highlights

### 1. ESP32 Local Web Server Recovery (ESP32-S3 & ESP32 Classic)
- **Eliminated 22 KB SRAM heap copy on `GET /`:** `handleRoot()` now streams `HTML_PAGE` directly from flash via `server.send_P(200, "text/html; charset=utf-8", HTML_PAGE)` with `Connection: close` and `Cache-Control: no-store`.
- **Eliminated 5-second speculative preconnect stalls:** Introduced `DeskFlowWebServer` (`DeskFlowLocalServer.h`) with bounded read-wait (`750 ms`) and close-wait (`500 ms`) limits, disabled idle `delay(1)` (`enableDelay(false)`), and added dual-pass bounded servicing (`serviceLocalHttpServer()`) so HTTP stays responsive during audio playback, TFT redraws, MQTT communication, and QR rendering.
- **Automatic HTTP & mDNS recovery across Wi-Fi/DHCP/AP transitions:**
  - Registers `deskflow.local` (`WiFi.setHostname("deskflow")`) and `_http._tcp:80` via native ESP-IDF `<mdns.h>` (cooperating cleanly with AirPlay `_raop._tcp` when enabled).
  - Automatically checks listening socket health (`isListening()`) and recovers HTTP/mDNS on `STA_GOT_IP`, DHCP IP changes, `AP_START`/`AP_STOP`, and a 10-second periodic guard.
  - Added fast zero-allocation `GET /api/health` endpoint and `onNotFound` handler (immediate `204` for `/favicon.ico`, `302` captive portal redirects in AP mode).
  - Added non-blocking `DNSServer` active strictly while in AP-only provisioning mode (`apRunning && WiFi.status() != WL_CONNECTED`).
- **Fixed browser portal socket pile-up:** Replaced unguarded parallel `1000 ms` `setInterval` fetches in `HTML_PAGE` with sequential, in-flight-guarded `2000 ms` polling with `AbortController` (`4500 ms` timeout) and visibility pausing.

### 2. On-Device Wi-Fi Connection & Provisioning QR Codes (ESP32-S3 & ESP32 Classic)
- **Access Point / Provisioning Mode:**
  - Renders a scannable `WIFI:T:WPA;S:DeskFlow;P:<apPassword>;H:false;;` QR code (with spec-compliant special-character escaping) so Android and iOS devices can join `DeskFlow` directly from the Camera app.
  - Displays SSID (`DeskFlow`), AP password, and setup portal address (`http://192.168.4.1/`).
  - Press `NEXT`/`PREV` to switch to a separate **Setup Portal QR** (`http://192.168.4.1/`), or `PLAY` to close/return.
- **Connected / Station Mode (`Settings → WI-FI & WEB QR`):**
  - Displays Wi-Fi connection status, current SSID, local web URL (`http://<localIP>/`), `deskflow.local`, RSSI, and a scannable QR pointing directly to the local web server URL.
  - Automatically regenerates the cached QR matrix whenever the DHCP IP address changes.
  - **Strict privacy invariant:** Home Wi-Fi passwords are never read, displayed, logged, encoded in QR, or exposed via MQTT/HTTP APIs.
- **ST7789 Display & Memory Efficiency:**
  - Uses built-in `espressif__qrcode` (`ESP_QRCODE_ECC_MED`) backed by a static 408-byte bit-packed `CachedQrMatrix` with zero retained heap allocations and exact integer module scaling + guaranteed 4-module pure-white quiet zones.

### 3. Included Stability, Donation UI & Complete Wireless OTA Improvements
- **ESP32-S3 Intermittent Freeze Fixes:** Non-blocking USB-CDC (`Serial.setTxTimeoutMs(0)`), zero-allocation `LogRingBuffer<4096>`, dirty-checked NVS writes, PSRAM JSON allocators, bounded mutex waits (`250 ms`), cooperative audio task shutdown, RTSP socket timeouts, and 30 s `[HB]` runtime telemetry.
- **ESP32 Donation Screen 2-Line Layout:** Centered bank name on line 1, complete untruncated transfer reference on line 2 with dynamic font sizing, and centered VietQR with 4-module quiet zone.
- **Wireless OTA (`security_version = 5`):** ECDSA P-256 signed manifests + SHA-256 verification is implemented across ESP32 Classic, ESP32-S3 Standard, and ESP32-S3 Speaker + AirPlay, with progress UI paths across the supported clients. Signed OTA delivery still requires configured release signing secrets and runtime/device verification.
