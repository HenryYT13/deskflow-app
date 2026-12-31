# DeskFlow v4.0.5 Release Notes

**Release Date:** 2027-01-01  
**Type:** Feature Release (ESP32-S3 & ESP32 Classic VietQR Donation Screen, Automatic SePay Reconciliation & Real-Time Cross-Platform Sync)

---

## Highlights & New Features

### 1. ESP32-S3 & ESP32 Classic VietQR Donation Screen (`deskflow_s3.ino`, `khkt.ino`)
- **Dedicated Screen (`donate`):** Added **19. Ủng hộ DeskFlow / 19. Support DeskFlow** to both the View Selector menu and button cycling (`PLAY` hold) on ESP32-S3 and ESP32 Classic.
- **High-Contrast VietQR Directly on ST7789 (`240×320`):**
  - Renders backend-issued EMVCo VietQR bitmaps with exact integer pixel scaling (`cell = max(2, min(5, 224 / (qr_size + 8)))`), pure black (`0x0000`) modules on a pure white (`0xFFFF`) card, and a guaranteed **≥4-module ISO/IEC 18004 quiet zone** (e.g., `33×33` VietQR renders at `5px/module` with a `20px` white quiet zone per side inside a `205×205px` card).
  - **Free-Amount Transfer:** No fixed transfer amount (EMVCo Tag `54` omitted), no amount selector, no account login, and no form on the ESP32. Donors enter any amount they choose in their banking app.
  - **Bilingual VI/EN UI:** Displays bank name, backend-configured transfer reference, free-amount scan prompt, and live confirmed community totals.
- **Offline NVS Caching:** Caches the public VietQR bitmap, bank name, transfer reference, and confirmed statistics in NVS (`"deskflow"` namespace: `don_cfg`, `don_sz`, `don_bits`, `don_ref`, `don_bank`, `don_cnt`, `don_amt`), displaying a subtle `CACHE` indicator when offline.
- **Settings Toggle:** Added **MÀN HÌNH ỦNG HỘ / DONATE SCREEN (ON/OFF)** in hardware Settings (persisted in NVS `donate_en`, default `ON`). Disabling it hides the Donate screen from the View menu, skips it during cycling, and ignores remote `switch_view("donate")` commands.
- **Real-Time Thank You Overlay:** Displays a brief, privacy-preserving 8-second **CẢM ƠN ĐÃ ỦNG HỘ! / THANK YOU FOR SUPPORTING!** banner (+ verified VND amount only; never donor names or bank details) ONLY after authenticated backend SePay webhook confirmation arrives over MQTT.

### 2. Backend & Official SePay Integration (`deskflow-backend`)
- **Official VietQR EMVCo Payload Generator (`donations.py`):** Generates NAPAS/VietQR EMVCo payloads (`A000000727`, `QRIBFTTA`, currency `704`, valid CRC-16/CCITT-FALSE, omitting Tag `54` for arbitrary amounts) and packed QR bitmaps from server-only environment configuration (`SEPAY_DONATION_BANK`, `SEPAY_DONATION_ACCOUNT`, `SEPAY_DONATION_MEMO_PREFIX`, `SEPAY_DONATION_STATION_CODE`). Zero secrets or banking credentials are stored in firmware or public APIs.
- **Dual Authenticated SePay Webhooks:** Supports both official SePay `Authorization: Apikey <key>` authentication and HMAC `X-SePay-Signature` + `X-SePay-Timestamp` verification (constant-time comparison).
- **Reusable Station Reference & Idempotency:** Reconciles arbitrary-amount incoming transfers matching either per-session codes (`DFDxxxxxxxx`) or the reusable ESP32 station reference (`DFDSTATION1` by default, matching SePay's `DFD[A-Z0-9]{8}` rule). Strictly enforces idempotency by provider transaction `id`, rejects outgoing/wrong-account/unrelated bank transfers, and keeps donor identities private (`anonymous: true`, no PII exposed).
- **Public ESP32 Config Endpoint:** Added `GET /api/donations/esp32-config` returning only public non-sensitive VietQR bitmap data, bank name, transfer reference, and confirmed statistics.

### 3. Real-Time MQTT & Cross-Platform Synchronization
- **Scoped MQTT Topics & Least-Privilege Mosquitto ACLs:**
  - `deskflow/donation/config` (backend write / station read, retained)
  - `deskflow/donation/stats` (backend write / station read, retained)
  - `deskflow/donation/confirmed` (backend write / station read, non-retained; published ONLY on brand-new verified webhook confirmation, never on duplicates or unmatched events)
  - `deskflow/donation/request` (station write / backend read)
- **Live Client Refresh:** Web, Android, iOS, and macOS Settings/Donate views quietly refresh verified `/api/donations/statistics` every 15 seconds while visible, keeping confirmed totals synchronized with ESP32 and SePay webhooks.

### 4. Preserved v4.0.4 Capabilities & Safety
- Preserves all v4.0.3/v4.0.4 audio playback, MAX98357A I2S engine, AirPlay 1 (RAOP + DACP), Morse Studio, MIDI/Mini-Piano, alarms, 24-LED control, Focus Mode, MQTTS, signed ECDSA P-256 OTA, and pairing features.
- Preserves `v4.0.1`, `v4.0.2`, `v4.0.3`, and `v4.0.4` releases.
- Physical ESP32 hardware was **NOT** flashed automatically.
