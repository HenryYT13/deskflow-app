# DeskFlow — AI Coding Agent Operational Manual

This document defines mandatory operational rules for AI coding agents working in `HenryYT13/deskflow-app`. Keep changes grounded in actual source code, not stale documentation.

---

## 1. Mandatory Workflow

### Before Coding
1. **Read [`MEMORY.md`](MEMORY.md)** to load the verified architecture, platform layout, and backend contract.
2. **Inspect the actual target source files** (`FocusApiService.kt`, `DeskFlowApiClient.cs`, `api_client.py`, `DeskFlowApiClient.swift`, `khkt.ino`) rather than trusting `README.md` or `shared/api-contracts/`.
3. **Identify cross-platform & backend impact:** Determine which of the 5 targets (Android, Windows, Linux, macOS, ESP32) are affected and whether the external backend contract is impacted.
4. **Check for existing helpers/implementations** before writing new ones (e.g., `ScheduledDarkModeEvaluator`, `MorseCodeConverter`, `FocusLockState`/`FocusLockPolicy`/`FocusWindowLock`, `ClockConfig`).
5. **Plan complex changes** explicitly when modifying Focus locking, pairing, multi-platform API schemas, or ESP32 state machines.

### After Coding
1. **Review `git diff`** to ensure changes are minimal, scoped, and preserve unrelated work and comments.
2. **Run relevant tests and build checks** for every modified platform.
3. **Check for regressions** in Focus lock behavior, `401` token clearing, authoritative note/countdown deletion, and `VERSION` synchronization.
4. **Update documentation** (`MEMORY.md`, `shared/api-contracts/`, platform READMEs) if contracts, dependencies, pins, or builds changed.
5. **Report only what was actually verified**—explicitly list any platform builds/tests that could not run in the current environment.

---

## 2. Architecture Rules

- **Keep pure domain/policy logic UI-free:**
  - Windows: [`FocusLockPolicy`](win/DeskFlow/Models/FocusLockPolicy.cs) and [`ApiModels.cs`](win/DeskFlow/Models/ApiModels.cs) must remain free of WinUI types so `win/Tests/DeskFlow.Tests.csproj` runs on `net8.0` cross-platform.
  - Linux: [`models.py`](linux/src/deskflow/models.py) and [`api_client.py`](linux/src/deskflow/api_client.py) must remain free of `Gtk`/`Adw` imports so `unittest` runs headless.
  - macOS: Keep business models and `DeskFlowApiClient` testable via `MockURLProtocol` (`SelfTestRunner.swift` / `DeskFlowTests.swift`).
- **Maintain authoritative backend state:** For Notes, Countdowns, Alarms, and Focus status, treat HTTP `200` server payloads as truth. Never clear local state on `500`/network error, and always clear the last item when the backend returns `notes: []` or `countdowns: []`.
- **Prevent duplicate destructive requests:** Preserve in-flight delete guards (`_in_flight_note_deletes` / `_in_flight_countdown_deletes` or equivalent).
- **Respect existing state & networking abstractions:** Route all HTTP calls through `FocusRepository`/`FocusApiService` (Android), `DeskFlowApiClient` (Win/Lin/Mac), or `PubSubClient` + `onMqttMessage` (ESP32). Do not introduce competing HTTP clients or raw socket hacks.
- **Avoid unnecessary dependencies:** Linux uses Python stdlib `urllib.request` (do not add `requests`/`httpx` without updating `.deb`/`.rpm` packaging). Keep ESP32 libraries aligned with `.github/workflows/release.yml`.

---

## 3. Cross-Platform Development

- **Never assume feature parity:** Android currently contains Web-parity features (AI Copilot, Morning Briefing, OTA manager, Boot Logo, Arcade launcher, Screenshot capture, Melody library) that Windows, Linux, and macOS do not have. Document platform scope explicitly.
- **Respect OS-specific Focus Lock constraints:**
  - **Android:** Foreground service (`specialUse`) + `SYSTEM_ALERT_WINDOW` overlay (`FocusNotificationService`).
  - **Windows:** `AppWindow.Closing` cancellation + `SetWindowPos(HWND_TOPMOST)` + `OverlappedPresenter` (`WindowsAppSDK 1.5` lacks `IsClosable`).
  - **Linux:** `close-request` + `app.quit` blocking + X11 `_NET_WM_STATE_ABOVE` via `libX11`; Wayland compositors forbid forced always-on-top.
  - **macOS:** `NSWindow.level = .floating` + `applicationShouldTerminate` + `NSEvent` local monitor blocking `⌘Q/⌘W/⌘M/⌘H`.
