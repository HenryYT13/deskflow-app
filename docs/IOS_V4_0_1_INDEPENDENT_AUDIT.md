# DeskFlow iOS v4.0.1 Independent Audit

Date: 2026-12-30
Baseline: `origin/main` at `719363b` (`feat(release): ship DeskFlow 4.0.0 iOS dashboard`)
Scope: iOS source/configuration, pairing contract, cross-platform parity, production health reachability, and release/test evidence.

## Evidence boundary

This report was produced before implementation changes in the audit worktree. The primary checkout was not modified. The production endpoint was contacted only with a read-only health request:

```text
GET https://df.api.thetechdude.io.vn/api/app/health
HTTP 200
{"status":"healthy","service":"deskflow-unified-backend","version":"2.4.1"}
```

No real pairing code, token, credential, or destructive production request was used. The reported physical iPhone behavior is user-provided; physical pairing is not independently verified from this environment.

## Executive findings

| ID | Severity | Area | Status |
|---|---|---|---|
| IOS-PAIR-001 | High | Pairing request contract | Confirmed defect; likely direct cause of backend rejection or incompatible pairing behavior |
| IOS-PAIR-002 | High | Pairing validation/UI | Confirmed contract mismatch; valid 8-character codes are accepted, but the app teaches a wrong 6-character contract |
| IOS-PAIR-003 | Medium | Backend error handling | Confirmed defect; structured pairing errors are surfaced as raw JSON or a generic message |
| IOS-PAIR-004 | Medium | Pairing response/session state | Confirmed incomplete restoration; device ID and pairing metadata are not persisted |
| IOS-SYNC-001 | High | SwiftUI lifecycle/synchronization | Confirmed defect; no automatic initial refresh, foreground refresh, or timer synchronization |
| IOS-STATUS-001 | High | Station connectivity presentation | Confirmed fabricated status; UI displays green/READY without a station status request |
| IOS-FOCUS-001 | High | Focus timer | Confirmed stale countdown presentation; remaining seconds never decrement locally or refresh automatically |
| IOS-PARITY-001 | Medium | iOS feature parity | Confirmed missing functionality across the declared iOS feature surface |
| IOS-CRUD-001 | Medium | Countdowns | Confirmed incomplete CRUD; iOS exposes create/read but no delete action despite a client method |
| IOS-QUALITY-001 | Medium | Localization/accessibility | Confirmed hardcoded English strings and incomplete accessibility metadata |
| IOS-BUILD-001 | Low | CI input ergonomics | Confirmed workflow supports only `upload_to_testflight`; unsigned build requires omitting inputs, which caused a dispatch error during release validation |

## Detailed findings

### IOS-PAIR-001 — iOS omits `client_version` from the pairing body

**Severity:** High
**Affected files:**

- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:48-52`
- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:230-235`
- `android-app/app/src/main/java/com/deskflow/app/data/model/ApiModels.kt:9-14`
- `win/DeskFlow/Services/DeskFlowApiClient.cs:215-224`
- `macos/DeskFlow/Services/DeskFlowApiClient.swift:264-277`
- `linux/src/deskflow/api_client.py:315-325`
- `MEMORY.md:147`

**Reproduction:**

1. Install the v4.0.0 iOS IPA.
2. Enter a real pairing code and tap Pair device.
3. Inspect the outgoing `POST /api/focus/pair` JSON with a test URL protocol or network capture in an authorized test environment.

**Actual:** iOS sends:

```json
{
  "pairing_code": "...",
  "code": "...",
  "device_name": "...",
  "platform": "ios"
}
```

**Expected:** All other clients send the versioned contract, including:

```json
{
  "pairing_code": "...",
  "device_name": "...",
  "platform": "...",
  "client_version": "4.0.1"
}
```

Linux and the other clients also send the compatibility alias `code` in implementations where the backend contract historically accepted it. The iOS implementation is the only client that omits `client_version` entirely. The repository contract explicitly lists `client_version` as a pairing field.

**Root cause:** `PairBody` has no `clientVersion` property, and `pair()` constructs it without a version. This is an implementation defect, not a signing or Keychain issue.

**Impact:** A backend deployment that validates or records client version can reject the request as invalid, or return a response incompatible with the iOS client. The current source cannot prove that this is the only reason for the user's specific production failure, but it is the strongest source-confirmed pairing contract defect.

**Proposed fix:** Add `client_version` to `PairBody`, source it from a single iOS release constant/version configuration, and add the existing compatibility `code` field only if the deployed contract test confirms it is still required. Do not remove fields from other clients.

