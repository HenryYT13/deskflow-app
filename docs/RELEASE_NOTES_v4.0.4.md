# DeskFlow v4.0.4 Release Notes

**Release Date:** 2026-12-31  
**Type:** Bug-Fix Release (Consistent Optional Donate / Support DeskFlow Section in Settings Across All 6 Platforms)

---

## Highlights & Fixes

### 1. Consistent, Backend-Driven Support DeskFlow Section in Settings (All 6 Platforms)
All DeskFlow clients now expose a consistent, completely optional **Support DeskFlow / Ủng hộ DeskFlow** section directly inside Settings with live backend-driven status, loading/error/retry handling, unavailable-configuration handling (`payment == null`), QR load failure fallbacks, and zero hardcoded payment details:

- **Web (`deskflow-frontend`):**
  - Renamed sidebar Settings entry in Vietnamese to **Cài đặt & Thiết bị** (`Settings & Devices`) for immediate discoverability and cleaned up stray issue numbers (`#78`, `#80`, `#397`, `#499`).
  - Upgraded Settings (`DevicesSettingsPage`, `data-testid="settings-donate-section"`) to load live `/api/donations/statistics` with loading, confirmed community totals, and error + Retry states, plus an inline **Hiện mã QR ủng hộ / Show Support QR** button rendering server-issued QR & bank transfer details right inside Settings (and **Mở trang Ủng hộ** for full polling & history).
  - Upgraded `DonationPage.tsx` with explicit `summaryLoading`, `summaryError` (+ Retry), and QR `<img onError>` fallback + Retry.
- **macOS (`macos/`):**
  - Added a native macOS **`Settings { ... }` SwiftUI scene (`⌘,`)** (`MacSettingsWindowRoot`) so opening **Deskflow → Settings…** always displays Settings including the Support DeskFlow section.
  - Added an optional **Support DeskFlow (Optional)** entry on `MacPairingGateView` so unpaired macOS users can also open the support sheet.
  - Added `getDonationStatistics()` and `getDonationHistory(ids:)` to `DeskFlowApiClient.swift` / `ApiModels.swift`.
  - Upgraded `SettingsMacView` with live confirmed totals, loading, and error + Retry states; upgraded `DonationMacView` with explicit `payment == null` unavailable-configuration handling and `AsyncImage` `.failure` fallback + Retry.
- **Windows (`win/`):**
  - Added `DonationStatisticsDto` and `GetDonationStatisticsAsync()` to `ApiModels.cs` / `DeskFlowApiClient.cs`.
  - Upgraded `SettingsPanel` (`SupportDeskFlowCard`) with live `SupportStatsText` + `SupportRetryButton` and explicit panel switching in `OpenDonation_Click`.
  - Upgraded `DonationPanel` with creation loading status, `payment == null` unavailable-configuration message, `DonationQrImage.ImageFailed` error fallback, full EN/VI localization in `ApplyLanguage()`, and an optional **Support DeskFlow** entry on `PairingGatePanel`.
- **Linux (`linux/`):**
  - Added `_select_page(page_id)` so clicking **Open Support & QR** from Settings synchronizes both the sidebar selection and `content_stack`.
  - Upgraded `_build_settings_page()` (`support_group`) and `_build_donation_page()` with live `/api/donations/statistics` loading/confirmed/error+retry states, explicit `payment == null` unavailable-configuration handling, QR download failure messaging (`donation_qr_error`), bilingual VI/EN strings, and an optional Support entry on `_build_pairing_gate_page()`.
- **Android (`android-app/`):**
  - Upgraded `SettingsScreen` Support DeskFlow card with an **Optional** badge and live `getDonationStatistics()` loading / confirmed / error + Retry state.
  - Fixed `DeskFlowUnifiedScreen` back navigation (`donationReturnRoute`) so pressing Back from `DonationScreen` opened from Settings returns to **Settings** instead of Home.
  - Fixed `DonationScreen` infinite QR spinner (`qrLoading` + `qrLoadFailed` + Retry), fixed infinite `"Đang tải..."` stats text (`summaryLoading` + `summaryError` + Retry), fully localized all strings in `values/strings.xml` and `values-vi/strings.xml`, and added an optional Support DeskFlow button on `PairingScreen`.
- **iOS (`ios-app/`):**
  - Replaced hardcoded `Section("DeskFlow iOS v4.0.2")` in `SettingsTab` with dynamic `CFBundleShortVersionString`.
  - Upgraded `SettingsTab` (`Section("Support DeskFlow")`, `accessibilityIdentifier("settings_donate_section")`) with live `/api/donations/statistics` loading / confirmed / error + Retry states.
  - Upgraded `DonationSupportView` with explicit `isLoadingSummary` / `summaryError` + Retry, QR reload button on `.failure`, and polling connection-lost / timeout messaging.

### 2. Preserved v4.0.3 Audio, MQTT, AirPlay, OTA & Firmware Fixes
- No functional ESP32 firmware changes were introduced; only the unified `DESKFLOW_FW_VERSION` string was synced via `scripts/sync_version.py 4.0.4` for release packaging consistency.
- All `v4.0.1`, `v4.0.2`, and `v4.0.3` releases remain preserved.
- Physical ESP32 hardware was NOT flashed.
