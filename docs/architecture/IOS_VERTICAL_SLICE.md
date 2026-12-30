# iOS / iPadOS vertical slice

## Scope

The repository previously had native Android, Windows, Linux, macOS, and ESP32 targets but no iOS/iPadOS source target. This increment adds a separate SwiftUI application boundary under `ios-app/` and a Foundation-based core package.

## Verified source contract used

The implementation uses only routes already present in the existing clients:

- `POST /api/focus/pair`
- `GET /api/focus/status`
- `POST /api/focus/enable`
- `POST /api/focus/challenge`
- `POST /api/focus/verify`
- `GET/POST/DELETE /api/app/control/notes`
- `GET/POST/DELETE /api/app/control/countdowns`

`FocusStatus` accepts both `focus_active` and `enabled`, matching the observed backend response variation. Notes and countdowns replace local arrays only from successful server payloads, including empty arrays.

## Security boundary

The device token is stored through `KeychainTokenStore` (`kSecClassGenericPassword`) and is never persisted to `UserDefaults`. A `401` removes the current token and marks the client unpaired. A `403` response containing `insufficient_scope` is surfaced as a read-only/re-pair error.

## Current status

- **Implemented:** native SwiftUI shell, iPhone/iPad-compatible layout, pairing, Keychain storage, Focus challenge flow, Notes and Countdowns vertical slice, XCTest source.
- **Locally verified:** `swift build` for the Foundation core library; workflow YAML and `Info.plist` validation.
- **Not locally verified:** XCTest execution, simulator/device build, unsigned IPA packaging, signing, physical iPhone/iPad behavior, background Focus enforcement, widgets, notifications, Bluetooth, complete feature parity, and App Store/TestFlight distribution.
- **Blocked in this environment:** `swift test` cannot resolve `XCTest`; full `xcodebuild` is unavailable because the active developer directory provides Command Line Tools rather than Xcode. GitHub Actions on macOS is the required build evidence for the IPA.