**Regression tests:** Assert the exact encoded iOS pairing JSON contains `pairing_code`, `device_name`, `platform`, and `client_version`; assert no token or raw pairing code is logged.

### IOS-PAIR-002 — UI and local validation teach a 6-character code while the contract/documentation says 8

**Severity:** High
**Affected files:**

- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:44-46`
- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:438-447`
- `shared/api-contracts/openapi.yaml:90-95`
- `linux/src/deskflow/i18n.py:19-20`
- `android-app/app/src/main/res/values/strings.xml:86`

**Reproduction:**

1. Open the iOS pairing screen.
2. Observe the label `6-character pairing code`.
3. Enter any six-character alphanumeric value.
4. Observe that the local button gate permits it and the API client accepts it.

**Actual:** iOS accepts any alphanumeric code of length six or more and presents six characters as the user-facing contract. The shared OpenAPI summary says 8-character code, and the Linux/Android UX presents an 8-character example.

**Expected:** The UI and validation must match the backend's actual production pairing-code format. If the backend allows variable length, the UI must say “pairing code” without asserting six or eight and validation must reflect the verified server rule.

**Root cause:** The iOS vertical slice copied a permissive Linux-style minimum without resolving the documented 8-character discrepancy against the deployed backend.

**Impact:** Users can enter a code that looks valid locally but is rejected by the server, receiving a generic error. This directly matches the observed “invalid/error” experience, although a real code and server response are required to establish whether a particular code was expired, consumed, or malformed.

**Proposed fix:** Verify the deployed backend rule using a non-destructive contract fixture/test or backend owner evidence, then make iOS validation and copy identical to the verified rule. Do not guess by hardcoding eight if the production server accepts other lengths.

**Regression tests:** Boundary tests for empty, non-alphanumeric, valid production-format, and too-short codes; UI test that the pairing affordance and validation message use the same rule.

### IOS-PAIR-003 — Structured backend pairing errors are discarded

**Severity:** Medium
**Affected files:**

- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:207-220`
- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:96-108`
- `linux/src/deskflow/api_client.py:237-280`
- `macos/DeskFlow/Services/SelfTestRunner.swift:83-95`

**Reproduction:**

1. Return a realistic backend response such as HTTP 403 with `{"error":{"code":"pair_code_invalid"}}`.
2. Call `DeskFlowAPIClient.pair()`.
3. Observe the UI error.

**Actual:** iOS converts all non-401/non-`insufficient_scope` responses to `DeskFlowAPIError.http(status:message:)`, where `message` is the entire raw response body. The UI displays that raw JSON. A malformed/empty response becomes `DeskFlow request failed.`

**Expected:** The app should preserve a safe structured error code and show a human-readable, localized message such as “The pairing code is invalid, expired, or already used. Generate a new code.” It must not expose response dumps or secrets.

**Root cause:** The iOS client has no equivalent of the other clients' error-payload parser and uses raw body text as the message.

**Proposed fix:** Add a typed error payload parser for `error.code`, `error.message`, `detail`, and `retry_after`, map known pairing/auth errors to safe user-facing messages, and keep raw bodies out of UI/logs.

**Regression tests:** `pair_code_invalid`, `rate_limited`, `cooldown`, malformed JSON, empty body, 401, and 403 `insufficient_scope` fixtures.

### IOS-PAIR-004 — Session restoration loses device identity and metadata

**Severity:** Medium
**Affected files:**

- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:24-40`
- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:54-61`
- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/KeychainTokenStore.swift:1-72`
- `ios-app/FEATURE_PARITY.md:9`

**Actual:** The token is restored from Keychain, but `deviceId` is only assigned in memory after a successful pair. On a new process launch, `isPaired` is true while `deviceId` is nil. Scopes, expiry, and server device name are also not restored.

**Impact:** Later device-management and station-target features cannot safely identify the paired device. The current vertical slice does not use `deviceId` yet, so this is incomplete architecture rather than the direct pairing failure.

**Proposed fix:** Store only non-secret metadata in a small Codable Keychain record or protected preferences, retain the token in Keychain, restore the record at initialization, and clear all metadata on 401/unpair. Do not move the token to UserDefaults.

**Regression tests:** Pair, terminate/recreate client, verify restored identity/scopes; 401 clears token and metadata.

### IOS-SYNC-001 — No lifecycle-driven refresh or foreground synchronization

**Severity:** High
**Affected files:**

- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:36-44`
- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:113-167`

**Actual:** `refresh()` runs only when the toolbar button is tapped. `ContentView` has no `.task`, `.refreshable`, `scenePhase`, notification observer, or timer. A successful pair does not automatically load Focus, Notes, or Countdowns.

**Expected:** After pairing, on initial appearance, and when returning to foreground, the client should fetch authoritative state. Focus state should not rely on stale launch data.

**Impact:** The UI can show stale or default state after pairing, backgrounding, or server-side changes.

**Proposed fix:** Add a single guarded refresh coordinator using `scenePhase`, initial `.task`, and cancellation-aware polling appropriate for iOS. Avoid duplicate concurrent refreshes.

**Regression tests:** Initial paired appearance triggers one refresh; foreground transition refreshes once; concurrent refresh requests coalesce/cancel safely.

### IOS-STATUS-001 — Station status is presented as connected without evidence

**Severity:** High
**Affected files:**

- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:202-234`
- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:225-230`

**Actual:** The Station card always renders a green dot and `READY`. It does not call `/api/app/control/status`, does not decode station state, and cannot distinguish online, offline, stale, or no station selected.

**Expected:** Display only server-reported status, with explicit unknown/offline states when no successful status response exists.

**Impact:** The app violates the requirement not to fabricate connectivity/status and can mislead users about ESP32 availability.

**Proposed fix:** Implement the existing status endpoint and models used by Android/macOS/Windows/Linux, render `unknown` until a successful response, and mark stale data with timestamp/error state.

**Regression tests:** Success, offline/network error, missing station object, and stale timestamp fixtures; assert no green/READY state before success.

### IOS-FOCUS-001 — Focus countdown never ticks

**Severity:** High
**Affected files:**

- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:319-321`
- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:73-90`
- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowModels.swift:58-75`

**Actual:** The view formats the server's `remaining_seconds` once. There is no timer, server-time calculation, or periodic refresh. The displayed value remains fixed until a manual refresh or another request updates it.

**Expected:** Use server-authoritative time plus a monotonic/local tick for display, periodically resyncing with the backend and never allowing a local display to override server state.

**Impact:** Focus time shown to the user is inaccurate and can remain active after expiry in the UI.

**Proposed fix:** Model server timestamp/expiry if provided by the contract; otherwise use a one-second display timer bounded by the last server value and resync on foreground. Do not add an unlock bypass.

**Regression tests:** Countdown decrements once per second, clamps at zero, resyncs after foreground, and handles server expiry.

### IOS-PARITY-001 — Major iOS feature surface is missing

**Severity:** Medium
**Affected files:**

- `ios-app/FEATURE_PARITY.md:23-32`
- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:42-166`

**Actual:** The iOS client only implements pairing, Focus status/start/challenge/verify, Notes, and Countdowns. It has no device management, station status/control, alarms, timetable, weather, Spotify, calendar, Morse, melodies, settings, AI, notifications/widgets, or discovery.

**Expected:** The feature matrix must distinguish supported, unsupported-by-iOS, and planned features. Features supported by the existing REST contract should be implemented in a scoped parity increment rather than represented by placeholder UI.

**Impact:** The v4.0.0 iOS app is a vertical slice, not full parity. The report correctly documented this, but the requested v4.0.1 scope requires an explicit implementation plan and acceptance tests.

**Proposed fix:** Build parity in contract-backed slices, starting with device/status/control, alarms, timetable/weather, Spotify, settings, Morse/melody, and AI. Do not add controls until each request/response is verified against existing clients.

**Regression tests:** Feature-level contract fixtures and acceptance tests for every implemented endpoint; unavailable features must remain absent or clearly marked rather than simulated.

### IOS-CRUD-001 — Countdowns cannot be deleted from the iOS UI

**Severity:** Medium
**Affected files:**

- `ios-app/DeskFlowIOSCore/Sources/DeskFlowIOSCore/DeskFlowAPIClient.swift:160-166`
- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:370-418`

**Actual:** The API client has `deleteCountdown(id:)`, but `CountdownsCard` renders no delete action. Notes expose deletion; Countdowns do not.

**Expected:** CRUD parity means the supported delete operation is reachable and server-authoritative.

**Proposed fix:** Add a destructive delete action with in-flight guard/coalescing, preserving local state on errors and clearing it when the successful server response is `countdowns: []`.