- **Respect ESP32 hardware limits:** Display is portrait `240×320` ST7789 (fixed 3.3V backlight—no software screen dimming), 3 tactile buttons (`PLAY`, `NEXT`, `PREV`), 24 WS2812B LEDs, passive/active buzzer, and battery ADC only. Never block `loop()` with long `delay()` calls; use non-blocking `millis()` state machines (as in `alarm_tune.cpp` and `melody.h`).
- **Keep `VERSION` unified:** Edit `VERSION` and run `python3 scripts/sync_version.py`. Do not manually bump individual client files without updating `VERSION` (and fix any hardcoded version strings you encounter).

---

## 4. Backend & API Rules

- **Verify across all 4 clients + ESP32** before changing any endpoint path, HTTP method, or JSON field.
- **Preserve known schema quirks:**
  - Canonical base URL is `https://df.api.thetechdude.io.vn`; auto-migrate legacy `10th012013.duckdns.org` HTTP URLs.
  - Clock style endpoint in all clients is `/api/app/control/clock-style` (hyphenated) and sends string style codes (`digital_classic`, `digital_minimal`, `digital_neon`, `analog`, `flip`, `binary`, `word`).
  - Display view switch calls `/api/app/control/display/view` with fallback on `404`/`405` to `/api/app/control/display/switch-view`.
  - Timetable `week_number` can be a JSON number or string (`FlexibleStringConverter` on Windows).
  - Focus status may return `focus_active` and/or `enabled`.
- **Handle errors & offline conditions cleanly:**
  - HTTP `401` on authenticated calls must clear the local `device_token` (`clearAuth()`).
  - HTTP `403` with `insufficient_scope` must surface a clear read-only/re-pair message.
  - Suppress stale focus re-lock responses during unlock transitions (`_suppressRelockUntil` pattern).
  - Keep `1s` telemetry loops resilient against timeouts/offline states without blocking UI threads.

---

## 5. Security

- **Authentication & Tokens:**
  - Never hardcode bearer tokens, pairing codes, Wi-Fi passwords, OAuth client secrets, or signing keystores for release builds.
  - Never log `Authorization` headers, `device_token` values, or `google_client_secret` (verify with log-redaction tests as in `test_linux_app.py`).
- **Local Storage:**
  - Android must keep credentials in `EncryptedSharedPreferences` (`allowBackup="false"`).
  - Linux config (`settings.json`) must retain `0600` (`S_IRUSR | S_IWUSR`) permissions.
  - When touching Windows/macOS auth storage, prefer OS-secure stores (DPAPI / Keychain) over expanding plaintext storage.
- **ESP32 & Network:**
  - Do not copy `WiFiClientSecure.setInsecure()` into new production code without explicit justification; prefer certificate pinning/CA bundles when adding new TLS endpoints.
  - Validate and sanitize user inputs (note text, hex colors, Morse patterns, countdown dates, URLs) before sending to backend or rendering in the ESP32 HTML portal.
  - Do not expose ESP32 system-control actions (e.g., OTA, restart) without explicit user action or authorization checks.

---

## 6. Coding Conventions (Observed in Codebase)

### Kotlin (`android-app/`)
- Package structure under `com.deskflow.app.{data,domain,service,ui,util}`.
- `@Serializable` + `@SerialName` (`kotlinx.serialization`) for API DTOs; `ignoreUnknownKeys = true`, `coerceInputValues = true`.
- Coroutines (`Dispatchers.IO` / `viewModelScope`-free `rememberCoroutineScope`) + `StateFlow`/`MutableStateFlow` in `FocusRepository` and `SecurePreferences`.
- Wrap all UI text via `AppStrings` or Android string resources (`values/` & `values-vi/`).

### C# (`win/`)
- `.NET 8`, `<Nullable>enable</Nullable>`, `<ImplicitUsings>enable</ImplicitUsings>`, file-scoped namespaces (`namespace DeskFlow;`).
- `System.Text.Json` with `[JsonPropertyName(...)]` and `FlexibleStringConverter` for mixed PocketBase types.
- `async`/`await` with `.ConfigureAwait(false)` in `DeskFlowApiClient`; marshal UI updates onto `DispatcherQueue`.
- Isolate Win32 P/Invoke declarations with `[DllImport]` and fallback error handling; log unhandled exceptions to `%LOCALAPPDATA%\DeskFlow\crash.log`.

### Python (`linux/`)
- Python `>= 3.10`, `from __future__ import annotations`, full type annotations, `@dataclass` models in `models.py`.
- Naming: `PascalCase` classes, `snake_case` functions/methods, `UPPER_CASE` constants.
- Offload blocking `urllib.request` calls to background threads (`_run_bg`) and update GTK widgets only via `GLib.idle_add`.
- Log via `logging.getLogger("DeskFlow.Linux")` to `stderr` without secrets.

