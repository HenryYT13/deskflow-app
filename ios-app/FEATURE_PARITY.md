# iOS feature parity and known limitations

Status values in this report describe the current iOS source, not claims about runtime verification.

| Feature | iOS status | Evidence / limitation |
|---|---|---|
| Production backend connection | IMPLEMENTED_NOT_VERIFIED | `DeskFlowAPIClient` uses `https://df.api.thetechdude.io.vn`; physical network behavior not tested here. |
| Pairing | IMPLEMENTED_NOT_VERIFIED | `POST /api/focus/pair` with canonical `pairing_code`, compatibility `code`, `platform`, and `client_version`; exact 8-character validation; structured safe errors; Keychain token storage. |
| Session restoration | IMPLEMENTED_NOT_VERIFIED | Token and non-secret device metadata are restored from Keychain; foreground refresh remains runtime-unverified. |
| Focus status | IMPLEMENTED_NOT_VERIFIED | Reads `focus_active` or `enabled`; lifecycle refresh and local display tick are implemented but physical timing remains unverified. |
| Start Focus | IMPLEMENTED_NOT_VERIFIED | Uses existing `/api/focus/enable` contract and initializes a server-authoritative display countdown. |
| Math challenge unlock | IMPLEMENTED_NOT_VERIFIED | Uses `/api/focus/challenge` and `/api/focus/verify`; no silent bypass. |
| Notes CRUD | IMPLEMENTED_NOT_VERIFIED | Load/create/delete with successful server payloads authoritative, including empty arrays. |
| Countdowns CRUD | IMPLEMENTED_NOT_VERIFIED | Load/create/delete with successful server payloads authoritative, including empty arrays. |
| Keychain token storage | IMPLEMENTED_NOT_VERIFIED | `kSecClassGenericPassword`; no UserDefaults token storage. |
| 401 token clearing | IMPLEMENTED_NOT_VERIFIED | Clears the token and paired state on an authenticated 401. |
| 403 insufficient scope | IMPLEMENTED_NOT_VERIFIED | Surfaces a read-only/re-pair error when the response contains `insufficient_scope`. |
| Native SwiftUI UI | IMPLEMENTED_NOT_VERIFIED | iPhone/iPad-compatible SwiftUI source with Liquid Glass on iOS 26+ and material fallback on iOS 16+; full Xcode compile is CI-only in this environment. |
| Simulator build | CI_REQUIRED | Workflow runs an unsigned simulator build on macOS GitHub Actions. |
| Physical ARM64 build | CI_REQUIRED | Workflow runs `xcodebuild -sdk iphoneos` and packages `DeskFlow-iOS.ipa`. |
| Sideloadly install | NOT_VERIFIED | Requires a real iPhone and Sideloadly. See `SIDELOADLY.md`. |
| TestFlight upload | OPTIONAL / CONFIG_REQUIRED | Requires Apple Developer/App Store Connect credentials and repository secrets. |
| Background Focus enforcement | MISSING | No iOS background lock/Screen Time enforcement is implemented. iOS restrictions prevent assuming desktop-style window locking. |
| Notifications / alarms | MISSING | No UserNotifications integration in this slice. |
| Widgets / Live Activities | MISSING | Not implemented. |
| Calendar | MISSING | Not implemented in the iOS target. |
| Weather / timetable | MISSING | Not implemented in the iOS target. |
| Spotify | MISSING | Not implemented in the iOS target. |
| LED / station controls | MISSING | Not implemented in the iOS target. |
| Morse / melody | MISSING | Not implemented in the iOS target. |
| AI Copilot / Android web-parity extras | MISSING | Not implemented in the iOS target. |
| Bluetooth / Bonjour device discovery | MISSING | No local-device discovery path is implemented. |
| App Store distribution | NOT VERIFIED | No App Store submission or review has occurred. |

The iOS application is therefore a functional native vertical slice, not complete cross-platform parity. The workflow and reports explicitly distinguish build evidence, backend-contract implementation, and physical-device verification.