**Regression tests:** Delete last countdown, verify empty successful response clears the UI; 500/network failure leaves prior state intact; duplicate taps issue one request.

### IOS-QUALITY-001 — Hardcoded English and limited accessibility

**Severity:** Medium
**Affected files:**

- `ios-app/DeskFlowIOS/DeskFlowIOSApp.swift:96-108`, `:138-455`
- `ios-app/DeskFlowIOS/Info.plist:1-25`

**Actual:** All user-visible strings are hardcoded English. Toolbar icons lack explicit accessibility labels, the pairing form lacks localized validation/accessibility hints, and no localization catalog/resources exist.

**Expected:** Use Swift localization resources and provide labels/values/hints for controls, dynamic status, errors, and destructive actions. Support Dynamic Type and VoiceOver without relying only on color.

**Proposed fix:** Add `Localizable.xcstrings` or localized resources, centralize user-facing strings, add accessibility labels/values, and validate large text/layout in UI tests.

**Regression tests:** Localization key coverage, VoiceOver element labels in UI tests, Dynamic Type snapshots/layout checks.

### IOS-BUILD-001 — Manual unsigned dispatch input mismatch

**Severity:** Low
**Affected files:** `.github/workflows/ios-testflight.yml:3-10`

**Actual:** The workflow exposes only `upload_to_testflight`. Dispatching with `build_unsigned` and `upload_testflight` fails with HTTP 422 because those inputs are not declared. Omitting the input correctly runs the unsigned branch.

**Impact:** Release operators can mistake a dispatch schema error for a runner/build failure.

**Proposed fix:** Either document the exact dispatch command (`-f upload_to_testflight=false`) or add a clearly named unsigned input. Keep signed TestFlight behavior unchanged.

## Cross-platform feature matrix (source-level)

| Capability | Android | macOS | Windows | Linux | iOS v4.0.0 |
|---|---:|---:|---:|---:|---:|
| Pairing + token/session | Yes | Yes | Yes | Yes | Partial / contract defect |
| Focus status/start/challenge/verify | Yes | Yes | Yes | Yes | Partial |
| Notes + Countdowns CRUD | Yes | Yes | Yes | Yes | Partial; countdown delete UI missing |
| Device management | Yes | Yes | Yes | Yes | Missing |
| Station status and display target | Yes | Yes | Yes | Yes | Missing; fabricated card |
| LED/lamp/display controls | Yes | Yes | Yes | Yes | Missing |
| Alarms | Yes | Yes | Yes | Yes | Missing |
| Timetable/weather/calendar | Yes | Yes | Yes | Yes | Missing |
| Spotify | Yes | Yes | Yes | Yes | Missing |
| Morse/melody | Yes | Yes | Yes | Yes | Missing |
| Settings/localization | Yes | Partial | Partial | Yes | Missing localization |
| AI/web-parity extras | Yes | No | No | No | Missing |
| Background Focus enforcement | Android-specific | Desktop lock | Desktop lock | Desktop lock | Not implemented / OS constrained |
| Notifications/widgets/Live Activities | Widgets/notifications | Menu bar | No native parity | No native parity | Missing |

## Verification status before fixes

- **Implemented in source:** iOS vertical slice, Keychain token storage, basic REST methods, SwiftUI dashboard, unsigned IPA workflow.
- **Automatically verified in this audit:** source comparison, production health reachability, static endpoint inventory, prior CI artifact evidence from v4.0.0.
- **Not integration-tested in this audit:** real pairing with a valid production code, authenticated production calls, station control, Spotify, alarms, or feature parity flows.
- **Not physically verified in this audit:** iPhone pairing, session restoration, Focus timing, VoiceOver, background behavior, and Sideloadly runtime behavior.
- **Blocked/limited:** local full Xcode app build is unavailable when only Command Line Tools are active; backend pairing cannot be safely tested without an isolated valid code and authorized test data.

## Ordered implementation plan

1. Fix and test pairing contract/version field, verified code rule, and structured safe errors.
2. Add session metadata restoration and lifecycle refresh with request coalescing.
3. Remove fabricated station state; implement authoritative status models and display.
4. Fix Focus countdown and Countdown deletion invariants.
5. Add contract-backed iOS parity slices with tests and update the matrix after each slice.
6. Add localization/accessibility and UI tests.
7. Synchronize 4.0.1, run Swift/Android/Linux/desktop checks relevant to changed contracts, run GitHub simulator/device builds, inspect the IPA, and report physical verification separately.
