# DeskFlow iOS / iPadOS

This directory contains the first native SwiftUI iOS/iPadOS vertical slice. It is intentionally separate from the existing macOS target.

## Implemented in this slice

- Native SwiftUI navigation that adapts to iPhone and iPad layouts.
- Backend pairing through `POST /api/focus/pair` with the canonical versioned payload, exact 8-character validation, and safe structured error mapping.
- Keychain-backed device token and session metadata storage; tokens are not written to `UserDefaults`.
- Focus status, lifecycle refresh, server-authoritative display countdown, Focus start, and the existing challenge/verify unlock flow.
- Server-authoritative Notes and Countdowns read/create/delete flows with duplicate mutation guarding.
- Authoritative station status display through `/api/app/control/status`; unknown state is shown until the server reports station data.
- Explicit handling for `401`, `403 insufficient_scope`, invalid input, structured backend errors, and malformed responses.

## Source layout

- `DeskFlowIOS/` — iOS application target and SwiftUI presentation.
- `DeskFlowIOSCore/` — Foundation networking, models, Keychain store, and package tests.

The slice does not claim complete feature parity, background Focus enforcement, widgets, notifications, Bluetooth, or App Store distribution. Those remain unverified or outside this bounded increment.

## Verification

The local environment verified the core library with:

```bash
cd ios-app/DeskFlowIOSCore
swift build
```

`swift test` was attempted but is blocked locally because the installed Command Line Tools cannot resolve `XCTest`. Full Xcode is also unavailable here, so the native app, simulator, physical `iphoneos` build, IPA packaging, signing, and iPhone runtime are **not locally verified**. GitHub Actions runs the missing simulator and unsigned physical-device jobs; its artifact is the evidence source for `DeskFlow-iOS.ipa`. See [`SIDELOADLY.md`](SIDELOADLY.md), [`PHYSICAL_DEVICE_CHECKLIST.md`](PHYSICAL_DEVICE_CHECKLIST.md), and [`FEATURE_PARITY.md`](FEATURE_PARITY.md).
