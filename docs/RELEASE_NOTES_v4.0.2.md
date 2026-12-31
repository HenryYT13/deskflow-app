# DeskFlow v4.0.2 Release Notes

Bug-fix and security-hardening release preserving full backward compatibility with DeskFlow v4.0.1 hardware, partitions, and settings.

## Highlights

### 1. ECDSA P-256 Signed OTA Manifest & Device Trust-Store Provisioning
- Provisioned the production ECDSA NIST P-256 trust root (`key_id: ead333f444e465a87beb43dc930d4e0c24354e77459a91216078605849726f7d`, 91-byte DER SPKI) in `DeskFlowOtaTrustStore.h` with zero private key material in the repository.
- Wired `deskflow::ota::executeSignedHttpsOta()` in both ESP32-S3 (`deskflow_s3.ino`) and ESP32 Classic (`khkt.ino`) to fetch signed `DeskFlow OTA 1` manifests and images exclusively from the fixed HTTPS origin (`https://df.api.thetechdude.io.vn`) using the built-in CA bundle with redirects disabled and NTP wall-clock validation.
- Added fail-closed `NvsVersionState::seedIfMissing()` (`deskflow-ota` / `floor`, CRC32-protected `DFO1` record, baseline `security_version=2`) and preserved ESP-IDF bootloader rollback confirmation (`confirmBoot()`).
- CI signs and OpenSSL-verifies `.manifest` files for all 3 firmware variants (`esp32s3-speaker-airplay`, `esp32s3-standard`, `esp32-classic`) and publishes the 91-byte public trust root (`DeskFlow-4.0.2-ota-trust-root.pub.der`).

### 2. Hardware-Aware OTA Variant Selection & Partition Table Verification
- ESP32-S3 and ESP32 Classic firmware now publish live hardware telemetry (`mcu`, `chip_id`, `flash_mb`, `psram_mb`, `external_speaker`, `airplay`, `sd_card`, `fw_variant`, `ota_slot_bytes`, `ota_trust_store_provisioned`, `ota_key_id`, `ota_security_version`) over MQTTS.
- Verified exact partition-table compatibility against physical ESP32-S3 N16R8 layout (`nvs 0x9000/0x5000`, `otadata 0xe000/0x2000`, `app0 0x10000/0x640000`, `app1 0x650000/0x640000`, `spiffs 0xc90000/0x360000`, `coredump 0xFF0000/0x10000`) and ESP32 Classic `min_spiffs` (`0x1E0000` slots), enforced by `firmware-esp32/tests/test_partition_compatibility.py`.
- Backend (`deskflow-backend`) enforces chip_id, filename variant coherence, partition limits, `SHA256SUMS.txt` verification, and signed `.manifest` serving (`GET /api/app/control/ota/manifest`).

### 3. Restored Optional Donate / Support DeskFlow Section in Settings (All 6 Platforms)
- Restored and standardized the branded, localized (VI/EN), strictly optional **Support DeskFlow / Ủng hộ DeskFlow** section directly inside Settings across **Android, iOS, Web, macOS, Windows, and Linux**.
- Added full iOS optional donation support (`DeskFlowIOSCore` `/api/donations*` client + `DonationSupportView` with server-proxied VietQR and 3-second server confirmation polling).
- Added cross-platform regression tests guarding that the Settings Donate section remains present and optional in future releases.

## Firmware & App Assets Included
- **ESP32-S3 External Speaker + AirPlay:** `DeskFlow-4.0.2-esp32s3-speaker-airplay.bin`, `.manifest`, and `-flash-pkg.zip`
- **ESP32-S3 Standard:** `DeskFlow-4.0.2-esp32s3-standard.bin`, `.manifest`, and `-flash-pkg.zip`
- **ESP32 Classic (WROOM-32):** `DeskFlow-4.0.2-esp32-classic.bin`, `.manifest`, and `-flash-pkg.zip`
- **OTA Public Trust Root:** `DeskFlow-4.0.2-ota-trust-root.pub.der`
- **Android:** `DeskFlow-4.0.2-android.apk`
- **iOS (Unsigned ARM64):** `DeskFlow-4.0.2-ios-unsigned-arm64.ipa`
- **Windows (x64):** Installer `.exe` & portable `.zip`
- **macOS (Apple Silicon):** `.dmg` & `.zip`
- **Linux:** `.deb`, `.rpm`, `.AppImage`, `.tar.gz`
- **Checksums:** `SHA256SUMS.txt`

## Upgrade Note (ESP32-S3 App-Only USB Upgrade — Preserves NVS/Wi-Fi/MQTT)
```bash
esptool --port <PORT> --baud 921600 write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x10000 DeskFlow-4.0.2-esp32s3-speaker-airplay.bin
```