### Swift (`macos/`)
- Swift 5.9, `@MainActor final class` for `DeskFlowApiClient` and `FocusWindowLock`, `@Published` properties for SwiftUI state.
- `async`/`await` with `URLSession`, `CodingKeys` for snake_case JSON mapping, `tr(...)` in `Localization.swift` for VI/EN strings.
- Guard all AppKit window operations on `@MainActor`.

### Arduino C++ (`firmware-esp32/khkt/`)
- Header guards (`#ifndef ... #define ... #endif`), `.h`/`.cpp` separation for modular subsystems (`clock_styles`, `alarm_tune`, `i18n`).
- NVS persistence via `Preferences` (`"deskflow"` namespace) with short keys (`<= 15` chars).
- Use `DynamicJsonDocument` sized appropriately (do not overflow ESP32 heap); guard `tft` pointer checks; use `tr(vi, en)` for bilingual UI and `drawUtf8Text`/`vnFont` for Vietnamese glyphs.
- Keep `loop()` non-blocking (`millis()` timers); avoid `delay()` inside rendering or MQTT callbacks.

---

## 7. Testing

Run the suites relevant to your changes before concluding work:

| Platform | Command | Scope & Notes |
|---|---|---|
| **Linux** | `python3 -m unittest discover -s linux/tests -v` | Pure-logic + mock HTTP server contract tests (note: 1 test requires `aiohttp`). |
| **Linux GUI** | `./linux/bin/deskflow --self-test` | Instantiates GTK4 + Libadwaita window and cycles all 8 pages (requires display/Wayland/X11). |
| **Android** | `cd android-app && ./gradlew testDebugUnitTest assembleDebug` | JUnit + MockWebServer tests (`FocusRepositoryTest`, `MorseCodeTest`, `FocusLockLifecycleTest`, etc.) + Debug APK build. |
| **Windows** | `dotnet test win/Tests/DeskFlow.Tests.csproj -c Release` | Cross-platform `net8.0` xUnit tests (`FocusLockPolicy`, `MorseCodeConverter`, `ScheduledDarkModeEvaluator`, `DeskFlowApiClient` stubs). |
| **Windows Full Build** | `powershell -ExecutionPolicy Bypass -File win/scripts/build_windows.ps1` | Runs on Windows with .NET 8 SDK + WinUI 3 + Inno Setup 6. |
| **macOS** | `cd macos && swift test` (or `DeskFlow --run-tests` / `--self-test`) | MockURLProtocol API contract + logic tests; run `./macos/scripts/build_macos_dmg.sh` + `verify_macos_bundle.sh` on macOS. |
| **ESP32** | `arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs firmware-esp32/khkt` | Verifies compilation within `min_spiffs` partition limits. |

---

## 8. Documentation Rules

Update documentation in the same change whenever modifying:
- **Architecture, pins, dependencies, or constraints** -> update [`MEMORY.md`](MEMORY.md).
- **REST endpoints or MQTT topics** -> update [`shared/api-contracts/openapi.yaml`](shared/api-contracts/openapi.yaml) and [`shared/api-contracts/mqtt-contracts.json`](shared/api-contracts/mqtt-contracts.json).
- **Platform features or build steps** -> update the corresponding platform `README.md` and root `README.md`.
- **Design tokens, views, or clock styles** -> update [`shared/design-tokens/tokens.json`](shared/design-tokens/tokens.json).

---

## 9. Git Workflow

- Keep commits and diffs tightly scoped to the requested task; do not touch unrelated platforms or files.
- Never overwrite uncommitted user changes or untracked user files unless explicitly instructed.
- Never force-push, rewrite shared history, or commit build artifacts, `.env` files, or production signing keys.
- Only create commits or tags when explicitly asked by the user; use clear, descriptive commit messages.

---

## 10. Prohibited Behavior

Agents must **NEVER**:
1. **Invent endpoints, JSON fields, hardware sensors, or CLI flags** not verified in source code.
2. **Fabricate or extrapolate test/build results**—if a toolchain (`dotnet`, `swift`, `arduino-cli`, Android SDK) is unavailable, state that it was not run.
3. **Claim cross-platform parity** for features implemented on only one platform.
4. **Hardcode or log secrets, tokens, passwords, or private credentials.**
5. **Ship fake/stub implementations presented as complete features.**
6. **Delete existing features, comments, or tests** without explicit justification.
7. **Break Focus Mode unlock invariants** (never add a silent bypass around `/api/focus/challenge` + `/api/focus/verify`).
8. **Modify unrelated application files** during documentation, audit, or single-platform tasks.
