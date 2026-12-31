# iOS Feature Parity & Known Limitations (v4.0.1)

Status values reflect actual verified source and CI build coverage; physical iPhone verification is listed separately.

| Feature | iOS status | Evidence / limitation |
|---|---|---|
| App Icon & Brand Logo | IMPLEMENTED | Full-bleed opaque RGB 1024×1024 + iPhone/iPad icon set in `Assets.xcassets/AppIcon.appiconset` plus matching SwiftUI `DeskFlowBrandMark`. |
| Production Backend Connection | IMPLEMENTED | `DeskFlowAPIClient` targets `https://df.api.thetechdude.io.vn` (`User-Agent: DeskFlow-iOS-SwiftUI/4.0.1`). |
| Pairing & Keychain Auth | IMPLEMENTED_UNIT_TESTED | `POST /api/focus/pair`, 8-char validation, Keychain token + session metadata, 401 session wipe, 403 `insufficient_scope` notice. |
| Standalone Focus Mode (No Hardware) | IMPLEMENTED_UNIT_TESTED | `StandaloneFocusSession` runs locally with presets (15/25/45/60m) even when unpaired or offline; syncs with server math-challenge Focus when paired. |
| Focus Math Challenge Unlock | IMPLEMENTED_UNIT_TESTED | Uses `/api/focus/challenge` and `/api/focus/verify` without any silent bypass. |
| Notes & Countdowns CRUD | IMPLEMENTED_UNIT_TESTED | Authoritative backend payloads including empty collections. |
| Spotify Remote Control & AirPlay Picker | IMPLEMENTED_UNIT_TESTED | `/api/app/spotify/status`, `/playback`, `/volume` plus native `AVRoutePickerView` to stream iPhone Spotify/Apple Music audio directly to DeskFlow via AirPlay 1 (RAOP). |
| Station Hardware Controls | IMPLEMENTED_UNIT_TESTED | LED on/off/color/brightness, Display view switcher (with `/switch-view` fallback), Clock Style Studio, Morse studio, Emergency Alarm stop. |
| Alarms & Timetable | IMPLEMENTED | Alarms list/create/toggle/delete and Today's Timetable view. |
| Optional Donate / Support DeskFlow in Settings | IMPLEMENTED_UNIT_TESTED | Dedicated `Section("Support DeskFlow")` inside `SettingsTab` opening `DonationSupportView` (uses backend `/api/donations*` + server-proxied VietQR `/api/donations/{id}/payment-qr`, 3s server confirmation polling, strictly optional with zero gated features). |
| App Intents (Siri & Shortcuts) | IMPLEMENTED | `StartDeskFlowFocusIntent`, `CheckDeskFlowFocusIntent`, `ToggleDeskFlowLampIntent`, `SwitchDeskFlowViewIntent`, `DeskFlowAppShortcuts` (`AppIntents`, iOS 16+). |
| Local Notifications | IMPLEMENTED | `UNUserNotificationCenter` Focus-completion reminders (`DeskFlowNotificationManager`). |
| Live Activities (`ActivityKit`) | PARTIAL (APP-SIDE) | `DeskFlowFocusAttributes` and `DeskFlowLiveActivityManager` implemented with `NSSupportsLiveActivities=true`; Lock Screen / Dynamic Island rendering requires a signed Widget Extension bundle (Apple Developer provisioning). |
| WidgetKit Home Screen Extension | ENTITLEMENT_REQUIRED | Separate Widget Extension bundle ID + App Group provisioning requires a paid Apple Developer account; intentionally omitted from the unsigned sideload IPA so Sideloadly / AltStore installs succeed cleanly. |
| System-Level Screen Time / App Blocking | ENTITLEMENT_REQUIRED | Apple's `FamilyControls` / `ManagedSettings` requires Apple-approved `com.apple.developer.family-controls` entitlement; not claimed or faked in unsigned builds. |
| Unsigned ARM64 IPA & Simulator CI Build | CI_VERIFIED | Built automatically via GitHub Actions (`macos-15-intel`, Xcode 26.3) and attached to GitHub Release `v4.0.1`. |
| Physical iPhone Runtime Verification | PENDING_HARDWARE | Sideloadly install, Siri Shortcuts invocation, AirPlay audio handoff, and notification delivery require physical iPhone testing. |
