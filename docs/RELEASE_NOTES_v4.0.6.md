# DeskFlow v4.0.6 — Complete Cross-Platform Donation Implementation

DeskFlow **v4.0.6** delivers end-to-end, zero-form, arbitrary-amount VietQR donation parity across **ESP32 Classic**, **ESP32-S3 Standard**, **ESP32-S3 Speaker + AirPlay**, **Web**, **Android**, **iOS**, **macOS**, **Windows**, and **Linux** — backed by server-generated unique random references, local EMVCo PNG rendering, per-device private confirmation routing, offline QR caching, and native OS notifications.

## Highlights

- **Zero-form immediate VietQR UX:** Settings → **Ủng hộ DeskFlow / Support DeskFlow** immediately displays a scannable arbitrary-amount VietQR (EMVCo Tag 54 omitted) with **Tải mã QR / Download QR** directly below the image and an optional **Làm mới mã QR / Refresh QR** action. No donor form, amount input, or login required.
- **Unique server-generated random references:** Every client installation and ESP32 station receives a cryptographically secure random reference (`DFD<8-alnum>`), paired with an opaque session credential (`session_token`) or station-scoped MQTT ACLs (`deskflow/station/<station_id>/donation/*`). Previous references stay reconcilable for delayed or repeated transfers from downloaded QRs.
- **Local server-side VietQR PNG + ESP32 bitmap:** Replaced external `vietqr.app` image fetching with local canonical EMVCo + PNG rendering (`box_size=12`, 4-module quiet zone, pure black on white) shared identically with ESP32 QR bitmaps.
- **Native QR PNG export & persistent offline cache:**
  - **Web:** Browser PNG download + `localStorage` offline cache.
  - **Android:** `MediaStore` PNG export (`Pictures/DeskFlow/`) + internal offline PNG cache.
  - **iOS:** Photos (`UIImageWriteToSavedPhotosAlbum`) + native `ShareLink` PNG export + Application Support cache + full Vietnamese/English localization.
  - **macOS:** `NSSavePanel` PNG export + Application Support cache.
  - **Windows:** `FileSavePicker` PNG export + `%LOCALAPPDATA%\DeskFlow` cache.
  - **Linux:** `Gtk.FileDialog` PNG export + `~/.config/deskflow` (`0600`) cache.
  - **ESP32 Classic & ESP32-S3:** Direct **Ủng hộ DeskFlow / Support DeskFlow** Settings action + NVS offline QR/session cache + automatic 8-second `CẢM ƠN ĐÃ ỦNG HỘ!` / `Đã nhận: <amount> đ` overlay returning to the previous view.
- **App-wide confirmation monitoring & native OS notifications:**
  - **Web:** Dedicated VAPID **Web Push** (`public/sw.js` `push` + `notificationclick`) + Browser `Notification` API + global toast fallback.
  - **Android:** App-wide confirmation monitor + `ON_RESUME` recovery + `NotificationHelper` native notifications + Toast fallback. *(Remote closed-app FCM push requires Firebase `google-services.json` & server credentials not present in this repository.)*
  - **iOS:** App-wide confirmation monitor + `scenePhase` resume recovery + `UNUserNotificationCenter` local notifications + in-app banner fallback. *(Remote closed-app APNs push requires Apple Developer signing & APNs key not present for unsigned sideloaded IPA builds.)*
  - **macOS:** App-wide monitor (foreground + menu bar resident) + `UNUserNotificationCenter` + in-app banner fallback.
  - **Windows:** App-wide monitor + `AppNotificationManager` native Windows Toast + InfoBar fallback + 15s stats sync.
  - **Linux:** App-wide GLib monitor + `Gio.Notification` desktop notifications + `Adw.Toast` fallback + 15s stats sync.
- **Hardware & Firmware preservation:** Preserves all v4.0.5 features (MAX98357A unified audio, AirPlay 1, MIDI/Morse/Alarms, MQTTS, ECDSA P-256 signed OTA manifests, partition tables, GPIO mappings).
