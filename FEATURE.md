# DeskFlow — 1,000-Feature Evolution Catalog (`DF-0001` – `DF-1000`)

A structured brainstorming and architectural catalog for the future evolution of **DeskFlow** across **Android**, **Windows**, **Linux**, **macOS**, **ESP32 Station**, **Backend**, and **Web**.

> **How to use this catalog:**
> - Search by ID (`DF-0001`..`DF-1000`), Category, Priority (`P1`–`P3`), Difficulty (`Easy`–`Very Hard`), or Platform.
> - Hardware/firmware proposals explicitly tag feasibility (`[Feasibility: ...]`) relative to the current ESP32-WROOM-32 + ST7789 + 24x WS2812B + Buzzer + 3-button + ADC hardware.
> - Dependencies reference existing capabilities or earlier `DF-XXXX` IDs without circular references.

## Catalog Statistics

<!-- STATS_START -->
- **Total Features:** `1,000` (`DF-0001` – `DF-1000` across `25` categories; 0 duplicates, 0 circular dependencies)
- **Priority Distribution:** `P1`: **224** (22.4%) · `P2`: **455** (45.5%) · `P3`: **321** (32.1%)
- **Difficulty Distribution:** `Easy`: **618** (61.8%) · `Medium`: **305** (30.5%) · `Hard`: **69** (6.9%) · `Very Hard`: **8** (0.8%)
- **Platform Applicability Mentions:** `Windows`: **557** · `Linux`: **555** · `macOS`: **555** · `Android`: **523** · `ESP32`: **413** · `Backend`: **377** · `Cross-platform`: **23** · `Web`: **17**
<!-- STATS_END -->

## Table of Contents & Category Index

| # | Category | ID Range | Count |
|---|---|---|---|
| 1 | [1. Focus & Anti-Bypass Enforcement](#1-focus--anti-bypass-enforcement) | `DF-0001` – `DF-0045` | 45 |
| 2 | [2. Pomodoro & Time Management](#2-pomodoro--time-management) | `DF-0046` – `DF-0085` | 40 |
| 3 | [3. Alarms, Math Challenges & Wake-Up](#3-alarms-math-challenges--wake-up) | `DF-0086` – `DF-0125` | 40 |
| 4 | [4. AI Study Assistant & Copilot](#4-ai-study-assistant--copilot) | `DF-0126` – `DF-0170` | 45 |
| 5 | [5. Automation & Rules Engine](#5-automation--rules-engine) | `DF-0171` – `DF-0215` | 45 |
| 6 | [6. Android Mobile App & System Integration](#6-android-mobile-app--system-integration) | `DF-0216` – `DF-0260` | 45 |
| 7 | [7. Windows WinUI 3 Desktop](#7-windows-winui-3-desktop) | `DF-0261` – `DF-0300` | 40 |
| 8 | [8. Linux GTK4 & Libadwaita Desktop](#8-linux-gtk4--libadwaita-desktop) | `DF-0301` – `DF-0340` | 40 |
| 9 | [9. macOS SwiftUI & Continuity](#9-macos-swiftui--continuity) | `DF-0341` – `DF-0380` | 40 |
| 10 | [10. ESP32 Station Firmware & Display Views](#10-esp32-station-firmware--display-views) | `DF-0381` – `DF-0430` | 50 |
| 11 | [11. Hardware Redesign, PCB & Expansion Modules](#11-hardware-redesign-pcb--expansion-modules) | `DF-0431` – `DF-0475` | 45 |
| 12 | [12. Smart Lighting & WS2812B LED Effects](#12-smart-lighting--ws2812b-led-effects) | `DF-0476` – `DF-0515` | 40 |
| 13 | [13. Audio, Buzzer, MIDI & Morse Studio](#13-audio-buzzer-midi--morse-studio) | `DF-0516` – `DF-0550` | 35 |
| 14 | [14. Notes, Flashcards & Knowledge Management](#14-notes-flashcards--knowledge-management) | `DF-0551` – `DF-0590` | 40 |
| 15 | [15. Timetable (TKB), Calendar & Exam Countdowns](#15-timetable-tkb-calendar--exam-countdowns) | `DF-0591` – `DF-0635` | 45 |
| 16 | [16. Spotify & Media Ecosystem](#16-spotify--media-ecosystem) | `DF-0636` – `DF-0670` | 35 |
| 17 | [17. PC Telemetry, Server Monitoring & Weather](#17-pc-telemetry-server-monitoring--weather) | `DF-0671` – `DF-0705` | 35 |
| 18 | [18. Device Management, Pairing & Multi-Device Sync](#18-device-management-pairing--multi-device-sync) | `DF-0706` – `DF-0745` | 40 |
| 19 | [19. Networking, MQTT, WebSockets & Offline Resilience](#19-networking-mqtt-websockets--offline-resilience) | `DF-0746` – `DF-0785` | 40 |
| 20 | [20. External Integrations & Webhooks](#20-external-integrations--webhooks) | `DF-0786` – `DF-0825` | 40 |
| 21 | [21. UI/UX, Design Tokens & Localization](#21-uiux-design-tokens--localization) | `DF-0826` – `DF-0865` | 40 |
| 22 | [22. Accessibility & Ergonomics](#22-accessibility--ergonomics) | `DF-0866` – `DF-0895` | 30 |
| 23 | [23. Security, Privacy & Token Protection](#23-security-privacy--token-protection) | `DF-0896` – `DF-0930` | 35 |
| 24 | [24. Reliability, Performance, Testing & Developer Tools](#24-reliability-performance-testing--developer-tools) | `DF-0931` – `DF-0965` | 35 |
| 25 | [25. Analytics, Gamification & Experimental Concepts](#25-analytics-gamification--experimental-concepts) | `DF-0966` – `DF-1000` | 35 |

---

## 1. Focus & Anti-Bypass Enforcement

### DF-0001 — Unified Focus Lock Suppression Window Across Desktop Clients

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Linux, macOS
- **Description:** Port Windows `FocusLockPolicy.ShouldApplyPolledState` suppression timestamps to Linux and macOS so in-flight status polls never re-lock a freshly solved challenge.
- **Dependencies:** Existing Windows `FocusLockPolicy`

### DF-0002 — Multi-Tier Strictness Profiles (Gentle, Standard, Strict, Lockdown)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users choose per-session strictness determining whether windows float always-on-top, block quitting, or allow emergency pause with penalty logging.
- **Dependencies:** Existing `/api/focus/enable`

### DF-0003 — Per-App Allowlist During Focus Mode

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow specified study apps (PDF readers, IDEs, Anki, browser docs) to remain usable while flagging or minimizing distracting foreground applications.
- **Dependencies:** DF-0002

### DF-0004 — URL & Domain Classification Parity on Desktop

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Backend
- **Description:** Expose `/api/focus/classify-url` integration (currently Android-only) in desktop clients and browser-companion handshakes to evaluate active study URLs.
- **Dependencies:** Existing `/api/focus/classify-url`

### DF-0005 — Progressive Challenge Escalation on Repeated Unlock Attempts

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Increase math challenge complexity and add a short cooldown delay after three consecutive wrong answers to deter brute-force quitting.
- **Dependencies:** Existing `/api/focus/challenge`, `/api/focus/verify`

### DF-0006 — Multi-Step Unlock Sequence (Math + Reason Typing)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Require solving the server math challenge plus typing a brief justification phrase when ending a Deep Work session early.
- **Dependencies:** Existing `/api/focus/verify`

### DF-0007 — Physical ESP32 Station Key-Hold Unlock Confirmation

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Require holding two physical buttons on the ESP32 station (`PREV`+`NEXT` for 5 seconds) as a second factor before an early Focus unlock succeeds. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 button handler

### DF-0008 — Accountability Buddy Unlock Approval

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Web
- **Description:** Optionally require a Discord buddy or parent approval code via backend webhook before an active Lockdown session can be aborted early.
- **Dependencies:** DF-0002

### DF-0009 — Focus Session Tamper & Force-Kill Audit Log

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Record unexpected client terminations, service kills, or clock rollbacks during active sessions and surface a tamper badge in Focus History.
- **Dependencies:** Existing `/api/focus/history`

### DF-0010 — Clock-Skew & NTP Tamper Detection

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Compare local monotonic timers against server UTC timestamps and ESP32 NTP time so changing the OS clock cannot expire a Focus session early.
- **Dependencies:** Existing `/api/focus/status`

### DF-0011 — Cross-Device Simultaneous Lock Propagation

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Trigger Focus lock across every paired phone and desktop within 2 seconds whenever any single device or Discord command starts a Focus session.
- **Dependencies:** Existing `/api/focus/status`

### DF-0012 — Whitelisted Break-Time Grace Window

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Automatically suspend always-on-top and overlay blocking during `BREAK` phases while preserving lock state so users can rest without unlocking.
- **Dependencies:** Existing `phase == "BREAK"` handling

### DF-0013 — Scheduled Automatic Focus Blocks (Routine Guard)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Auto-activate Focus Mode on recurring weekday evening study blocks (e.g., 19:30–21:30) with a 2-minute pre-lock countdown warning.
- **Dependencies:** Existing `/api/focus/enable`

### DF-0014 — Pre-Lock Countdown Banner & Grace Cancel

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Display a 10-second cancelable countdown toast before engaging full-screen or always-on-top lock so accidental clicks are reversible.
- **Dependencies:** DF-0013

### DF-0015 — Distraction App Usage Counter (No-Block Passive Mode)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Offer an observational Focus mode that logs time spent in distracting windows or apps without hard-locking the screen, producing a post-session distraction score.
- **Dependencies:** DF-0003

### DF-0016 — Focus Session Goal Checklist Attached to Lock Screen

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Pin 1–3 session micro-tasks directly onto the Focus lock overlay and ESP32 `focus` view so users check off deliverables before finishing.
- **Dependencies:** Existing Focus session `reason` field

### DF-0017 — Post-Session Reflection & Focus Quality Rating

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Prompt users to rate focus quality (1–5) and log blockers after a session ends, storing metrics alongside `/api/focus/history`.
- **Dependencies:** Existing `/api/focus/history`

### DF-0018 — Emergency SOS Call & Critical App Pass-Through on Android

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Ensure incoming phone calls, emergency dialer, and user-approved essential apps (e.g., Banking OTP, Maps) automatically suppress the `SYSTEM_ALERT_WINDOW` overlay.
- **Dependencies:** Existing `FocusNotificationService`

### DF-0019 — Android Focus Overlay Floating Mini-Pill Mode

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Provide a compact draggable floating timer pill option instead of full-screen blocking when using allowed study apps like PDF viewers or dictionaries.
- **Dependencies:** Existing `FocusNotificationService`, DF-0003

### DF-0020 — Windows Multi-Monitor Focus Dimming Backdrop

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Dim secondary monitors with a semi-transparent click-through or solid Focus curtain on Windows while keeping the primary study window crisp.
- **Dependencies:** Existing WinUI `MainWindow`

### DF-0021 — macOS Focus Mode Native System Focus Filter Sync

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** macOS
- **Description:** Integrate macOS `AppIntents` / `SetFocusFilterAction` or Shortcuts trigger to enable macOS Do Not Disturb automatically when DeskFlow Focus starts.
- **Dependencies:** Existing `FocusWindowLock`

### DF-0022 — Linux Idle & Screen-Lock Pause Detection

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Listen to `org.freedesktop.ScreenSaver` / `logind` D-Bus signals to detect AFK or screen lock during Focus and optionally pause or flag idle intervals.
- **Dependencies:** Existing `DeskFlowMainWindow`

### DF-0023 — Website Blocker Hosts/Local Proxy Companion

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Windows, Linux, macOS
- **Description:** Provide an optional privileged helper service that blocks configured distracting domains via local DNS/hosts rules during active Focus sessions and cleanly restores on unlock.
- **Dependencies:** DF-0002, DF-0004

### DF-0024 — Focus Challenge Type Variety (Vocabulary, Logic, Typing)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Extend `/api/focus/challenge` beyond arithmetic to offer flashcard translation, short-phrase typing, or logic pattern puzzles configurable per user.
- **Dependencies:** Existing `/api/focus/challenge`

### DF-0025 — Physical Desk Presence Focus Auto-Pause via ESP32

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Backend
- **Description:** Detect when the user steps away from the desk for over 3 minutes using an optional millimeter-wave/PIR module and alert or pause the timer. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0445

### DF-0026 — Focus Streak Protection Shield (Freeze Token)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Grant earned streak-freeze tokens that automatically preserve a user's daily Focus streak on illness, travel, or exam-break days.
- **Dependencies:** Existing Focus History

### DF-0027 — Silent Focus Mode (LED + Screen Only, Zero Audio)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Add a library/exam-hall preset that mutes ESP32 buzzer chimes and phone sounds while relying solely on visual LED pulses and notifications.
- **Dependencies:** Existing `buzzer_enabled` setting

### DF-0028 — Focus Session Sharing & Co-Study Room Code

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let friends join a synchronized shared Focus room where everyone's timer, phase, and completion status appear together on desktop and ESP32.
- **Dependencies:** Existing `/api/focus/status`

### DF-0029 — Context-Aware Focus Trigger on Timetable Class End

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Backend
- **Description:** Suggest or auto-start a 25-minute homework review session 15 minutes after the last scheduled TKB class ends.
- **Dependencies:** Existing `/api/app/control/timetable/today`

### DF-0030 — Offline Focus Session Queuing & Reconciliation

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Allow starting and enforcing a local Focus lock when the backend is unreachable, syncing completed duration and history once connectivity returns.
- **Dependencies:** Existing `FocusLockState` / `FocusLockPolicy`

### DF-0031 — Focus Breathing Warm-Up (60-Second Pre-Session)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Guide a 60-second box-breathing animation on screen and ESP32 NeoPixel ring before starting high-intensity Deep Work timers. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing Focus UI & ESP32 `updateLedEffects`

### DF-0032 — Hard-Lock Recovery Code Backup (Offline Escape Hatch)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Generate time-limited HMAC recovery codes during pairing so a user locked out without internet access can still safely exit Focus Mode.
- **Dependencies:** DF-0030

### DF-0033 — Focus Session Tagging by Subject (Math, Physics, Coding)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users pick or auto-suggest a TKB subject tag when starting Focus so time analytics break down hours per school/work subject.
- **Dependencies:** Existing `/api/focus/enable`, `/api/app/control/timetable/today`

### DF-0034 — Automatic Do-Not-Disturb & Notification Silencing on Android

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Optionally toggle Android Notification Policy Access (`NotificationManager.setInterruptionFilter`) during Focus `WORK` phases and restore on `BREAK` or unlock.
- **Dependencies:** Existing `FocusNotificationService`

### DF-0035 — Focus Window Compact HUD Mode (Desktop)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Collapse the locked desktop window into a sleek floating mini-HUD (320×110px) showing countdown, current task, and Unlock button instead of blocking workspace screen area.
- **Dependencies:** Existing `FocusWindowLock` / `MainWindow` / `DeskFlowMainWindow`

### DF-0036 — Keyboard Shortcut Guardrail Customization

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Let users configure which window-close/hide shortcuts (`Ctrl+Q`, `Alt+F4`, `Cmd+W`, `Cmd+H`) are intercepted during Strict Focus Mode.
- **Dependencies:** Existing macOS `FocusWindowLock`, Linux `app.quit`

### DF-0037 — Focus Session Overtime Mode (Flow State Extension)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** When a timer hits `00:00`, allow an optional gentle count-up "Flow Overtime" state instead of an abrupt chime so deep concentration isn't shattered.
- **Dependencies:** Existing `/api/focus/status`

### DF-0038 — Focus History Export (CSV / JSON / Markdown Report)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Export Focus session logs with subject tags, completion ratios, and timestamps for study journals or Notion/Obsidian imports.
- **Dependencies:** Existing `/api/focus/history`, DF-0033

### DF-0039 — Anti-Procrastination "5-Minute Rule" Quick Start

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Offer a frictionless 5-minute starter Focus button on all widgets, Quick Tiles, MenuBarExtra, and ESP32 that offers to extend to 25 minutes upon completion.
- **Dependencies:** Existing `/api/focus/enable`

### DF-0040 — Desktop Process Watchdog Self-Heal (Optional Strict Policy)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows, Linux, macOS
- **Description:** Pair an opt-in lightweight user-session helper daemon that restarts the Focus HUD if terminated mid-session without solving the unlock challenge.
- **Dependencies:** DF-0002, DF-0035

### DF-0041 — Focus Session Auto-Dim & Monochrome Grayscale Trigger

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Trigger OS color-filter grayscale or night-light mode during Deep Work sessions to reduce visual stimulation on desktop monitors.
- **Dependencies:** DF-0002

### DF-0042 — Exam Cram Mode (Multi-Block Guided Sprint)

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Chain 3–4 subject-tagged Focus blocks with mandatory hydration/stretch breaks leading up to a pinned Exam Countdown date.
- **Dependencies:** DF-0033, Existing Countdowns

### DF-0043 — Focus Challenge Anti-Calculator OCR / Photo-Math Deterrent

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Render arithmetic unlock challenges with subtle visual distortion or word-problem phrasing so automated solver overlays cannot trivially parse them.
- **Dependencies:** Existing `/api/focus/challenge`

### DF-0044 — Post-Unlock Cooldown Lockout Prevention

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add a 2-minute optional cooldown before another Focus session can be started by automation rules right after manual unlock.
- **Dependencies:** Existing `/api/focus/verify`

### DF-0045 — ESP32 Station "Deep Focus" Blank-Timer Privacy Screen

- **Category:** Focus & Anti-Bypass Enforcement
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Add a toggleable minimal ESP32 `focus` view mode that hides ticking seconds and displays only a calm "DEEP FOCUS" indicator and progress bar to prevent clock-watching. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 `drawFocusView`

---

## 2. Pomodoro & Time Management

### DF-0046 — Custom Pomodoro Work/Short-Break/Long-Break Presets

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users save multiple Pomodoro templates (25/5, 50/10, 90/20, 45/15) with configurable long-break intervals after every N cycles.
- **Dependencies:** Existing `/api/focus/enable`

### DF-0047 — Cross-Platform Live Pomodoro Timer Controls (Pause/Resume/Skip Phase)

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Add synchronized Pause, Resume, +5 Minutes, and Skip Break controls across desktop, mobile, and ESP32 physical buttons.
- **Dependencies:** Existing `/api/focus/status`

### DF-0048 — Desktop Interactive Pomodoro Widget & Mini-Timer

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Display a live circular Pomodoro progress ring and quick duration picker on the Dashboard/Tools tab across Windows, Linux, and macOS (parity with Android).
- **Dependencies:** Existing `/api/focus/status`

### DF-0049 — Time-Blocking Daily Planner Grid

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Provide a visual hourly timeline merging Google Calendar events, TKB classes, and planned Pomodoro blocks into a unified daily schedule.
- **Dependencies:** Existing Calendar & TKB APIs

### DF-0050 — Pomodoro Cycle Ring Visualization on ESP32 24-LED Ring

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Map the 24 NeoPixels directly to remaining Pomodoro progress (24 lit LEDs depleting clockwise to 0, pulsing green on break). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 `strip` + `focusRemainingSeconds`

### DF-0051 — End-of-Break Gentle Escalating Chime

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Play a soft 2-note chime 30 seconds before a Pomodoro break ends, followed by the full start chime when work resumes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 buzzer & `melody.h`

### DF-0052 — Hydration & Eye-Rest (20-20-20) Micro-Reminders

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Surface configurable 20-20-20 eye-rest and water intake reminders synchronized across desktop toasts and ESP32 popup overlays (upgrading hardcoded 45m stub in `v24_views.h`). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `v24_views.h` `lastWaterRemindMs`

### DF-0053 — Task Time Estimation vs. Actual Pomodoro Tracking

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Attach an estimated Pomodoro count (e.g., 4×25m) to each sticky/to-do task and compare estimated vs. actual completed cycles.
- **Dependencies:** Existing Notes/Tasks, DF-0046

### DF-0054 — Dynamic Break Length Scaling Based on Focus Duration

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Automatically compute proportional break durations (e.g., 20% of earned uninterrupted focus time) for variable-length Flowmodoro sessions.
- **Dependencies:** DF-0037

### DF-0055 — Native Desktop System Notifications for Timer Transitions

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Send native OS notifications (`AppNotificationManager` on Windows, `Gio.Notification` on Linux, `UNUserNotificationCenter` on macOS) when Focus/Break phases transition.
- **Dependencies:** None

### DF-0056 — ESP32 Standalone Offline Pomodoro Timer Menu

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Allow starting and adjusting a local Pomodoro timer directly on the ESP32 using `PREV`/`NEXT`/`PLAY` even when Wi-Fi or MQTT is offline. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 `drawFocusView`

### DF-0057 — Multi-Lap Stopwatch Sync Between ESP32 and Apps

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Sync lap splits from the ESP32 `stopwatch` view (`v24_views.h`) to mobile/desktop apps for timed mock-exam problem tracking. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawStopwatchView`

### DF-0058 — Mock Exam Timed Countdown Presets (45m / 60m / 90m / 120m)

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Add dedicated exam-simulation timers with milestone audio/LED alerts at 50% elapsed, 15 minutes remaining, and 5 minutes remaining.
- **Dependencies:** Existing `/api/app/control/timer/start`

### DF-0059 — Daily Focus Hour Goal & Progress Ring

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Let users set a daily study/work target (e.g., 4 hours) and render live completion percentage across all dashboards and the ESP32 main view.
- **Dependencies:** Existing `/api/focus/history`

### DF-0060 — Weekly Focus Budget by Day of Week

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Set lighter daily targets on heavy TKB school days and higher targets on weekends so streak preservation reflects real schedules.
- **Dependencies:** DF-0059, Existing TKB

### DF-0061 — Desktop Global Hotkey to Start/Pause Quick Timer

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Register a configurable global keyboard shortcut (e.g., `Ctrl+Alt+F`) to start or check a 25-minute Focus sprint from any application.
- **Dependencies:** None

### DF-0062 — Auto-Start Next Pomodoro Phase Option

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Provide independent toggles for "Auto-start breaks" and "Auto-start next work block" per Pomodoro preset.
- **Dependencies:** DF-0046

### DF-0063 — Posture & Stretch Break Prompts Between Cycles

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Show a quick 60-second stretch exercise card on desktop/mobile/ESP32 during Pomodoro breaks to prevent desk fatigue.
- **Dependencies:** Existing `BREAK` phase

### DF-0064 — Kanban To-Do Board with Active Timer Binding

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Upgrade sticky notes into a lightweight `To-Do / Doing / Done` board where dragging a card to `Doing` can launch a linked Pomodoro session.
- **Dependencies:** Existing `/api/app/control/notes`, DF-0053

### DF-0065 — Subtask Breakdown & Sequential Queue Execution

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow chaining ordered subtasks inside one Focus session so completing a subtask automatically advances the active ESP32 sticky prompt.
- **Dependencies:** DF-0016, DF-0064

### DF-0066 — Timezone-Aware Travel & Clock Synchronization

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Replace the hardcoded `25200` (UTC+7) `configTime` offset in `khkt.ino` with a backend-synced IANA/offset timezone setting. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` NTP setup

### DF-0067 — Quick Timer Presets on Android Quick Settings & Widgets

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Expand `DeskFlowFocusTileService` and `DeskFlowWidgetProvider` to offer 15m, 25m, and 50m Focus launch options and live remaining time.
- **Dependencies:** Existing `DeskFlowQuickTiles.kt`, `DeskFlowWidgetProvider.kt`

### DF-0068 — macOS MenuBarExtra Live Countdown Tick & Custom Durations

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Show live `MM:SS` remaining time directly in the macOS menu bar icon text (`menuBarLiveLabel`) and add 15m/25m/50m quick-start menu items.
- **Dependencies:** Existing `DeskFlowApp.swift` `MenuBarExtra`

### DF-0069 — Windows Taskbar Progress Ring / Jump List Actions

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Display Pomodoro completion progress on the Windows taskbar icon (`ITaskbarList3`) and expose Jump List shortcuts for 25m Focus and TKB.
- **Dependencies:** Existing WinUI `MainWindow`

### DF-0070 — Linux System Tray / AppIndicator Live Countdown

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Add an optional StatusNotifierItem / Ayatana AppIndicator tray menu showing live timer status, LED toggle, and quick Focus launch on GNOME/KDE.
- **Dependencies:** Existing `DeskFlowApplication`

### DF-0071 — Natural Language Timer Command Bar

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Parse quick input like `"45m Physics homework"` or `"1h30 Mock test"` directly into a tagged Focus timer via command palette (`Ctrl+K` / `Cmd+K`).
- **Dependencies:** DF-0033

### DF-0072 — Session Interruption Reason Tagging

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Log standardized interruption tags (phone call, family, fatigue, technical) when pausing or canceling a Pomodoro to identify peak distraction causes.
- **Dependencies:** DF-0017

### DF-0073 — Smart Break Activity Suggestions

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Suggest randomized non-screen break ideas (drink water, look outside, play 1 round of ESP32 Reaction Tester) when entering `BREAK`.
- **Dependencies:** Existing `arcade_games.h`

### DF-0074 — Interval Training / Flash-Sprint Timer Mode

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Support rapid 10m work / 2m rest sprints for vocabulary drilling or quick flashcards with buzzer ticks on each transition.
- **Dependencies:** DF-0046

### DF-0075 — End-of-Day Wind-Down Summary Prompt

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Trigger an evening summary notification at a user-set hour showing total Focus time, completed tasks, and tomorrow's TKB uniform/subjects.
- **Dependencies:** Existing TKB, Focus History

### DF-0076 — Idle-Aware Timer Auto-Start Reminder

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Detect when the user opens a study IDE or document during scheduled study hours without an active Focus timer and show a non-intrusive "Start 25m Focus?" toast.
- **Dependencies:** DF-0055

### DF-0077 — Calendar Event to Focus Block One-Click Conversion

- **Category:** Pomodoro & Time Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add a "Start Focus for this event" action on upcoming Google Calendar events that automatically sets duration and session label from the event.
- **Dependencies:** Existing `/api/app/calendar/status`

### DF-0078 — Dual-Clock World Time View for Study Abroad / Remote Teams

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Display a secondary configurable timezone alongside local time on the ESP32 clock/main views and desktop dashboards. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `clock_styles.cpp`

### DF-0079 — Study Session Carryover Buffer

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Automatically roll uncompleted daily Pomodoro task goals into tomorrow's morning priority queue with a visual carryover badge.
- **Dependencies:** DF-0064

### DF-0080 — Pomodoro Audio Tick / Metronome Option on ESP32

- **Category:** Pomodoro & Time Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Offer an optional ultra-short 5ms soft buzzer tick or subtle single-LED heartbeat pulse every second/minute during Focus sprints. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` buzzer & LED

### DF-0081 — Shared Desktop & Mobile Focus Queue Sync

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Sync an ordered list of upcoming Pomodoro blocks across all paired clients so starting on PC and continuing on phone keeps the queue intact.
- **Dependencies:** DF-0065

### DF-0082 — Weekend vs. Weekday Focus Profile Auto-Switch

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Apply separate default Pomodoro durations, strictness levels, and reminder schedules automatically on weekends or holidays.
- **Dependencies:** DF-0002, DF-0046

### DF-0083 — Visual Timeline Progress Bar in Desktop Headers

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Render a slim 3px accent-colored progress bar beneath the desktop window header bar whenever a Focus or Pomodoro session is running.
- **Dependencies:** Existing `/api/focus/status`

### DF-0084 — Time-to-Deadline Daily Pacing Calculator

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Combine pinned Exam Countdowns with remaining estimated study hours to compute the required daily Focus hours per subject.
- **Dependencies:** Existing Countdowns, DF-0053

### DF-0085 — Holiday & Exam-Week Calendar Mode

- **Category:** Pomodoro & Time Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Bring Android's `/api/app/control/calendar/holiday` toggle to Windows, Linux, and macOS so TKB alerts and morning alarms adapt during school breaks.
- **Dependencies:** Existing `/api/app/control/calendar/holiday`

---

## 3. Alarms, Math Challenges & Wake-Up

### DF-0086 — Cross-Platform Persistent Alarm Management Parity

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Unify alarm creation, editing (`PUT`), enable/disable toggle, repeat weekdays, and active alarm solving across Windows, Linux, macOS, and Android.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0087 — Active Alarm Full-Screen Dismiss & Solve UI on Desktop

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Bring Android's `/api/app/control/alarm/active` and `/solve` modal directly to desktop clients so users can solve ringing ESP32 alarms from their keyboard.
- **Dependencies:** Existing `/api/app/control/alarm/active`, `/solve`

### DF-0088 — Progressive Sunrise Wake-Up LED Ramp Before Alarm

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Smoothly ramp the 24 WS2812B LEDs from dim deep-red (2000K) to bright daylight (5500K) over 10–15 minutes prior to alarm time. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 `sync_alarms`, NeoPixel ring

### DF-0089 — Custom Alarm Ringtone Selection (Built-in & MIDI Library)

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Allow assigning any saved melody from `/api/app/control/melody/library` or `alarm_tune.cpp` per alarm instead of a single fixed alert motif. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `alarm_tune.cpp`, `melody.h`

### DF-0090 — QR-Code Bathroom/Kitchen Wake-Up Mission Activation

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Backend, ESP32
- **Description:** Wire `DeviceSyncV24Helper.verifyAlarmQrMission` into an active alarm dismissal flow requiring scanning a printed QR placed away from the bed.
- **Dependencies:** Existing `DeviceSyncV24Helper.kt`, ZXing scanner

### DF-0091 — Configurable Shake-to-Dismiss Sensitivity & Shake Count

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Backend
- **Description:** Allow customizing the acceleration threshold (`1.85g` currently hardcoded in `ShakeAlarmDismissCard`) and required shake count (10–50) per alarm.
- **Dependencies:** Existing `ShakeAlarmDismissCard`

### DF-0092 — Anti-Oversleep Wake-Up Re-Check Parity on Desktop

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Backend
- **Description:** Surface `/api/app/control/alarm/confirm-awake` prompts on Windows, Linux, and macOS when the backend triggers `math_alarm_wakeup_check`.
- **Dependencies:** Existing `/api/app/control/alarm/confirm-awake`

### DF-0093 — Offline Alarm Scheduling & NVS Fallback on ESP32

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Persist synced alarm schedules in ESP32 NVS (`Preferences`) and evaluate them against NTP/RTC time locally so alarms still ring if MQTT/backend disconnects overnight. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` NVS + `getLocalTime`

### DF-0094 — Snooze Limit & Shrinking Snooze Duration

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Allow a configurable maximum number of snoozes (0–3) that halve in length each time (10m -> 5m -> 2m) before forcing a math challenge.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0095 — Smart Wake-Up Alarm Tied to First TKB Class / Calendar Event

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Automatically adjust tomorrow's alarm to `N` minutes before the first TKB lesson or morning Google Calendar event (skipping days with no morning class).
- **Dependencies:** Existing TKB & Calendar APIs

### DF-0096 — Multi-Difficulty Math Alarm Modes (Easy, Medium, Nightmare)

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Let each alarm specify challenge difficulty—from simple 2-digit sums to multi-step algebra or 3 consecutive problems.
- **Dependencies:** Existing `/api/app/control/alarm/solve`

### DF-0097 — ESP32 Standalone Math Answer Input via 3 Physical Buttons

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Allow solving a multiple-choice or digit-scrolled math alarm directly on the ESP32 using `PREV`/`NEXT`/`PLAY` when the phone isn't nearby. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` `math_alarm` view

### DF-0098 — Gradual Buzzer Duty-Cycle Volume Ramp

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Use ESP32 `ledcWrite` PWM duty-cycle stepping in `alarm_tune.cpp` so alarms start gentle for 10 seconds before reaching full volume. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `alarm_tune.cpp`

### DF-0099 — Memory Pattern Simon-Says Alarm Mission

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Android
- **Description:** Flash a 5-step color/button sequence on the ESP32 ST7789 + NeoPixel ring (`PREV`/`PLAY`/`NEXT`) that the user must repeat to silence the alarm. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 LEDs & 3 buttons

### DF-0100 — Barcode / Toothpaste Scan Wake-Up Mission

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Let users register any household EAN/UPC barcode (e.g., toothpaste or coffee jar) using the existing ZXing dependency as a wake-up alarm mission.
- **Dependencies:** Existing `zxing-android-embedded`

### DF-0101 — Step-Counter Walking Wake-Up Verification

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Use `Sensor.TYPE_STEP_COUNTER` on Android to require walking 30 steps before the morning alarm shuts off completely.
- **Dependencies:** Existing Android sensor infrastructure

### DF-0102 — Typing Accuracy Tongue-Twister Alarm Challenge

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Offer an optional wake-up challenge where users must type a randomly chosen Vietnamese or English motivational sentence without copy-paste.
- **Dependencies:** Existing `/api/app/control/alarm/solve`

### DF-0103 — Alarm Pre-Ring Local Weather & Outfit Brief

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Display today's morning temperature, rain probability, and TKB uniform right inside the dismissed-alarm summary card and ESP32 view.
- **Dependencies:** Existing `/api/app/control/briefing`, TKB, Weather

### DF-0104 — Multiple Active Alarm Profiles (School Days, Exam Week, Break)

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Group persistent alarms into switchable profiles so toggling "Exam Week" swaps wake-up times in one tap.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0105 — Nap Timer Presets (20m Power Nap / 90m Full Cycle)

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Add one-tap 20-minute power-nap and 90-minute REM-cycle timers that dim the LED ring immediately and trigger the gentle alarm tune upon completion.
- **Dependencies:** Existing `/api/app/control/timer/start`

### DF-0106 — Alarm Sync Conflict & Missed-Alarm Recovery Alert

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, ESP32, Backend
- **Description:** Notify the phone immediately if an ESP32 station misses an alarm ping due to power loss or Wi-Fi drop, falling back to a local Android alarm ring.
- **Dependencies:** Existing `deskflow/device_watchdog`, `NotificationHelper`

### DF-0107 — Spoken Morning Briefing (Android Text-to-Speech)

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Read out `/api/app/control/briefing` (weather, first TKB class, uniform, calendar events) via Android `TextToSpeech` in Vietnamese or English after alarm dismissal.
- **Dependencies:** Existing `/api/app/control/briefing`

### DF-0108 — Alarm Silence Failsafe Auto-Timeout Cap

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Add a configurable maximum ring duration (e.g., 10 minutes) on ESP32 so an unattended station at home does not buzz indefinitely until battery drain. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` `isAlarmActive`

### DF-0109 — Backup Phone Ringtone Escalation if ESP32 Stays Unsolved

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Backend
- **Description:** Trigger a high-priority full-volume alarm notification on paired Android devices if an ESP32 alarm remains unsolved after 90 seconds.
- **Dependencies:** Existing `NotificationHelper`, `DeskFlowApp` alert poller

### DF-0110 — Ambient Nightstand Clock Dimming Mode for Bedtime Alarms

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Switch the ST7789 clock face to ultra-low-contrast warm amber text on pure black (`0x0000`) during scheduled sleep hours (`darkModeStart`–`darkModeEnd`). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateThemePalette()`, `clock_styles.cpp`

### DF-0111 — Weekend Alarm Auto-Skip When Holiday Flag Is Active

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Allow marking individual school-day alarms as "Skip on Holiday" so toggling holiday mode silences them without manual toggling.
- **Dependencies:** DF-0085

### DF-0112 — Alarm Preview & Buzzer Volume/Tone Test Button

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Add a 3-second alarm motif preview button in the Alarm editor to verify ESP32 buzzer audibility and LED strobe before bedtime.
- **Dependencies:** Existing `/api/app/control/alarm/buzz`, `alarm_tune.cpp`

### DF-0113 — Morse-Encoded Wake-Up Word Challenge

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Have the ESP32 buzzer play a 3-letter Morse word (e.g., `SUN`, `CAT`) that the user decodes and types to dismiss the alarm. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MorseCodeConverter`, `khkt.ino` Morse player

### DF-0114 — Desktop Emergency Stop & Snooze Keyboard Shortcut

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Let desktop clients bind a shortcut or notification action to trigger `/api/app/control/alarm/confirm-awake` or open the math solve modal immediately.
- **Dependencies:** DF-0087

### DF-0115 — Multi-Person Household Quiet-Hours Alarm Routing

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, ESP32
- **Description:** Route morning alarms only to phone vibration/headset and ESP32 LED strobe (buzzer muted) during configured quiet hours.
- **Dependencies:** Existing `buzzer_enabled` setting

### DF-0116 — Photo-Verification "Out of Bed" Light Sensor Check

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Require ambient room brightness (via Android camera or `Sensor.TYPE_LIGHT` reading > threshold) for 5 seconds to confirm lights are on after waking.
- **Dependencies:** Existing Android camera permissions

### DF-0117 — Alarm History & Wake-Up Latency Analytics

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Track alarm trigger time vs. solve/confirm-awake time to chart sleep-consistency and snooze habits over 30 days.
- **Dependencies:** Existing `/api/app/control/alarm/solve`

### DF-0118 — Recurring Bi-Weekly / Custom-Interval Alarms

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Extend `repeat_days` beyond weekly Mon–Sun bitmasks to support odd/even weeks or every-N-days reminder alarms.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0119 — Alarm Auto-Labeling from Google Calendar Morning Events

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Display the first morning Google Calendar event title right inside the ringing alarm banner and ESP32 alarm screen.
- **Dependencies:** Existing Google Calendar sync

### DF-0120 — One-Off Date-Specific Alarm Scheduling

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow scheduling an alarm for a specific future calendar date (e.g., exam morning) that auto-disables after ringing once.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0121 — ESP32 Wake-Up Check Visual Countdown Bar

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Render a shrinking countdown progress bar and pulsing cyan/amber border on `drawWakeupCheckView` so the 45-second anti-oversleep window is unmistakably clear. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawWakeupCheckView`

### DF-0122 — Quick Alarm Delay (+10m / +30m) Before Ringing

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add a "Skip once" or "Delay 30m today" toggle for upcoming alarms without permanently editing the recurring weekday schedule.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0123 — Sleep Target Bedtime Wind-Down Reminder

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Calculate ideal bedtime (e.g., 7.5 hours before earliest enabled alarm) and dim the ESP32 LED ring to warm amber 30 minutes prior.
- **Dependencies:** Existing `/api/app/control/alarms`

### DF-0124 — Desktop Audio Fallback Alarm via Local Speakers

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Optionally play an alarm sound through the desktop OS audio output when `math_alarm_trigger` fires and the desktop app is running.
- **Dependencies:** DF-0087

### DF-0125 — Alarm Challenge Question Localization Sync (VI/EN)

- **Category:** Alarms, Math Challenges & Wake-Up
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Ensure backend-generated alarm prompts (`math_q`) and challenge hints follow the user's selected `language` (`vi` or `en`) across every surface.
- **Dependencies:** Existing `station_language`

---

## 4. AI Study Assistant & Copilot

### DF-0126 — Cross-Platform AI Study Copilot Chat Parity

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Bring Android's `/api/app/ai/chat` AI Study Copilot interface to Windows, Linux, and macOS desktop sidebars/dialogs with Markdown rendering.
- **Dependencies:** Existing `/api/app/ai/chat`

### DF-0127 — Context-Aware AI Copilot Injected with Today's TKB & Countdowns

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Automatically pass today's TKB classes, upcoming Google Calendar events, and pinned Exam Countdowns as context to `/api/app/ai/chat` for relevant planning advice.
- **Dependencies:** Existing `/api/app/ai/chat`, TKB, Calendar, Countdowns

### DF-0128 — AI Auto-Generated Study Plan from Exam Countdown

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Generate a day-by-day revision schedule and Pomodoro block breakdown for any pinned Exam Countdown and optionally write blocks to Google Calendar.
- **Dependencies:** Existing Countdowns, `/api/app/calendar/events`

### DF-0129 — AI-Generated Flashcards from Sticky Notes or Study Topic

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Convert a user's sticky note or topic prompt into Q&A flashcards synced to apps and playable on the ESP32 OLED screen.
- **Dependencies:** DF-0551

### DF-0130 — AI TKB-to-Calendar Sync Parity on Desktop

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Expose Android's `/api/app/calendar/ai-sync-tkb` action on Windows, Linux, and macOS so desktop users can sync parsed school timetables into Google Calendar.
- **Dependencies:** Existing `/api/app/calendar/ai-sync-tkb`

### DF-0131 — AI Quick-Add Natural Language Calendar Event Parity

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Expose Android's `/api/app/calendar/quick-add` natural-language event creation box inside the desktop Google Calendar views.
- **Dependencies:** Existing `/api/app/calendar/quick-add`

### DF-0132 — AI Timetable Photo / PDF / Excel Parser

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users upload a timetable screenshot, PDF, or `.xlsx` file (extending Android's `/timetable/upload-excel`) and extract structured morning/afternoon lessons and uniforms.
- **Dependencies:** Existing `/api/app/control/timetable/upload-excel`

### DF-0133 — AI Morning Briefing Personalization & Focus Recommendation

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Enhance `/api/app/control/briefing` with a concise AI-suggested top-3 priorities list and recommended Pomodoro block count based on today's schedule and weather.
- **Dependencies:** Existing `/api/app/control/briefing`

### DF-0134 — AI Sticky Note Summarizer & Action Extractor

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Summarize long pasted lecture notes into a crisp 80-character ESP32-friendly sticky note or extract actionable checklist items.
- **Dependencies:** Existing `/api/app/control/notes`

### DF-0135 — AI Custom Quote Topic Library & Subject Personas

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Expand `/api/app/control/quote/generate` with saved prompt presets (Exam Grit, Calm Coding, Feynman Technique, Stoic Focus) and auto-rotation.
- **Dependencies:** Existing `/api/app/control/quote/generate`

### DF-0136 — AI Weekly Focus Retro & Productivity Coaching

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Analyze 7-day `/api/focus/history` logs, unlock failures, and peak productive hours to produce an actionable weekly study coaching digest.
- **Dependencies:** Existing `/api/focus/history`

### DF-0137 — AI Homework & Formula Explainer (Step-by-Step Hint Mode)

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add a Socratic "Hint first, solution on request" tutor mode in AI Copilot for Math, Physics, and Chemistry problems matching the ESP32 Quick Formulas subjects.
- **Dependencies:** Existing `/api/app/ai/chat`

### DF-0138 — AI Custom ESP32 Formula Deck Generator

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Generate concise subject formula cards via AI and push up to 16 custom cards over MQTT to replace or extend the hardcoded 8 formulas in `extra_views.h`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `extra_views.h` `drawFormulasView`

### DF-0139 — Natural Language Automation Rule Builder

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Translate plain-English/Vietnamese requests (e.g., `"Turn LED warm amber and start 45m Focus every weekday at 8pm"`) into structured DeskFlow automation rules.
- **Dependencies:** DF-0171

### DF-0140 — Local Privacy-Preserving LLM Mode (Ollama / llama.cpp Bridge)

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows, Linux, macOS
- **Description:** Allow desktop clients to route AI Study Copilot, note summarization, and flashcard generation to a local `http://127.0.0.1:11434` Ollama endpoint without cloud data egress.
- **Dependencies:** DF-0126

### DF-0141 — On-Device Android Nano / Local Summarizer Fallback

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android
- **Description:** Support on-device summarization/flashcard review using Android AICore/MediaPipe when offline so study tools remain functional in airplane mode.
- **Dependencies:** DF-0129

### DF-0142 — AI Adaptive Pomodoro Duration Recommender

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Recommend optimal Focus/Break lengths (e.g., 35/7 vs. 50/10) based on historical early-abort rates per time of day and subject tag.
- **Dependencies:** DF-0033, DF-0136

### DF-0143 — AI Distraction URL Smart Rule Reviewer

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Use `/api/focus/classify-url` with user feedback ("Actually study-related") to refine domain allowlists for coding tutorials, docs, and YouTube lectures.
- **Dependencies:** Existing `/api/focus/classify-url`, DF-0004

### DF-0144 — AI Vocabulary Word-of-the-Hour Generator for ESP32

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Push IELTS/TOEIC or specialized technical vocabulary words with IPA and short Vietnamese meanings to an ESP32 vocab card rotating every 15 minutes. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0386

### DF-0145 — AI Quiz-Me Lockout Verification (Study Check)

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Optionally replace arithmetic unlock challenges with a 1-question AI quiz generated from the user's pinned study note or active subject tag.
- **Dependencies:** DF-0024, DF-0129

### DF-0146 — AI Pomodoro Session Goal Auto-Formatter

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Turn vague goals like `"study math"` into concrete 25-minute micro-milestones (`"Complete 5 quadratic practice problems"`).
- **Dependencies:** DF-0016

### DF-0147 — AI Smart MIDI Melody Composer from Mood Prompt

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend, ESP32
- **Description:** Generate simple monophonic 16–32 note sequences (`[freq, durMs]` pairs) from a mood prompt (e.g., `"cheerful 8-bit victory jingle"`) playable directly on the ESP32 buzzer. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` `melody_play` `notes[]` handler

### DF-0148 — AI-Suggested Break & Burnout Guard Alert

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Detect 3+ consecutive hours of intense Focus late at night and proactively suggest wrapping up or switching to a gentle review session.
- **Dependencies:** Existing `/api/focus/history`

### DF-0149 — AI Note Tagging & Automatic Folder Clustering

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Auto-tag sticky notes (`#Math`, `#Deadline`, `#Idea`, `#Formula`) and group related notes cleanly across desktop and mobile lists.
- **Dependencies:** Existing `/api/app/control/notes`

### DF-0150 — AI Exam Readiness Gap Analysis

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Compare upcoming exam countdown dates against logged Focus hours per subject tag to highlight under-studied subjects.
- **Dependencies:** DF-0033, DF-0084

### DF-0151 — AI Audio Pronunciation & Reading Assistant for Notes

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Let users highlight English vocabulary or study summaries in DeskFlow and hear natural TTS pronunciation and phonetic breakdown.
- **Dependencies:** DF-0107

### DF-0152 — AI Copilot Prompt Templates Drawer

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Provide one-tap prompt chips (`"Quiz me 5 questions"`, `"Explain simply"`, `"Plan tonight's study"`, `"Summarize pinned note"`) inside Copilot chat.
- **Dependencies:** DF-0126

### DF-0153 — AI Copilot Persistent Conversation History & Search

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Save AI Study Copilot threads synced across devices with full-text search and ability to pin any AI reply straight to ESP32 Sticky Notes.
- **Dependencies:** DF-0126, Existing Notes API

### DF-0154 — AI Weather-Aware Commute & Outfit Advice

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Combine `/api/app/control/weather/forecast` rain probability and TKB `dp_sang`/`dp_chieu` uniform rules into a clear morning alert ("Bring raincoat + PE uniform").
- **Dependencies:** Existing Weather & TKB APIs

### DF-0155 — AI Smart Notification Digest (Batch Non-Urgent Alerts)

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Group low-priority server/GitHub/calendar notifications accumulated during a Focus session into a single AI-summarized card upon break start.
- **Dependencies:** Existing `/api/app/control/notifications`

### DF-0156 — AI Morse Message Generator for Fun Coding Challenges

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Generate themed short phrases or riddles converted automatically to Morse code for listening practice on the ESP32 buzzer.
- **Dependencies:** Existing Morse Studio

### DF-0157 — AI Calendar Conflict Detector & Reschedule Proposer

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Flag overlapping Google Calendar events and TKB classes and suggest open afternoon/evening slots for displaced study tasks.
- **Dependencies:** Existing Calendar & TKB APIs

### DF-0158 — AI Custom LED Color Mood Matcher

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Suggest a WS2812B two-color gradient + animation speed matching a user's activity description (e.g., `"Rainy lo-fi coding at midnight"`).
- **Dependencies:** Existing `lamp/color`, `lamp/effect`

### DF-0159 — AI Anki / CSV Flashcard Deck Importer & Cleaner

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Import `.csv` or `.apkg` text exports, normalize formatting for mobile/ESP32 display limits, and auto-generate concise hint variants.
- **Dependencies:** DF-0129

### DF-0160 — AI Voice-to-Note & Voice Command Transcription

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, macOS, Windows, Linux
- **Description:** Dictate quick study reminders or timer commands via device microphone and auto-clean filler words before saving to Sticky Notes or Calendar.
- **Dependencies:** DF-0071, Existing Notes API

### DF-0161 — AI Copilot Code Snippet Formatter & Concept Card

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Format code explanations in Copilot responses with syntax-highlighted blocks and a one-click "Copy to clipboard" button.
- **Dependencies:** DF-0126

### DF-0162 — AI Study Buddy Persona Selector

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow switching Copilot tone between Encouraging Mentor, Strict Coach, Concise Reference, and Vietnamese High-School Tutor.
- **Dependencies:** DF-0126

### DF-0163 — AI Spotify Study Playlist Mood Recommendation

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Recommend instrumental/lo-fi/classical playlists tailored to the active subject tag and time of day (using user's Spotify history stats).
- **Dependencies:** Existing `/api/app/spotify/stats`, DF-0033

### DF-0164 — AI OCR Textbook/Whiteboard Note Capture

- **Category:** AI Study Assistant & Copilot
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, Backend
- **Description:** Snap a photo of a whiteboard or textbook formula, extract text/LaTeX, and save a structured summary note or pin key takeaway to the ESP32.
- **Dependencies:** Existing Android camera, Notes API

### DF-0165 — AI Telemetry Anomaly Explanation

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Explain sustained high CPU/RAM/temperature spikes on the paired PC or VPS alongside actionable process/service cleanup hints.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0166 — AI Daily Habit Score & Consistency Commentary

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Provide a concise 1-sentence encouraging observation on Dashboard (e.g., `"Your 8 PM sessions had 95% completion this week"`).
- **Dependencies:** Existing Focus History

### DF-0167 — AI Smart Snooze Prevention (Context Rebuttal)

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Backend
- **Description:** Show a personalized reminder of today's earliest deadline or TKB class right above the alarm math box to motivate getting up immediately.
- **Dependencies:** Existing Alarms, Countdowns, TKB

### DF-0168 — AI Automated Changelog & Release Note Summarizer

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Summarize GitHub release notes in the client's selected language (`vi`/`en`) when prompting the user about a new DeskFlow update.
- **Dependencies:** Existing `updater.py` / `CheckForUpdatesAsync`

### DF-0169 — AI Multi-Language Study Term Glossary

- **Category:** AI Study Assistant & Copilot
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Translate bilingual Vietnamese–English STEM terminology inside Copilot and Notes for bilingual/international-program students.
- **Dependencies:** DF-0126

### DF-0170 — AI Privacy Filter (Auto-Redact PII Before Cloud Calls)

- **Category:** AI Study Assistant & Copilot
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Strip emails, phone numbers, tokens, and calendar attendee details locally before sending context snippets to external AI endpoints.
- **Dependencies:** DF-0127

---

## 5. Automation & Rules Engine

### DF-0171 — Visual Trigger-Condition-Action Rule Builder

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users create IF-THEN automation rules combining DeskFlow triggers (Focus state, time, TKB, weather, PC telemetry, ESP32 button) and device actions.
- **Dependencies:** Existing control & status APIs

### DF-0172 — Focus Start Scene Automation (LED + Display + Spotify + DND)

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Trigger a coordinated scene on Focus start: switch ESP32 view to `focus`, set NeoPixel color to calm cyan/amber at 40%, mute buzzer, and resume study playlist.
- **Dependencies:** DF-0171

### DF-0173 — Focus End / Break Scene Automation

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Automatically switch ESP32 LEDs to emerald green breathing, switch OLED to `main` or `lyrics`, and play a celebration jingle on Focus completion.
- **Dependencies:** DF-0172

### DF-0174 — Rain Alert Automatic Hardware Notification

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Flash the ESP32 LED ring blue twice and show a rain ticker (`notif_ticker`) 30 minutes before predicted rain (`rain_prob >= 70%`) when a TKB/Calendar departure nears.
- **Dependencies:** Existing Weather Forecast, `notif_ticker`

### DF-0175 — Low Laptop/Phone Battery Hardware Alert

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android, ESP32, Backend
- **Description:** Pulse the ESP32 LED ring orange and post a station ticker warning whenever paired laptop or phone battery drops below 15% and is not charging.
- **Dependencies:** Existing `/api/app/control/telemetry`, `DeviceSyncV24Helper`

### DF-0176 — High PC CPU/Temp Thermal Warning Automation

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, ESP32, Backend
- **Description:** Switch ESP32 view to `stats` or flash a red warning pulse if paired workstation CPU stays >95% or temperature exceeds threshold for 60 seconds.
- **Dependencies:** Existing `/api/app/control/telemetry`

### DF-0177 — Scheduled Nighttime LED Auto-Off & Morning Auto-On

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Automatically turn off the 24-LED WS2812B ring at bedtime (e.g., 23:30) and restore warm desk lighting at wake-up time without disabling the ST7789 clock. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `darkModeStart`/`darkModeEnd`

### DF-0178 — Google Calendar Meeting-Soon Desk Indicator

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Switch ESP32 to `calendar` view, pulse LEDs purple, and push a desktop toast 10 minutes before an upcoming Google Calendar event starts.
- **Dependencies:** Existing `/api/app/calendar/status`

### DF-0179 — ESP32 Physical Button Custom Macro Mapping

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Allow remapping `deskflow/button_action` (`press_play`, `press_next`, `press_prev`, `hold_play`) in app settings to custom actions like toggling LED, starting 25m Focus, or skipping Spotify.
- **Dependencies:** Existing `sendButtonAction` in `khkt.ino`

### DF-0180 — Double-Press Button Gesture Support on ESP32

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Detect double-click on `BTN_PLAY`, `BTN_NEXT`, and `BTN_PREV` in `handleHardwareButtons()` to unlock 3 extra hardware shortcut triggers without adding buttons. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleHardwareButtons`

### DF-0181 — Chord Button Combo Shortcuts (`PREV+NEXT`, `PLAY+NEXT`)

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add simultaneous button holds (e.g., `PREV+NEXT` 2s = Child Lock / Button Lock; `PLAY+PREV` = Toggle Mute Buzzer) on the 3-button panel. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleHardwareButtons`

### DF-0182 — Auto-Switch ESP32 View on Spotify Play/Pause

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Automatically switch the ESP32 display to `lyrics` or `vinyl` when Spotify starts playing during idle mode, and return to `main` after 30s of pause.
- **Dependencies:** Existing Spotify status, `switch_view`

### DF-0183 — Auto-Switch ESP32 View on TKB Class Start

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Switch the ESP32 station to `tkb` for 5 minutes right before a scheduled class or dismissal time so live lesson progress is visible at a glance.
- **Dependencies:** Existing TKB `live_label` / `live_subject`

### DF-0184 — Desktop App Launch on OS Startup (Auto-Start Toggle)

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Provide a Settings toggle to register/unregister auto-launch on login (Windows Registry/Startup folder, Linux `~/.config/autostart/*.desktop`, macOS `SMAppService`).
- **Dependencies:** None

### DF-0185 — Idle-Timeout ESP32 Screensaver Switch

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Automatically transition the ESP32 to `clock`, `matrix`, or `analog` view after `N` minutes of no MQTT updates or button presses, waking on any event. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `clock`, `matrix`, `analog` views

### DF-0186 — PC Active-App Driven LED & View Switching

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Backend, ESP32
- **Description:** Detect foreground desktop application category (e.g., VS Code/IDE, Browser, Game, Video Call) and automatically switch DeskFlow LED scenes or mute buzzers during calls.
- **Dependencies:** DF-0171

### DF-0187 — Video Call / Microphone-In-Use Auto-Mute Station Buzzer

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Backend, ESP32
- **Description:** Detect active microphone/camera usage or Zoom/Meet/Discord call window on desktop and temporarily silence ESP32 buzzer alerts and flash LED gently instead.
- **Dependencies:** Existing `buzzer_enabled`, `notif_ticker`

### DF-0188 — GitHub CI Failure Red Desk Alert

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Flash the ESP32 LED ring red (`webhook_flash`) and switch briefly to `github` view whenever a watched GitHub Actions workflow fails.
- **Dependencies:** Existing `github_stats`, `webhook_flash`

### DF-0189 — Multi-Step Chained Workflow Macros ("Study Session Setup")

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users define reusable named macros combining 3–5 sequential actions (delay, LED preset, OLED view, Spotify play, Focus enable) runnable from one button.
- **Dependencies:** DF-0171

### DF-0190 — Android Geofence Automation (Arrive Home / Arrive School)

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android, Backend, ESP32
- **Description:** Trigger arrival/departure scenes based on home Wi-Fi SSID detection (low-power, no GPS required) to turn on the desk lamp when arriving home at night.
- **Dependencies:** DF-0171

### DF-0191 — Android NFC Desk Tap Tag Trigger

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Backend, ESP32
- **Description:** Program an adhesive NFC tag on the desk so tapping an Android phone instantly starts a 25m/50m Focus session and switches on the ESP32 LED ring.
- **Dependencies:** Existing `/api/focus/enable`, `/api/app/control/led`

### DF-0192 — Automatic Sticky Note Expiration & Unpin Rule

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Allow setting a TTL ("Pin for 2 hours" or "Until end of day") on pinned sticky notes so temporary reminders automatically unpin from the ESP32.
- **Dependencies:** Existing `/api/app/control/notes/unpin`

### DF-0193 — Scheduled Theme Transition Webhook / Sync

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Synchronize Scheduled Dark Mode start/end transitions from one master device preference to all paired clients and the ESP32 station automatically.
- **Dependencies:** Existing `ScheduledDarkModeEvaluator`, `/api/app/control/settings`

### DF-0194 — Exam-Day Countdown Threshold Triggers

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Automatically highlight Exam Countdowns in amber (`<= 7 days`) or red (`<= 2 days`) and send a morning escalation alert as an exam approaches.
- **Dependencies:** Existing Countdowns API

### DF-0195 — PC Shutdown / Sleep Detection Auto-Off Lamp

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Backend, ESP32
- **Description:** Send a graceful "workstation sleeping/shutting down" telemetry event on OS sleep/shutdown hooks so the ESP32 turns off the LED ring after 1 minute if idle.
- **Dependencies:** Existing `/api/app/control/telemetry`

### DF-0196 — Sunrise / Sunset Solar-Calculated Lamp & Theme Schedule

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Compute daily local sunrise/sunset times from the user's configured weather city and auto-adjust Scheduled Dark Mode and warm LED Kelvin accordingly.
- **Dependencies:** Existing Weather city setting

### DF-0197 — Automation Rule Dry-Run & Execution Log Viewer

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Show a timestamped audit trail of every automation rule firing, condition evaluation, and dispatched command with a "Test Rule Now" button.
- **Dependencies:** DF-0171

### DF-0198 — Rate-Limit & Infinite-Loop Guard in Rules Engine

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend
- **Description:** Enforce per-rule cooldowns and cycle detection in the backend automation engine so noisy telemetry spikes cannot spam MQTT commands to the ESP32.
- **Dependencies:** DF-0171

### DF-0199 — Shareable JSON Automation Scene Export & Import

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Export and import DeskFlow automation rules and LED scenes as portable JSON snippets for backup or sharing with classmates.
- **Dependencies:** DF-0171

### DF-0200 — Conditional Automation Suppression During Active Focus

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Suppress non-critical view switches, melody plays, and social webhook flashes on the ESP32 while a Strict Focus session is running.
- **Dependencies:** DF-0002, DF-0171

### DF-0201 — Automatic ESP32 Battery Saver Threshold Mode

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Automatically lower WS2812B max brightness to 25% and disable heavy animations (`matrix`, `vinyl`) when `calculateBatteryPct()` drops below 20% on battery power. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `readBatteryVoltage()` in `khkt.ino`

### DF-0202 — Weather-Triggered Morning Alarm Advance (+15m on Rain)

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Optionally shift morning school alarms 15 minutes earlier automatically when morning rain probability exceeds 65% to allow extra commute time.
- **Dependencies:** Existing Alarms & Weather Forecast

### DF-0203 — Pomodoro Streak Milestone Celebration Sequence

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Trigger a rainbow LED comet animation and short celebratory MIDI fanfare when the user hits 7-, 30-, or 100-day Focus streaks.
- **Dependencies:** Existing `ledEffect`, `melody_play`

### DF-0204 — Periodic Server Health Watchdog Recovery Alert

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Send an instant alert to paired clients if the ESP32 `deskflow/device_watchdog` reports offline for more than 5 minutes during expected active hours.
- **Dependencies:** Existing `deskflow/device_watchdog`

### DF-0205 — Auto-Clear Completed Countdowns After 24 Hours

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Archive expired Exam Countdowns automatically 24 hours after `target_date` passes and unpin them from the ESP32 display.
- **Dependencies:** Existing Countdowns API

### DF-0206 — One-Tap "Exam Mode" Global Preset

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Apply an ecosystem-wide "Exam Mode" preset that sets Strict Focus, enables holiday/exam alarms, switches ESP32 to `countdown`, and mutes non-study alerts.
- **Dependencies:** DF-0002, DF-0104, DF-0171

### DF-0207 — Desktop Lock-Screen / Sleep Auto-Pause Focus Policy

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Offer a configurable policy on desktop lock/suspend events: keep Focus running (for away-from-PC paper study) or auto-pause until desktop unlock.
- **Dependencies:** DF-0022, DF-0195

### DF-0208 — Scheduled Weekly Backup Snapshot Export

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Automatically export `/api/app/control/backup` JSON snapshots weekly into user-selected local storage or cloud-synced folders.
- **Dependencies:** Existing `/api/app/control/backup`

### DF-0209 — Time-of-Day Automatic Clock Style Switching

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Automatically switch the ESP32 watch face from `digital_classic` by day to `digital_minimal` or `analog` at night.
- **Dependencies:** Existing `/api/app/control/clock-style`

### DF-0210 — Spotify Track Mood to LED Palette Sync

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32, Android
- **Description:** Sample dominant colors from the current Spotify album artwork (`cover_url`) or track audio valence to theme the ESP32 24-LED gradient smoothly.
- **Dependencies:** Existing `/api/app/control/lamp/ambient`, Spotify status

### DF-0211 — Automated TKB Morning Reminder Before First Period

- **Category:** Automation & Rules Engine
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Push a notification and ESP32 ticker 45 minutes before the first morning/afternoon TKB class listing required subjects and uniform (`dp_sang`/`dp_chieu`).
- **Dependencies:** Existing `/api/app/control/timetable/today`

### DF-0212 — Study Group Shared Timer Webhook Broadcast

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend
- **Description:** Emit Discord/Slack webhook updates automatically when a Focus session starts or completes in a shared study channel.
- **Dependencies:** DF-0028

### DF-0213 — Quiet Classroom Mode Based on TKB Schedule

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Backend
- **Description:** Automatically set Android ringer/notification volume to vibrate during active TKB class hours and restore normal volume at dismissal (`dismissal_time`).
- **Dependencies:** Existing TKB `live_label` / `dismissal_time`

### DF-0214 — Automated Morse Beacon for Hourly Time Chime

- **Category:** Automation & Rules Engine
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Optionally pulse a brief single cyan LED blink or subtle hourly chime on the top of each hour during daytime study hours. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 NTP time + LED/buzzer

### DF-0215 — Conditional Retry & Escalation in Automation Actions

- **Category:** Automation & Rules Engine
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend
- **Description:** Retry failed MQTT/webhook automation actions with exponential backoff and surface a diagnostic toast if the ESP32 failed to ACK within 5 seconds.
- **Dependencies:** DF-0171

---

## 6. Android Mobile App & System Integration

### DF-0216 — Wire `DeviceSyncV24Helper` Phone Battery Background Worker

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Backend, ESP32
- **Description:** Schedule a WorkManager / foreground-service hook calling `DeviceSyncV24Helper.syncPhoneBattery` (with Bearer auth) so the ESP32 `phoneBattPct` indicator displays real phone battery live.
- **Dependencies:** Existing `DeviceSyncV24Helper.kt`, `khkt.ino` `phoneBattPct`

### DF-0217 — Wire Incoming Call Caller-ID Forwarding to ESP32

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Backend, ESP32
- **Description:** Add opt-in `PhoneStateListener` / `TelephonyCallback` integration calling `DeviceSyncV24Helper.notifyIncomingCall` so incoming calls flash on the ESP32 (`v24_views.h`) while Focus Mode silences the phone.
- **Dependencies:** Existing `DeviceSyncV24Helper.kt`, `drawIncomingCallOverlay`

### DF-0218 — Live Data-Backed Android Card Widgets (Weather, Todo, Spotify, Countdown, Station)

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Upgrade the 5 static card widgets in `DeskFlowExtraWidgets.kt` to fetch live API snapshots via `WorkManager` and support 1-tap toggle buttons like `DeskFlowWidgetProvider`.
- **Dependencies:** Existing `DeskFlowExtraWidgets.kt`, `DeskFlowWidgetProvider.kt`

### DF-0219 — Jetpack Glance Rewrite for Android Home Widgets

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Migrate XML `RemoteViews` layouts (`widget_deskflow*.xml`) to Jetpack Glance Compose widgets with Material You dynamic theming and responsive resizing.
- **Dependencies:** DF-0218

### DF-0220 — Android Proper Jetpack ViewModel & SavedStateHandle Layer

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Introduce lifecycle-aware `ViewModel`s per feature screen instead of calling `FocusRepository` directly from Composables so configuration changes and process death preserve UI state cleanly.
- **Dependencies:** Existing `FocusRepository.kt`

### DF-0221 — Android WorkManager Background Periodic Sync

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Replace the unbounded `while (isActive)` delay loop in `DeskFlowApp.startPhoneAlertPolling()` with battery-friendly `WorkManager` / FCM push fallback when idle.
- **Dependencies:** Existing `DeskFlowApp.kt`

### DF-0222 — Firebase Cloud Messaging (FCM) / UnifiedPush Real-Time Alerts

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Android, Backend
- **Description:** Support push delivery for urgent math alarms, wakeup checks, and Focus unlocks instead of 12-second HTTP polling in `DeskFlowApp`.
- **Dependencies:** Existing `NotificationHelper.kt`

### DF-0223 — Android App Shortcuts (Long-Press Launcher Icon)

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add static and dynamic launcher shortcuts (`ShortcutManagerCompat`) for "Start 25m Focus", "Toggle Desk LED", "Quick Note", and "Today's TKB".
- **Dependencies:** Existing `MainActivity.kt`

### DF-0224 — Android Share-Sheet Receiver ("Send to DeskFlow Note / Morse")

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Register an `ACTION_SEND` (`text/plain`) intent filter on Android so text shared from browsers or PDFs can be saved as an ESP32 Sticky Note or played as Morse.
- **Dependencies:** Existing Notes & Morse screens

### DF-0225 — Interactive Notification Action Buttons (Confirm Awake / Extend 5m / Unpin)

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add `BroadcastReceiver` action buttons on `NotificationHelper` and `FocusNotificationService` notifications to confirm awake, toggle LED, or jump straight to the math challenge.
- **Dependencies:** Existing `NotificationHelper.kt`, `FocusNotificationService.kt`

### DF-0226 — Android Live Updates / Rich Chronometer Focus Notification

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Upgrade `FocusNotificationService.buildPersistentNotification()` to display a live ticking chronometer (`setUsesChronometer(true)` + countdown) and progress bar.
- **Dependencies:** Existing `FocusNotificationService.kt`

### DF-0227 — Production Release Keystore & Play Integrity / Signing Config

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Separate release signing in `android-app/app/build.gradle.kts` from `debug.keystore`, enable R8 minification (`isMinifyEnabled = true`), and remove `.debug` suffix for production builds.
- **Dependencies:** Existing `android-app/app/build.gradle.kts`

### DF-0228 — Android `sync_version.py` Verification & In-App Update Prompt

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add a GitHub Releases version check inside Android Settings (matching macOS/Linux/Win) with a direct APK release link and changelog dialog.
- **Dependencies:** Existing `SettingsScreen.kt`

### DF-0229 — Android Biometric Lock for Unpairing & Settings Tamper Protection

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Optionally guard `Unpair`, `API URL` changes, and strictness relaxation behind Android `BiometricPrompt` / device PIN.
- **Dependencies:** Existing `SettingsScreen.kt`

### DF-0230 — Android Split-Screen & Foldable Adaptive Navigation Rail

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Switch `WaterdropNavigationBar` automatically to a Material 3 `NavigationRail` on tablets, foldables, and landscape split-screen windows.
- **Dependencies:** Existing `WaterdropNavigationBar.kt`, `DeskFlowUnifiedScreen.kt`

### DF-0231 — Android Wear OS Companion Tile & Focus Remote

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android
- **Description:** Build a lightweight Wear OS companion tile/app to view live Focus timer, buzz/toggle the ESP32 lamp, and tap "I'm Awake" from the wrist.
- **Dependencies:** Existing Android repository layer

### DF-0232 — Android Live ESP32 Screenshot Image Viewer & Gallery

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Backend
- **Description:** Render the captured 240×320 RGB565 screenshot returned after `/api/app/control/screenshot/capture` directly inside Android `ControlScreen` with a "Save PNG" button.
- **Dependencies:** Existing `captureStationScreenshot()`, ESP32 `captureAndUploadScreenshot()`

### DF-0233 — Android Material 3 Predictive Back Gesture Support

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Enable Android 14+ predictive back animations across `NavHost` and sub-categories in `ControlScreen` while intercepting back exits during active Focus notice flows.
- **Dependencies:** Existing `MainActivity.kt`

### DF-0234 — Android App-Usage Stats Focus Report (`UsageStatsManager`)

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** With opt-in `PACKAGE_USAGE_STATS` permission, measure screen-on distraction app minutes during passive Focus sessions to enrich Focus Analytics.
- **Dependencies:** DF-0015

### DF-0235 — Android Offline Room Database Cache for Notes, TKB & Calendar

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Replace volatile in-memory lists (`localNotes`, `localCountdowns`) in `FocusRepository` with Room persistence so TKB, notes, and calendar load instantaneously offline.
- **Dependencies:** Existing `FocusRepository.kt`

### DF-0236 — Android Quick Settings Tile Live State Sync

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Query `/api/app/control/status` and `/api/focus/status` inside `DeskFlowLampTileService.onStartListening()` and `DeskFlowFocusTileService` so tiles show true active/inactive states and remaining minutes.
- **Dependencies:** Existing `DeskFlowQuickTiles.kt`

### DF-0237 — Android `AlarmClockInfo` / Exact Alarm Integration for Backup Ring

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Use `AlarmManager.setAlarmClock` for critical wake-up alarms so Android Doze mode never delays backup phone alerts.
- **Dependencies:** DF-0109

### DF-0238 — Android Custom Haptic Feedback Patterns for Controls & Morse

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Use `VibrationEffect` waveforms to let users feel Morse code dots/dashes directly via phone haptics alongside ESP32 buzzer playback.
- **Dependencies:** Existing `MorseConverterScreen.kt`

### DF-0239 — Android Ambient Light / Camera Color Picker for WS2812B LED

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Point the phone camera at a wall, poster, or desk item to sample its hex color and apply it directly to the ESP32 NeoPixel ring.
- **Dependencies:** Existing `setLampColor`

### DF-0240 — Android Backup & Restore File Picker (SAF JSON Export/Import)

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Wire `/api/app/control/backup` and `/api/app/control/restore` to Android's Storage Access Framework (`CreateDocument` / `OpenDocument`) for `.json` file backups.
- **Dependencies:** Existing `exportBackup()`, `restoreBackup()`

### DF-0241 — Android Excel Timetable File Picker Validation & Preview

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add MIME filtering (`.xlsx`, `.xls`, `.csv`), file-size guard, and parsed TKB preview confirmation before committing `/api/app/control/timetable/upload-excel`.
- **Dependencies:** Existing `uploadTimetableExcel()`

### DF-0242 — Android Battery Optimization Exemption Guided Card

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Check `PowerManager.isIgnoringBatteryOptimizations()` in Settings & Focus onboarding (using the already-declared `REQUEST_IGNORE_BATTERY_OPTIMIZATIONS` permission) to keep background services alive on OEM ROMs.
- **Dependencies:** Existing `AndroidManifest.xml` permission

### DF-0243 — Android Dynamic Color & AMOLED Pure Black Theme Toggle

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add a pure `#000000` AMOLED Dark surface toggle alongside the warm `#17130B` token theme and Material You dynamic colors in `Theme.kt`.
- **Dependencies:** Existing `Theme.kt`

### DF-0244 — Android Lock Screen Media-Style Focus Progress Notification

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Ensure Focus timer notification uses `VISIBILITY_PUBLIC` with high-contrast remaining time and current task visible without unlocking the phone.
- **Dependencies:** Existing `FocusNotificationService.kt`

### DF-0245 — Android Local Wi-Fi Direct Control of ESP32 Portal (`http://<lan-ip>`)

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, ESP32
- **Description:** Allow Android to discover/connect directly to the ESP32's local HTTP server (`/api/status`, `/api/led`, `/api/action`) over LAN or SoftAP (`192.168.4.1`) when internet is down.
- **Dependencies:** Existing `khkt.ino` WebServer endpoints

### DF-0246 — Android QR Scanner Flashlight Toggle & Gallery QR Import

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Allow toggling the torch during ZXing camera scan and decoding a pairing QR code from a saved screenshot via gallery picker (`ZXing` `BinaryBitmap`).
- **Dependencies:** Existing `PairingScreen.kt`, `zxing-android-embedded`

### DF-0247 — Android Deep Link Handling (`deskflow://pair`, `deskflow://focus`, `deskflow://tkb`)

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Register `deskflow://` deep-link intent filters in `AndroidManifest.xml` so QR codes, notifications, and external shortcuts open specific screens or pre-fill pairing codes.
- **Dependencies:** Existing `MainActivity.kt`, `NavRoutes.kt`

### DF-0248 — Android Tasker / MacroDroid Intent Broadcast Integration

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Expose documented exported/permission-gated broadcast actions or App Actions for third-party Android automation apps to trigger Focus or LED scenes.
- **Dependencies:** DF-0247

### DF-0249 — Android Audio Focus / Media Ducking During Morse & Melody Previews

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Request transient `AudioFocus` when previewing Morse tones or mini-piano notes locally on the phone so background music ducks cleanly.
- **Dependencies:** Existing `MorseConverterScreen.kt`, `SavedMelodyAndMiniPianoCard`

### DF-0250 — Android Pull-to-Refresh Consistency Across All 10 Screens

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Standardize Material 3 `PullToRefreshBox` behavior across Home, Focus, Control, Spotify, Timetable, Calendar, and Dashboard screens.
- **Dependencies:** Existing Compose screens

### DF-0251 — Android Interactive Mini-Piano Polyphonic Touch & MIDI Export

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Enhance `SavedMelodyAndMiniPianoCard` with real-time Android `AudioTrack` sine/square tone preview as keys are tapped and export recorded notes as `.mid` files.
- **Dependencies:** Existing `SavedMelodyAndMiniPianoCard`

### DF-0252 — Android Google Calendar Notification Reminder Sync

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Schedule local Android notifications 15 minutes before synced Google Calendar events even if the backend notification poller is temporarily unreachable.
- **Dependencies:** Existing `CalendarScreen.kt`, `NotificationHelper.kt`

### DF-0253 — Android Home Screen Edge-to-Edge Window Insets Polish

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Ensure `enableEdgeToEdge()` and `imePadding()` / `navigationBarsPadding()` are uniformly applied across dialogs (`ChallengeDialog`, `AiCopilotDialog`) on Android 15.
- **Dependencies:** Existing `MainActivity.kt`

### DF-0254 — Android Multi-Account / Multi-Station Profile Switcher

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android
- **Description:** Store multiple encrypted pairing profiles in `SecurePreferences` so a user can switch between a home desk station and a dorm/office station.
- **Dependencies:** Existing `SecurePreferences.kt`

### DF-0255 — Android Diagnostic Log Viewer & One-Tap Bug Report Bundle

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Let users inspect sanitized HTTP latencies, notification poll status, and `ActivityStore` history in Settings and export a redacted diagnostic bundle.
- **Dependencies:** Existing `ActivityStore.kt`, `SettingsScreen.kt`

### DF-0256 — Android Auto-Reconnect & NetworkCallback Instant Refresh

- **Category:** Android Mobile App & System Integration
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Register `ConnectivityManager.NetworkCallback` in `DeskFlowApp` to immediately refresh Focus and Station status when switching between Wi-Fi and cellular data.
- **Dependencies:** Existing `DeskFlowApp.kt`

### DF-0257 — Android Custom Focus Background White-Noise Player

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Embed looping offline rain, brown noise, and café ambient audio tracks inside `FocusNotificationService` as an alternative when Spotify isn't available.
- **Dependencies:** Existing `FocusNotificationService.kt`

### DF-0258 — Android Lock-Screen Widget / Always-On Display Companion Notice

- **Category:** Android Mobile App & System Integration
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Provide a lock-screen-compatible widget layout (`WIDGET_CATEGORY_KEYGUARD` / Android 15+) showing next TKB lesson and active Focus countdown.
- **Dependencies:** Existing `DeskFlowWidgetProvider.kt`

### DF-0259 — Android Tablet Side-by-Side Control + ESP32 Preview Pane

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Render a persistent two-pane layout on wide Android screens (`>= 600dp`) keeping `OledSimulatorView` and quick LED controls docked beside sub-menus.
- **Dependencies:** Existing `ControlScreen.kt`, `OledSimulatorView`

### DF-0260 — Android App-Language Per-App Locale System Integration

- **Category:** Android Mobile App & System Integration
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Wire Android 13+ `AppCompatDelegate` / `LocaleManager` per-app language preferences in OS Settings directly to `SecurePreferences.languageFlow`.
- **Dependencies:** Existing `MainActivity.kt`, `SecurePreferences.kt`

---

## 7. Windows WinUI 3 Desktop

### DF-0261 — Windows System Tray Icon (`NotifyIcon`) & Minimize-to-Tray

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Add a native Windows system tray icon with right-click quick actions (Start 25m Focus, Toggle LED, Switch OLED View, Open Window, Quit when unlocked).
- **Dependencies:** Existing `MainWindow.xaml.cs`

### DF-0262 — Native Windows Toast Notifications (`AppNotificationManager`)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Replace silent `InfoBar` updates during minimized state with Windows App SDK `AppNotificationManager` toast alerts (Focus end, Math alarm, Rain alert, Calendar 15m).
- **Dependencies:** Existing `Microsoft.WindowsAppSDK`

### DF-0263 — DPAPI Token Encryption for Windows `settings.json`

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Encrypt `DeviceToken` using `System.Security.Cryptography.ProtectedData` (`DataProtectionScope.CurrentUser`) instead of storing plaintext tokens in `%LOCALAPPDATA%\DeskFlow\settings.json`.
- **Dependencies:** Existing `WindowsAppSettings` in `ApiModels.cs`

### DF-0264 — Fix & Wire Windows Auto-Update Checker (`CheckForUpdatesAsync`)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Read the real assembly version (`2.4.11`) instead of hardcoded `"2.4.0"` in `DeskFlowApiClient.CheckForUpdatesAsync()` and wire an update banner + download button into Settings.
- **Dependencies:** Existing `CheckForUpdatesAsync()` in `DeskFlowApiClient.cs`

### DF-0265 — Windows Web-Parity Catch-Up (AI Copilot, Morning Briefing, OTA, Arcade, Boot Logo)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Windows
- **Description:** Port Android's `DeskFlowWebParityExtras` capabilities (AI Copilot chat, Morning Briefing card, OTA trigger/status, Boot Logo editor, Arcade launcher, Backup/Restore) to WinUI 3 panels.
- **Dependencies:** Existing backend endpoints

### DF-0266 — Windows Full WS2812B LED Effects, Speed, Gradient & Kelvin Parity

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Add the 8 LED animation effects, effect speed slider, secondary gradient color picker, ambient sync, and BPM sync controls to Windows Station Control.
- **Dependencies:** Existing `/api/app/control/lamp/effect`, `/ambient`, `/bpm-sync`

### DF-0267 — Windows MIDI Melody Library & Mini-Piano Studio

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Add `.mid` file upload (`FileOpenPicker`), preset jukebox, and saved melody library management matching Android `MidiJukeboxCard` on Windows.
- **Dependencies:** Existing `/api/app/control/melody/*`

### DF-0268 — Windows GPU & CPU Temperature Telemetry (`LibreHardwareMonitor` / WMI)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Populate real `temp` and `gpu` fields in `DeskFlowApiClient.ReportTelemetryAsync()` using WMI/PDH GPU engine counters and thermal zone probes instead of omitting them.
- **Dependencies:** Existing `GetLocalTelemetryAsync()`

### DF-0269 — Windows Adaptive 1s–5s Telemetry Polling & Backoff

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Make the 1-second `DispatcherQueueTimer` in `MainWindow.xaml.cs` pause/slow to 5s when minimized or offline to cut idle CPU/network overhead.
- **Dependencies:** Existing `telTimer` in `MainWindow.xaml.cs`

### DF-0270 — Windows App SDK 1.6+ Upgrade for Native `OverlappedPresenter.IsClosable`

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Upgrade `Microsoft.WindowsAppSDK` from `1.5` to `1.6+` so Focus Lock can disable the titlebar Close (`X`) button directly alongside `AppWindow.Closing` cancellation.
- **Dependencies:** Existing `DeskFlow.csproj`, `MainWindow.xaml.cs`

### DF-0271 — Windows 11 Widget Board Provider (`IWidgetProvider`)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows
- **Description:** Expose an Adaptive Cards DeskFlow widget in the Windows 11 Widgets Board showing Focus countdown, TKB next class, and ESP32 LED toggle.
- **Dependencies:** Existing WinUI 3 app

### DF-0272 — Windows Start-with-Windows & Silent Background Launch (`--minimized`)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Support a `--minimized` startup flag and `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` registry toggle so DeskFlow launches silently to the system tray at login.
- **Dependencies:** DF-0261

### DF-0273 — Windows Inno Setup Installer Auto-Version Sync Fix

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Update `scripts/sync_version.py` to also sync fallback versions in `win/packaging/DeskFlowInstaller.iss` (`1.0.9`) and `win/scripts/build_windows.ps1` (`1.0.0`).
- **Dependencies:** Existing `sync_version.py`, `DeskFlowInstaller.iss`

### DF-0274 — Windows Fluent `TeachingTip` Onboarding Walkthrough

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add a lightweight first-run `TeachingTip` tour highlighting QR pairing, Station preview, Focus lock, and Settings on Windows 11.
- **Dependencies:** Existing `MainWindow.xaml`

### DF-0275 — Windows Keyboard Navigation & AccessKeys (`Alt` Shortcuts)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add WinUI `AccessKey` and `KeyboardAccelerator` bindings (`Ctrl+1..8` for tabs, `Ctrl+R` refresh, `F5` sync) across `MainWindow.xaml`.
- **Dependencies:** Existing `MainWindow.xaml`

### DF-0276 — Windows Local Spotify / System Media Session Integration (`SMTC`)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Read Windows `GlobalSystemMediaTransportControlsSessionManager` (`SMTC`) as a fallback media source when Spotify API is disconnected, showing local YouTube/browser media info.
- **Dependencies:** Existing Spotify panel in `MainWindow.xaml.cs`

### DF-0277 — Windows ARM64 CI Build & Release Artifact Publishing

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add a `win-arm64` publish + zip/installer matrix job to `.github/workflows/release.yml` (using the already-configured `ARM64` platform in `DeskFlow.csproj`).
- **Dependencies:** Existing `.github/workflows/release.yml`, `DeskFlow.csproj`

### DF-0278 — Windows MSIX Store-Ready Package Option

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Enable an optional MSIX packaging profile alongside the Inno Setup `.exe` using the existing `Package.appxmanifest` so Windows 11 StartupTask & Widget APIs work cleanly.
- **Dependencies:** Existing `Package.appxmanifest`

### DF-0279 — Windows Acrylic / Mica Alt Theme Selector

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Let Windows 11 users switch window backdrop between `MicaBackdrop` (`Base` / `BaseAlt`) and `DesktopAcrylicBackdrop` in Appearance settings.
- **Dependencies:** Existing `MainWindow.xaml`

### DF-0280 — Windows Diagnostic Crash Log Viewer & Export Button

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Surface `%LOCALAPPDATA%\DeskFlow\crash.log` and HTTP diagnostics directly in a Settings expander with a "Copy / Open Folder" button.
- **Dependencies:** Existing `Program.WriteCrashLog`

### DF-0281 — Windows Drag-and-Drop File Import (Excel TKB & MIDI)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Allow dragging `.xlsx` timetable files or `.mid` melody files directly onto the WinUI 3 `MainWindow` to upload or preview them.
- **Dependencies:** DF-0267, Existing upload endpoints

### DF-0282 — Windows Live ESP32 Screenshot Capture & Viewer Panel

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add a "Capture Live ESP32 Screen" button beside the 4:3 OLED simulator preview in `MainWindow.xaml.cs` to inspect actual hardware output.
- **Dependencies:** Existing `/api/app/control/screenshot/capture`

### DF-0283 — Windows Multi-Window Pop-Out Timer & Sticky Notes

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Allow popping out a compact WinUI 3 secondary `Window` for an always-visible Sticky Note or Focus countdown while studying full-screen in another app.
- **Dependencies:** Existing `MainWindow.xaml.cs`

### DF-0284 — Windows Power-Plan Switcher on Focus Start (Balanced / Power Saver)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Optionally switch Windows power scheme (`powrprof.dll` `PowerSetActiveScheme`) to quiet/cool fans on battery during library Focus sessions.
- **Dependencies:** Existing `DeskFlowApiClient.cs` P/Invoke pattern

### DF-0285 — Windows Scheduled Task / Wake-Timer Check for Alarms

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Notify the user if the PC is set to sleep before an enabled Windows audio fallback alarm, or register a user wake timer when plugged in.
- **Dependencies:** DF-0124

### DF-0286 — Windows Direct LAN Discovery & Portal Quick-Open

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add an mDNS/LAN probe or "Open Station Local Portal" button in Windows Station settings to reach `http://deskflow-station.local` / station IP in one click.
- **Dependencies:** Existing ESP32 WebServer

### DF-0287 — Windows Clipboard-to-Sticky-Note Hotkey

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Bind a global Windows hotkey to create and pin the current clipboard text snippet straight to the ESP32 Sticky Note screen.
- **Dependencies:** DF-0061, Existing `CreateNoteAsync`

### DF-0288 — Windows Game-Mode / Fullscreen App Detection

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Query `SHQueryUserNotificationState` on Windows to detect fullscreen games or presentations and suppress non-urgent DeskFlow overlays/toasts.
- **Dependencies:** DF-0262

### DF-0289 — Windows Screen-Capture Ambient Sync for ESP32 LEDs

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Windows, Backend, ESP32
- **Description:** Sample average edge colors from the Windows desktop via `Windows.Graphics.Capture` at 5–10 Hz and stream ambient RGB colors to the ESP32 24-LED ring.
- **Dependencies:** Existing `/api/app/control/lamp/color` or MQTT

### DF-0290 — Windows Offline Queue & Retry Indicator Banner

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Display a persistent non-blocking offline status pill in the WinUI header with queued pending edits (notes/countdowns) that auto-flush on reconnect.
- **Dependencies:** Existing `DeskFlowApiClient.cs`

### DF-0291 — Windows Per-Monitor DPI & High-Contrast Theme Audit

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Replace hardcoded brush colors in `MainWindow.xaml` with WinUI `ThemeResource` tokens so Windows High Contrast themes and 150%–250% DPI scaling render crisply.
- **Dependencies:** Existing `MainWindow.xaml`

### DF-0292 — Windows Spotify Queue, Devices & Playback Transfer UI

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Port Android's Spotify Queue, Available Devices list, and Playback Transfer controls (`/api/app/spotify/queue`, `/devices`, `/transfer`) into Windows Spotify panel.
- **Dependencies:** Existing `/api/app/spotify/*`

### DF-0293 — Windows Timetable Stats & Weekly Subject Breakdown Card

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add `/api/app/control/timetable/stats` subject-hour charts to the Windows Timetable page (matching macOS and Android).
- **Dependencies:** Existing `/api/app/control/timetable/stats`

### DF-0294 — Windows Google Calendar Month Grid View

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Upgrade the Windows Calendar list into an interactive monthly calendar grid alongside the upcoming events agenda.
- **Dependencies:** Existing `LoadCalendarAsync`

### DF-0295 — Windows Silent Auto-Download & Delta Update Installer

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows
- **Description:** Download verified SHA-256 Windows installer updates from GitHub Releases in the background and launch Inno Setup with `/SILENT` on user approval.
- **Dependencies:** DF-0264

### DF-0296 — Windows Hardware Performance Counter Selection (Disk & Network Speed)

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Extend `GetLocalTelemetryAsync()` to report real disk activity and NIC upload/download KB/s on the Windows Dashboard.
- **Dependencies:** Existing `GetLocalTelemetryAsync()`

### DF-0297 — Windows Scheduled Dark Mode Sync to OS Taskbar/Theme Option

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Optionally sync DeskFlow's Scheduled Dark Mode schedule with Windows `AppsUseLightTheme` registry preference for consistent eye comfort.
- **Dependencies:** Existing `ScheduledDarkModeEvaluator`

### DF-0298 — Windows Unit Test Coverage for `MainWindow` ViewState & Calibration

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Extract `MainWindow.xaml.cs` orchestration state (pairing gate, Spotify interpolation, TKB rendering helpers) into testable ViewModel classes under `win/Tests/DeskFlow.Tests.csproj`.
- **Dependencies:** Existing `win/Tests/DeskFlow.Tests.csproj`

### DF-0299 — Windows Localization Resource Dictionary (`Strings.cs` + `x:Uid`) Cleanup

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Consolidate hardcoded inline Vietnamese/English ternaries in `MainWindow.xaml.cs` and `UiTranslator.cs` into clean `Strings.cs` / `.resw` lookup keys with completeness checks.
- **Dependencies:** Existing `Strings.cs`, `UiTranslator.cs`

### DF-0300 — Windows USB Serial Flasher & Live Monitor for ESP32

- **Category:** Windows WinUI 3 Desktop
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows, ESP32
- **Description:** Bundle an optional `esptool` / serial port monitor tab inside Windows Settings to view ESP32 `115200` baud logs and flash `.bin` firmware directly over USB.
- **Dependencies:** Existing CI firmware `.bin` artifacts

---

## 8. Linux GTK4 & Libadwaita Desktop

### DF-0301 — Linux Native Desktop Notifications (`Gio.Notification`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Dispatch `Gio.Notification` desktop notifications via `Adw.Application.send_notification` for Focus session completion, math alarm triggers, and rain warnings.
- **Dependencies:** Existing `DeskFlowApplication`

### DF-0302 — Wire Linux `updater.py` (`check_for_updates`) Into UI & Settings

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Call existing `deskflow.updater.check_for_updates()` asynchronously on startup or Settings click and display an `Adw.AlertDialog` with release notes and download link.
- **Dependencies:** Existing `linux/src/deskflow/updater.py`

### DF-0303 — Linux Libsecret / GNOME Keyring Storage for `device_token`

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Store `device_token` in GNOME Keyring / `SecretService` via `gi.repository.Secret` with graceful fallback to `0600` `settings.json` on headless/minimal WMs.
- **Dependencies:** Existing `ConfigStore` in `models.py`

### DF-0304 — Linux Web-Parity Views (AI Copilot, Morning Briefing, OTA, Arcade, Boot Logo)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Linux
- **Description:** Add Libadwaita pages/dialogs for `/api/app/ai/chat`, `/api/app/control/briefing`, OTA firmware control, Boot Logo customization, and Arcade Game launch.
- **Dependencies:** Existing backend endpoints

### DF-0305 — Linux Full WS2812B LED Effects, Speed, Gradient & Kelvin Parity

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Expand `window.py` Station page with `Adw.ComboRow` effect presets (Solid, Rainbow, Breathing, Chase, Sparkle, Fire, Clock, Police), speed slider, and secondary gradient color.
- **Dependencies:** Existing `/api/app/control/lamp/effect`

### DF-0306 — Linux MPRIS2 D-Bus Media Fallback & Control Bridge

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Query `org.mpris.MediaPlayer2.*` over D-Bus via `Gio.DBus` to display and control local Linux players (Spotify flatpak, Rhythmbox, Firefox) even when Spotify Web API is idle.
- **Dependencies:** Existing Spotify page in `window.py`

### DF-0307 — Linux Thermal & GPU Telemetry via `/sys/class/thermal` & `nvidia-smi`/AMDGPU

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Populate real `temp` and `gpu` fields in `DeskFlowApiClient.report_telemetry()` by reading Linux `psutil.sensors_temperatures()`, `/sys/class/hwmon`, and DRM GPU busy sysfs nodes.
- **Dependencies:** Existing `_on_telemetry_tick` in `window.py`

### DF-0308 — Linux Modular Refactor of 4,022-Line `window.py` into Page Modules

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Split `linux/src/deskflow/window.py` into focused page modules (`pages/dashboard.py`, `pages/station.py`, `pages/calendar.py`, `pages/tools.py`, `pages/settings.py`) for maintainability.
- **Dependencies:** Existing `linux/src/deskflow/window.py`

### DF-0309 — Linux Wayland Layer-Shell Focus Lock Option (`gtk4-layer-shell`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Linux
- **Description:** Use `gtk4-layer-shell` (`ZWLR_LAYER_SHELL_V1`) on wlroots/Sway/Hyprland Wayland compositors where `_NET_WM_STATE_ABOVE` X11 calls do not apply.
- **Dependencies:** Existing `_set_x11_above` in `window.py`

### DF-0310 — Linux Flatpak & Flathub Manifest Packaging

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Add a Flatpak manifest (`com.deskflow.Station.yml`) using GNOME 47 runtime alongside existing `.deb`, `.rpm`, `.AppImage`, and `.tar.gz` targets in `build_packages.sh`.
- **Dependencies:** Existing `linux/data/com.deskflow.Station.metainfo.xml`

### DF-0311 — Linux AUR (`PKGBUILD`) & Snap Package Templates

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Provide maintained Arch Linux `PKGBUILD` and release checksum automation for Arch/Manjaro users who currently rely on the `.tar.gz` or AppImage.
- **Dependencies:** Existing `build_packages.sh`

### DF-0312 — Linux `Adw.NavigationSplitView` Responsive Mobile/Narrow Layout

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Migrate `Gtk.Paned` sidebar in `window.py` to `Adw.NavigationSplitView` + `Adw.Breakpoint` so narrow tiling-WM windows collapse the sidebar cleanly.
- **Dependencies:** Existing `window.py` `_build_ui`

### DF-0313 — Linux Complete `i18n.py` Coverage (Eliminate Hardcoded Vietnamese Labels)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Move remaining hardcoded Vietnamese strings in `window.py` (`PAGES`, subtitles, calendar prompts, Focus toasts) into `i18n.py` / `STRINGS` so switching to English translates 100% of UI.
- **Dependencies:** Existing `linux/src/deskflow/i18n.py`, `models.py`

### DF-0314 — Linux `python3-psutil` Declared in `.deb` & `.rpm` Package Dependencies

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add `python3-psutil` to `Depends` in `build_packages.sh` (`.deb` and `.rpm` spec) so packaged installs report CPU/RAM/battery telemetry out of the box.
- **Dependencies:** Existing `linux/packaging/build_packages.sh`

### DF-0315 — Linux Headless Background Telemetry Daemon (`deskflow --daemon`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Add a `--daemon` CLI flag / systemd user unit (`deskflow.service`) that keeps PC telemetry reporting and notification polling running without an open GTK window.
- **Dependencies:** Existing `api_client.py`

### DF-0316 — Linux CLI Subcommands (`deskflow focus 25m`, `deskflow led off`, `deskflow note "..."`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Expose fast CLI subcommands reusing `DeskFlowApiClient` for terminal users, Sway/Hyprland keybinds, and shell scripts.
- **Dependencies:** Existing `main.py`, `api_client.py`

### DF-0317 — Linux XDG Autostart Desktop Entry Toggle

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Create/remove `~/.config/autostart/com.deskflow.Station.desktop` from Settings for automatic login startup across GNOME, KDE, and XFCE.
- **Dependencies:** Existing `com.deskflow.Station.desktop`

### DF-0318 — Linux True `appimagetool` AppImage & `.desktop` Icon Embedding

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Replace the custom tar-concatenated shell AppImage in `build_packages.sh` with standard `appimagetool` SquashFS bundles for AppImageLauncher compatibility.
- **Dependencies:** Existing `build_packages.sh`

### DF-0319 — Linux Live ESP32 Screenshot Viewer Dialog

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add a "Capture Station Screen" button on the Linux Station page displaying the live 240×320 PNG/bitmap via `Gtk.Picture`.
- **Dependencies:** Existing `/api/app/control/screenshot/capture`

### DF-0320 — Linux Ambient Screen-Edge Color Extraction (X11/Portal)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Linux, Backend, ESP32
- **Description:** Sample dominant screen colors via `xdg-desktop-portal` ScreenCast (Wayland) or XShm (X11) to drive live ESP32 ambient LED lighting.
- **Dependencies:** Existing `/api/app/control/lamp/color`

### DF-0321 — Linux `aiohttp` Optional Async/Unit Test Environment Parity

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Document or eliminate the `aiohttp` test skip in `linux/tests/test_linux_app.py` (line 449) using Python stdlib `http.server` so all 21+ Linux tests pass with zero external pip dependencies.
- **Dependencies:** Existing `linux/tests/test_linux_app.py`

### DF-0322 — Linux `Adw.AboutDialog` & Diagnostic Log Copy Sheet

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add a proper `Adw.AboutDialog` accessible from the HeaderBar menu showing app version, GTK/Adw runtime versions, config path, and sanitized HTTP logs.
- **Dependencies:** Existing `window.py`

### DF-0323 — Linux MIDI File Chooser (`Gtk.FileDialog`) & Melody Library UI

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Wire `Gtk.FileDialog` for `.mid` uploads (`play_melody_file` already exists in `api_client.py`) and add saved melody library playback in `window.py`.
- **Dependencies:** Existing `play_melody_file()` in `api_client.py`

### DF-0324 — Linux Excel Timetable Upload (`Gtk.FileDialog`) & Stats View

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add `.xlsx` timetable upload and `/api/app/control/timetable/stats` breakdown cards to the Linux Timetable (`tkb`) page.
- **Dependencies:** Existing `tkb` page in `window.py`

### DF-0325 — Linux PipeWire / PulseAudio Mic-In-Use Detection

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Inspect `pw-dump` / `pactl list source-outputs` to detect active voice/video calls on Linux and automatically mute ESP32 buzzer chimes.
- **Dependencies:** DF-0187

### DF-0326 — Linux GNOME Shell Search Provider (`org.gnome.Shell.SearchProvider2`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Allow searching DeskFlow Sticky Notes, Exam Countdowns, and TKB classes directly from the GNOME Activities overview search bar.
- **Dependencies:** Existing `DeskFlowApplication`

### DF-0327 — Linux Adaptive Polling Backoff & Connection Pool (`http.client`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Reuse persistent TLS/TCP connections in `DeskFlowApiClient` (`http.client.HTTPSConnection` or `urllib3`) instead of opening a fresh TLS handshake every 1 second for telemetry.
- **Dependencies:** Existing `api_client.py`

### DF-0328 — Linux `Ctrl+K` Quick Command Palette (`Adw.Dialog`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add a `Ctrl+K` searchable command dialog to jump between pages, switch ESP32 views, start Focus timers, or toggle LEDs without touching the mouse.
- **Dependencies:** Existing `window.py`

### DF-0329 — Linux QR Code Rendering via Pure-Python Matrix (No External Pillow Req)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Render crisp vector `Gtk.DrawingArea` QR codes for pairing sessions directly on Cairo without relying on external image tools.
- **Dependencies:** Existing `create_pair_session` in `window.py`

### DF-0330 — Linux Multi-Monitor Window Geometry & State Persistence

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Save and restore window width, height, maximized state, and last-opened sidebar tab in `settings.json`.
- **Dependencies:** Existing `ConfigStore`

### DF-0331 — Linux Hardware Serial Console & Firmware Flasher (`esptool.py`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Linux, ESP32
- **Description:** Provide a Settings tool to scan `/dev/ttyUSB*` / `/dev/ttyACM*`, tail ESP32 serial diagnostics, and flash release `.bin` firmware using `esptool`.
- **Dependencies:** Existing CI `.bin` artifacts

### DF-0332 — Linux Spotify Queue, Devices & Transfer Controls

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add Spotify Queue preview, active Connect device switcher, and playback transfer controls to the Linux Spotify page.
- **Dependencies:** Existing `/api/app/spotify/*`

### DF-0333 — Linux Backup Export / Restore File Dialog

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add JSON backup export and restore buttons in Linux Settings backed by `/api/app/control/backup` and `/restore`.
- **Dependencies:** Existing backup endpoints

### DF-0334 — Linux Desktop File Portal (`xdg-open`) for Google Calendar OAuth

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Use `Gtk.UriLauncher` (XDG Desktop Portal compliant inside Flatpak/sandbox) for opening Google Calendar OAuth and GitHub update links.
- **Dependencies:** Existing Calendar page in `window.py`

### DF-0335 — Linux Systemd Sleep/Wake Inhibitor Awareness

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Subscribe to `org.freedesktop.login1.Manager` `PrepareForSleep` D-Bus signal so telemetry pauses cleanly on suspend and refreshes immediately on resume.
- **Dependencies:** Existing `_on_telemetry_tick`

### DF-0336 — Linux Interactive Calendar Month View (`Gtk.Calendar` Integration)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add a `Gtk.Calendar` widget beside the Google Calendar event list highlighting event dates and filtering events by clicked day.
- **Dependencies:** Existing `_build_calendar_page`

### DF-0337 — Linux High-DPI SVG Asset Rendering & Adwaita Accent Color Sync

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Respect GNOME 47+ `org.gnome.desktop.interface accent-color` portal settings alongside DeskFlow's warm amber `CUSTOM_CSS` theme.
- **Dependencies:** Existing `window.py` `_load_css`

### DF-0338 — Linux Drag-to-Reorder Sticky Notes & Priority Badges

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Support `Gtk.DragSource` / `Gtk.DropTarget` reordering on the Linux Sticky Notes list with color-coded note cards.
- **Dependencies:** Existing `_build_notes_page`

### DF-0339 — Linux Headless Automated GUI Screenshot CI Check (`xvfb-run`)

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Run `./linux/bin/deskflow --self-test` under `xvfb-run` inside `.github/workflows/release.yml` so GTK4 widget construction regressions are caught in CI.
- **Dependencies:** Existing `main.py` `--self-test`, `.github/workflows/release.yml`

### DF-0340 — Linux Per-Page Lazy Widget Initialization

- **Category:** Linux GTK4 & Libadwaita Desktop
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Linux
- **Description:** Defer constructing heavy sub-pages (Calendar, Tools, Station Simulator) until first selected or paired to make Linux app startup instantaneous.
- **Dependencies:** Existing `window.py` `_build_ui`

---

## 9. macOS SwiftUI & Continuity

### DF-0341 — macOS Keychain Storage for `deviceToken` (`SecItemAdd` / `SecItemCopyMatching`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Migrate `deviceToken` out of plaintext `UserDefaults` into the macOS Keychain (`kSecClassGenericPassword`) with automatic one-time migration from legacy preferences.
- **Dependencies:** Existing `DeskFlowApiClient.swift`

### DF-0342 — macOS Native `UNUserNotificationCenter` Notifications

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Deliver native macOS banners and interactive actions ("Confirm Awake", "Open Challenge") for Focus end, alarms, and rain alerts via `UserNotifications`.
- **Dependencies:** Existing `DeskFlowApp.swift`

### DF-0343 — macOS Universal Binary (`arm64` + `x86_64`) Build Support

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Update `macos/scripts/build_macos_dmg.sh` and `verify_macos_bundle.sh` to compile a Universal (`lipo` `arm64` + `x86_64`) Mach-O binary so Intel Macs are supported too.
- **Dependencies:** Existing `build_macos_dmg.sh`, `verify_macos_bundle.sh`

### DF-0344 — macOS Wire `checkForUpdates()` UI Banner & Auto-Updater (Sparkle / GitHub)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Call `DeskFlowApiClient.checkForUpdates()` from Settings/App startup and show a native SwiftUI release sheet with version comparison and DMG download link.
- **Dependencies:** Existing `checkForUpdates()` in `DeskFlowApiClient.swift`

### DF-0345 — macOS Web-Parity Features (AI Copilot, Morning Briefing, OTA, Arcade, Boot Logo)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** macOS
- **Description:** Add SwiftUI views for `/api/app/ai/chat`, `/api/app/control/briefing`, OTA firmware flashing, Boot Logo editor, and Arcade launcher inside `MainSplitView.swift`.
- **Dependencies:** Existing backend endpoints

### DF-0346 — macOS Modular Refactor of 3,776-Line `MainSplitView.swift`

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Split `MainSplitView.swift` into dedicated SwiftUI view files (`DashboardView.swift`, `StationControlView.swift`, `CalendarView.swift`, `ToolsView.swift`, `SettingsView.swift`).
- **Dependencies:** Existing `MainSplitView.swift`

### DF-0347 — macOS Full WS2812B LED Effects, Speed, Gradient & Kelvin Controls

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Add SwiftUI pickers and sliders for all 8 WS2812B LED effects, speed, gradient color, ambient sync, and BPM sync on the Station tab.
- **Dependencies:** Existing `/api/app/control/lamp/effect`

### DF-0348 — macOS Interactive WidgetKit Desktop & Notification Center Widgets

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** macOS
- **Description:** Build a macOS Sonoma/Sequoia WidgetKit extension showing Focus countdown, TKB next lesson, and interactive AppIntent buttons to toggle LED or start 25m Focus.
- **Dependencies:** Existing `DeskFlow.xcodeproj`

### DF-0349 — macOS Shortcuts / `AppIntents` Voice & Automation Actions

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Expose `StartFocusIntent`, `ToggleDeskLampIntent`, `SwitchStationViewIntent`, and `AddStickyNoteIntent` to Apple Shortcuts, Spotlight, and Siri.
- **Dependencies:** Existing `DeskFlowApiClient.swift`

### DF-0350 — macOS `MenuBarExtra` Popover Rich Control Card (`.window` Style)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Upgrade the menu-bar extra in `DeskFlowApp.swift` to a `.menuBarExtraStyle(.window)` popover showing live Pomodoro progress, Spotify mini-controls, LED brightness slider, and ESP32 view buttons.
- **Dependencies:** Existing `MenuBarExtra` in `DeskFlowApp.swift`

### DF-0351 — macOS Launch at Login via `SMAppService.mainApp`

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add a native "Launch at Login" toggle in macOS Settings backed by `ServiceManagement.SMAppService.mainApp` (macOS 13+).
- **Dependencies:** Existing `Package.swift` (`.macOS(.v13)`)

### DF-0352 — macOS CPU Temperature & Apple Silicon Power/GPU Telemetry (IOKit/SMC)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** macOS
- **Description:** Read thermal pressure (`ProcessInfo.thermalState`) and AppleSMC/IOReport sensors to enrich `reportTelemetry()` beyond basic `host_statistics` CPU/RAM and battery.
- **Dependencies:** Existing `reportTelemetry()` in `DeskFlowApiClient.swift`

### DF-0353 — macOS Apple Music & Now Playing Media Fallback (`MediaRemote` / AppleScript)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Allow syncing local Apple Music / Spotify Desktop / Safari media playback via ScriptingBridge/AppleScript when the cloud Spotify token isn't active.
- **Dependencies:** Existing Spotify panel in `MainSplitView.swift`

### DF-0354 — macOS Screen-Color Ambient LED Sync (`ScreenCaptureKit`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** macOS, Backend, ESP32
- **Description:** Use `ScreenCaptureKit` (`SCStream`) low-res 16×9 frame sampling on macOS 13+ to mirror desktop mood colors onto the ESP32 24-LED ring.
- **Dependencies:** Existing `lamp/color` endpoint

### DF-0355 — macOS Multi-Space Full-Screen Focus Lock Policy

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Set `window.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary]` in `FocusWindowLock.swift` so switching macOS Spaces cannot hide the active Focus window.
- **Dependencies:** Existing `FocusWindowLock.swift`

### DF-0356 — macOS Complete English Localization Parity (`Localization.swift`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Move remaining hardcoded English/Vietnamese labels in `MainSplitView.swift` into `Localizable.xcstrings` / `Localization.swift` so both languages have 100% UI coverage.
- **Dependencies:** Existing `Localization.swift`

### DF-0357 — macOS Swift Testing / XCTest Execution in `DeskFlow.xcodeproj` & CI

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Run `swift test` and `./DeskFlow --run-tests` inside `.github/workflows/release.yml` macOS job before packaging the DMG so macOS tests gate releases.
- **Dependencies:** Existing `macos/Tests/DeskFlowTests.swift`, `SelfTestRunner.swift`

### DF-0358 — macOS Touch Bar / Trackpad Haptic Feedback Support

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add `NSHapticFeedbackManager` tactile bumps on button actions and Focus lock state changes on MacBook Force Touch trackpads.
- **Dependencies:** Existing `MainSplitView.swift`

### DF-0359 — macOS Quick Note Global Hotkey & Floating NSPanel

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Register a global hotkey (`⌘⇧N`) that summons a lightweight floating Spotlight-style input bar to create and pin a Sticky Note to the ESP32 from any app.
- **Dependencies:** Existing `createNote` in `DeskFlowApiClient.swift`

### DF-0360 — macOS Continuity Camera / QR Pairing via iPhone

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Allow scanning an ESP32/Discord pairing QR code using Mac webcam (`AVCaptureSession`) or Continuity Camera if the user prefers scanning from Mac.
- **Dependencies:** Existing pairing sheet in `MainSplitView.swift`

### DF-0361 — macOS Live ESP32 Screenshot Capture & QuickLook Preview

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add a "Capture Station Screen" button next to the SwiftUI OLED simulator and support QuickLook / Drag-to-Desktop PNG export.
- **Dependencies:** Existing `/api/app/control/screenshot/capture`

### DF-0362 — macOS MIDI File Drag-and-Drop & `.mid` Library Management

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Support `.onDrop` for `.mid` files onto the Morse/Melody card and render the backend saved melody library with 1-click play/delete.
- **Dependencies:** Existing `playMelodyFile` in `DeskFlowApiClient.swift`

### DF-0363 — macOS Excel Timetable Upload & Subject Stats Charts (`Swift Charts`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Use Apple `Charts` framework (`macOS 13+`) to visualize `/api/app/control/timetable/stats` and Focus History analytics natively.
- **Dependencies:** Existing `fetchTimetableStats` in `DeskFlowApiClient.swift`

### DF-0364 — macOS CoreAudio Mic/Camera Activity Auto-Mute

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Listen to `kAudioDevicePropertyDeviceIsRunningSomewhere` via CoreAudio to detect active FaceTime/Zoom/Meet mic input and mute ESP32 buzzer alerts automatically.
- **Dependencies:** DF-0187

### DF-0365 — macOS Sleep/Wake Notification Observer (`NSWorkspace.willSleepNotification`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Subscribe to `NSWorkspace.willSleepNotification` and `didWakeNotification` to pause the 1s telemetry timer on lid close and immediately refresh on wake.
- **Dependencies:** Existing `DeskFlowApp.swift`

### DF-0366 — macOS Sandboxed Network & Entitlements Hardening Check

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Verify all file pickers (`NSOpenPanel` / `.fileExporter`) and `DeskFlow.entitlements` work cleanly if App Sandbox (`com.apple.security.app-sandbox`) is enabled for distribution.
- **Dependencies:** Existing `DeskFlow.entitlements`

### DF-0367 — macOS Native `Settings` Scene (`⌘,`) Separation

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Move connection/theme/device settings into a native SwiftUI `Settings { ... }` scene accessible via `⌘,` in addition to the sidebar Settings item.
- **Dependencies:** Existing `DeskFlowApp.swift`

### DF-0368 — macOS Spotlight Indexing of Sticky Notes & Countdowns

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Index cached Sticky Notes and Exam Countdowns in `CoreSpotlight` (`CSSearchableIndex`) so users can find reminders directly in Spotlight (`⌘Space`).
- **Dependencies:** Existing Notes & Countdowns models

### DF-0369 — macOS Liquid Glass / Translucent Material Refinement for macOS 15+

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Tune `LiquidGlassCard` materials in `MainSplitView.swift` using `.ultraThinMaterial` and system accent vibrancies with reduced-transparency accessibility fallback.
- **Dependencies:** Existing `LiquidGlassCard` in `MainSplitView.swift`

### DF-0370 — macOS Google Calendar Monthly Calendar Grid View

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Add an interactive SwiftUI month grid with event dots and inline event detail popover to the macOS Calendar tab.
- **Dependencies:** Existing Calendar view in `MainSplitView.swift`

### DF-0371 — macOS Spotlight-Style Quick Command Launcher (`⌘K`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add an in-app `⌘K` modal palette for switching tabs, changing ESP32 clock styles, pinning notes, or toggling LEDs by keyboard.
- **Dependencies:** Existing `MainSplitView.swift`

### DF-0372 — macOS Local Bonjour (`NetService` / `NWBrowser`) ESP32 Discovery

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS, ESP32
- **Description:** Browse `_http._tcp` / `deskflow-station.local` on macOS LAN via `Network.framework` to show local station IP and open the ESP32 portal in one click.
- **Dependencies:** DF-0412

### DF-0373 — macOS Backup Export/Restore Sheet

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add `.fileExporter` and `.fileImporter` JSON backup/restore buttons in macOS Settings using `/api/app/control/backup` and `/restore`.
- **Dependencies:** Existing backup endpoints

### DF-0374 — macOS Spotify Queue, Connect Devices & Playback Transfer UI

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Port Spotify Queue and Connect device transfer controls into the macOS Spotify tab for parity with Android.
- **Dependencies:** Existing `/api/app/spotify/*`

### DF-0375 — macOS Multi-Window Support for Dedicated Station Monitor

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add a secondary SwiftUI `Window("Station Monitor", id: "station-monitor")` scene showing live OLED preview, telemetry, and Focus timer in a compact window.
- **Dependencies:** Existing `DeskFlowApp.swift`

### DF-0376 — macOS Battery Low-Power Mode Aware Polling

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Automatically throttle `telemetryTimer` from `1.0s` to `5.0s` when `ProcessInfo.processInfo.isLowPowerModeEnabled` is true on MacBooks.
- **Dependencies:** Existing `telemetryTimer` in `DeskFlowApp.swift`

### DF-0377 — macOS Fix `DeskFlow.xcodeproj` vs `Package.swift` Target Synchronization

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add a CI verification step checking that every `.swift` file in `macos/DeskFlow/` is registered in both `Package.swift` and `DeskFlow.xcodeproj/project.pbxproj` as well as `build_macos_dmg.sh`.
- **Dependencies:** Existing `Package.swift`, `project.pbxproj`, `build_macos_dmg.sh`

### DF-0378 — macOS Interactive `QRCode` Generator via `CoreImage` (`CIQRCodeGenerator`)

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Render pairing session QR codes natively with `CIFilter.qrCodeGenerator()` (sharp nearest-neighbor interpolation) when pairing macOS via Android scanner.
- **Dependencies:** Existing `createPairingSession`

### DF-0379 — macOS Focus Break Screen-Saver / Dimmer Overlay

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Optionally cover all connected macOS displays with a calm translucent break-time countdown curtain during Pomodoro `BREAK` intervals to enforce resting eyes.
- **Dependencies:** Existing `FocusWindowLock.swift`

### DF-0380 — macOS Diagnostic Log Exporter & Connection Latency Graph

- **Category:** macOS SwiftUI & Continuity
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** macOS
- **Description:** Add an in-app diagnostics sheet displaying `DeskFlowApiClient` recent HTTP latencies, sanitized logs, and a 1-click "Copy Support Info" button.
- **Dependencies:** Existing `logDiagnostic` in `DeskFlowApiClient.swift`

---

## 10. ESP32 Station Firmware & Display Views

### DF-0381 — Split Monolithic `khkt.ino` (5,341 Lines) Into PlatformIO / Modular C++ Files

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Refactor `khkt.ino` into clean modules (`wifi_mgr.cpp`, `mqtt_handlers.cpp`, `display_views.cpp`, `buttons.cpp`, `led_fx.cpp`, `web_portal.cpp`) and remove `khkt.ino.pre_validation_backup`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `firmware-esp32/khkt/khkt.ino`

### DF-0382 — Unify `cycleNextView()` (11 Views) with `VIEW_MENU_ITEMS` (18 Views)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Drive `cycleNextView()` directly from the `VIEW_MENU_ITEMS` array (with user-configurable favorite filter) instead of a hardcoded 11-branch `if/else` chain missing 7 views. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `cycleNextView()`, `VIEW_MENU_ITEMS` in `khkt.ino`

### DF-0383 — Eliminate Blocking `delay()` Calls in `v24_views.h` & Menu Transitions

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Convert blocking `delay()` loops in `flashLedEvent()`, `triggerEmergencyBackendRestart()`, and OTA error screens into non-blocking `millis()` state machines so MQTT keepalive and buttons never stall. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `v24_views.h`, `khkt.ino`

### DF-0384 — ST7789 Sprite / Double-Buffered Partial Redraws for Zero Flicker

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Use an offscreen `GFXcanvas16` strip/region buffer for dynamic elements (analog hands, flip digits, vinyl disc, stopwatch) to eliminate partial-erase flicker on ST7789. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `Adafruit_ST7789`, `clock_styles.cpp`

### DF-0385 — 180° Display Rotation Toggle for Inverted Station Mounting

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a "Display Orientation (0° / 180°)" option in the Hardware Settings menu (`hwTft->setRotation(0 / 2)`) persisted in NVS for upside-down USB-cable setups. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `hwTft->setRotation(0)` in `khkt.ino`

### DF-0386 — Rotating English/STEM Vocabulary Flashcard View

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Add a dedicated `vocab` view synced via MQTT showing word, phonetic IPA, and meaning, with `PLAY` flipping between Question and Answer. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawFormulasView` pattern in `extra_views.h`

### DF-0387 — Full 118-Element Periodic Table & Custom Formula Sync

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Expand the 12-element subset in `extra_views.h` to all 118 elements stored in `PROGMEM` with atomic mass, group/period, and valence, plus MQTT-updatable custom formulas. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawFormulasView` in `extra_views.h`

### DF-0388 — Real Algorithmic Vietnamese Lunar Calendar (`Âm lịch`) Calculation

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Replace the placeholder `drawLunarYearView()` in `v24_views.h` (currently hardcoding 2026/2027 offsets) with Ho Ngoc Duc's lightweight lunar-solar algorithm for exact Can-Chi, Lunar day/month, and Rằm/Mùng 1 alerts. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawLunarYearView` in `v24_views.h`

### DF-0389 — Multi-Page Sticky Notes List & Done-Tick on ESP32

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Allow pressing `PLAY` on the `notes` view to mark a synced note/task complete (publishing over MQTT) in addition to cycling notes with `PREV`/`NEXT`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawNotesView`, `stationNotes[]`

### DF-0390 — 7-Day Focus Bar Chart & 30-Day Streak Heatmap View

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Render a 7-day study-hours bar chart and compact 30-day streak grid pushed via MQTT `focus_stats` directly on the 240×320 TFT. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `/api/focus/history`

### DF-0391 — Pixel Pet Companion Reactive to Focus Goals & Time of Day

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add an animated 16-bit pixel study pet (`cat`/`fox`/`dragon`) view that studies happily during Focus, sleeps at night, and celebrates daily goal completion. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `GFXcanvas` / `drawCustomBootLogo`

### DF-0392 — Interactive 24-Hour Weather Hourly Bar Chart on `weather` View

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Visualize the 8×3-hour weather forecast intervals (temp curve + rain probability bars) synced via `deskflow/display` `weather_forecast` on the ESP32 weather screen. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `mqtt-contracts.json` `weather_forecast`, `khkt.ino` weather view

### DF-0393 — Real GitHub Contribution Heatmap Data from Backend Sync

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Replace the deterministic hash-seeded heatmap in `drawGitHubView` (`extra_views.h` line 192) with real 70-day contribution levels sent by `/api/app/control/github/sync`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawGitHubView`, `/api/app/control/github/sync`

### DF-0394 — Anti-Burn-In & Screen Sleep Timer Option (via Reset/Sleep Command)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Implement ST7789 `SLPIN` / `DISPOFF` sleep-display toggle on long hold or idle bedtime schedule (noting backlight stays powered on current 3.3V-hardwired hardware, while pixel matrix rests). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `Adafruit_ST7789`

### DF-0395 — Pixel-Shift Screensaver Clock Mode

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a DVD-bounce / periodic pixel-shift digital clock screensaver option for overnight display viewing. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `clock_styles.cpp`

### DF-0396 — Arcade Game High-Score Cloud Sync

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Publish `game_hi_0..9` NVS high scores from `arcade_games.h` over MQTT so mobile and desktop apps can display an ESP32 Arcade leaderboard. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `arcade_games.h`, `khkt.ino` `game_hi_*` NVS

### DF-0397 — Hardware Settings Child-Lock (`PREV+NEXT` Hold)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Toggle physical button lock with `PREV+NEXT` held for 2 seconds so stray touches on the desk cannot switch views or trigger restarts. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleHardwareButtons()`

### DF-0398 — ESP32 Local Web Portal Bilingual UI & Live WS/SSE Mirror

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Web
- **Description:** Localize the embedded `HTML_PAGE` in `khkt.ino` for English and Vietnamese, and render a richer canvas mirror of the active station view at `http://<station-ip>/`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `HTML_PAGE` in `khkt.ino`

### DF-0399 — ESP32 Local Web Portal "Live Screenshot Preview" Endpoint

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Web
- **Description:** Reuse `FullStripCaptureGFX` from `extra_views.h` to serve a live BMP/RGB565 frame directly from `GET /api/screenshot` on the local ESP32 web portal. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `FullStripCaptureGFX` in `extra_views.h`

### DF-0400 — Two More Clock Styles: Dot-Matrix & 7-Segment Retro

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Extend `clock_styles.cpp` beyond the current 7 styles (`digital_classic`..`word`) with `dot_matrix` and `seven_segment` faces selectable from Clock Style Studio. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `clock_styles.h/.cpp`

### DF-0401 — Persistent Wi-Fi AP Captive Portal Auto-Redirect (`DNSServer`)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Run `DNSServer` on the `"DeskFlow-Station"` SoftAP (`192.168.4.1`) so phones connecting for first-time Wi-Fi setup open the setup portal automatically via captive-portal detection. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WiFi.softAP` in `khkt.ino`

### DF-0402 — Automatic SoftAP Auto-Disable When STA Connects

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Turn off the open `"DeskFlow-Station"` SoftAP 2 minutes after stable Wi-Fi STA + MQTT connection to save power and close an open local Wi-Fi attack surface, re-enabling on long button press. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WiFi.mode(WIFI_AP_STA)` in `khkt.ino`

### DF-0403 — Custom View Carousel Selection & Order Config

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Let users pick which subset of the 18 ESP32 views appear in `cycleNextView()` and `inViewMenu` and save the order in NVS. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0382

### DF-0404 — ESP32 Boot-Time OTA Rollback Self-Verification (`esp_ota_mark_app_valid_cancel_rollback`)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Verify Wi-Fi, TFT init, and 10-second loop stability after an OTA flash before marking the new OTA slot valid, rolling back automatically on boot loops. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `performOtaUpdate` in `khkt.ino`

### DF-0405 — ESP32 OTA Progress Percentage Bar on TFT Display

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Hook `httpUpdate.onProgress(cur, total)` in `performOtaUpdate()` to draw a live download progress bar and KB/s rate on the ST7789 screen. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `performOtaUpdate` in `khkt.ino`

### DF-0406 — ESP32 Diagnostics & Heap/Wi-Fi Status View

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a hidden/menu hardware diagnostics card showing free heap, min free heap, CPU freq, MAC address, LAN IP, MQTT state, ADC raw mV, and firmware build date. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` hardware settings menu

### DF-0407 — ESP32 "Desk Dice / Decision Maker" Quick Widget in Main Menu

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Enhance `arcade_games.h` Lucky Toolbox with customizable subject wheels synced from TKB so students can spin a random study subject on the station. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `arcade_games.h`, TKB subjects

### DF-0408 — Anti-Aliased Smooth Font Rendering (`U8g2_for_Adafruit_GFX` or Smooth VLW)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Upgrade blocky scaled bitmap fonts (`setTextSize(3/4)`) on headings and quotes to crisp anti-aliased UTF-8 Vietnamese/Latin typography. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `vn_font.h`, `drawUtf8Text`

### DF-0409 — ESP32 QR Code Pairing Screen Timeout & Refresh Countdown

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Show a live expiry countdown bar on `MENU_PAIR_DEVICE` while displaying the pairing QR (`pairQrBits`) and auto-refresh on expiry. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MENU_PAIR_DEVICE` in `khkt.ino`

### DF-0410 — ESP32 Multi-Language Vietnamese/English Word Clock Support

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Ensure the `word` clock style in `clock_styles.cpp` spells natural Vietnamese phrases (`"MƯỜI HAI GIỜ BA MƯƠI"`) when `clockCfg.language == "vi"` and English when `"en"`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawWordClock` in `clock_styles.cpp`

### DF-0411 — ESP32 Analog Clock Smooth Sweeping Second Hand Option

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a `smooth_sweep` option in `ClockConfig` using sub-second `millis()` interpolation in `drawAnalogClock()` with differential dirty-rect redraw. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawAnalogClock` in `clock_styles.cpp`

### DF-0412 — ESP32 mDNS Responder (`deskflow-station.local`)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Start `ESPmDNS` (`MDNS.begin("deskflow-station")`) on STA Wi-Fi connect and advertise `_http._tcp` port 80 so phones and desktops find the station portal without typing raw DHCP IPs. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `server.begin()` in `khkt.ino`

### DF-0413 — ESP32 Battery Voltage Calibration Offset in NVS

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a `bat_cal_mv` calibration factor in Hardware Settings & Web Portal so resistor-divider tolerance variations across hand-soldered units can be trimmed accurately. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `readBatteryVoltage()` in `khkt.ino`

### DF-0414 — ESP32 USB-Plugged vs. Battery-Running Indicator

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Distinguish USB-powered (~4.20V+ / minimal voltage sag) vs. discharging Li-Ion battery trends in `readBatteryVoltage()` to display a clean plug/bolt icon in the TFT header. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `readBatteryVoltage()` in `khkt.ino`

### DF-0415 — ESP32 MQTT Last-Will and Testament (LWT) Online/Offline Presence

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Configure `mqtt.connect(clientId, willTopic, 1, true, "offline")` and publish `"online"` retained status so the backend detects unplugging/power-loss instantly rather than waiting for watchdog timeout. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `reconnectMqtt()` in `khkt.ino`

### DF-0416 — ESP32 Deep-Sleep Battery Preservation Mode on Long Idle

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Support optional `esp_deep_sleep` with EXT0 wake-up on `BTN_PLAY` (GPIO 14 RTC IO) when running on battery below 10% voltage. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `BTN_PLAY = 14`

### DF-0417 — ESP32 Station NVS Factory Reset Hold Combo

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Hold all 3 buttons (`PLAY + NEXT + PREV`) for 8 seconds (with visual 5-second countdown warning) to clear NVS Wi-Fi credentials, broker IP, and custom boot logo safely. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `prefs` in `khkt.ino`

### DF-0418 — ESP32 Weather Icon Vector Bitmaps (Sun, Cloud, Rain, Storm, Moon)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Upgrade minimal primitive weather icons in `drawWeatherWebIcon()` to crisp 48×48 anti-aliased multi-color PROGMEM icons matching condition codes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawWeatherWebIcon` in `khkt.ino`

### DF-0419 — ESP32 Spotify Album Art Mini-Thumbnail Streaming (64×64 RGB565)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Backend
- **Description:** Have the backend downscale Spotify `cover_url` into a 64×64 RGB565 RLE payload (~4 KB) over MQTT/HTTPS and render live album art on the `lyrics` / `vinyl` center label. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawSpotifyVinylView` in `extra_views.h`

### DF-0420 — ESP32 Pomodoro Completion Confetti Particle Animation

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Render a brief 2-second 60fps pixel confetti burst on the ST7789 screen when a Focus session reaches `00:00` cleanly. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` display engine

### DF-0421 — ESP32 Custom Boot Logo Full-Color RLE Bitmap Upload

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Upgrade `customBootBmp` (`boot_logo` action) to render a real uploaded 64×64 RGB565 RLE mascot or school emblem stored in SPIFFS/LittleFS instead of NVS string limits. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawCustomBootLogo` in `khkt.ino`

### DF-0422 — ESP32 LittleFS Configuration & Asset Partition

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Mount LittleFS on the `min_spiffs` flash partition to store larger cached calendar events, custom formula decks, offline quotes, and boot icons without exhausting NVS. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `PartitionScheme=min_spiffs`

### DF-0423 — ESP32 FreeRTOS Dual-Core Task Separation (Network Core 0 / UI+LED Core 1)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Pin Wi-Fi/MQTT/HTTPS client operations to Core 0 and 60fps ST7789 + NeoPixel + button polling to Core 1 via thread-safe state queues so TLS handshakes never freeze animations or button responsiveness. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` `loop()`

### DF-0424 — ESP32 Safe Re-Enablement of Brownout Detector After Wi-Fi Init

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Replace permanent `WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0)` in `setup()` with a soft-startup delay or calibrated brownout threshold so severe battery brownouts cannot corrupt NVS flash. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `setup()` line 5017 in `khkt.ino`

### DF-0425 — ESP32 Binary Clock BCD Legend & Bit Labels

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add optional `H1 H2 : M1 M2 : S1 S2` and `8-4-2-1` column/row legends to `drawBinaryClock()` in `clock_styles.cpp` so beginners can read binary time easily. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawBinaryClock` in `clock_styles.cpp`

### DF-0426 — ESP32 Calendar Month Navigation Past Current + Next Month

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Allow `drawCalendarView()` to request earlier/later months on demand instead of being limited to `calCurMonth` and `calNextMonth`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawCalendarView` in `khkt.ino`

### DF-0427 — ESP32 Hardware Settings Menu Breadcrumb & Scrollbar Indicator

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Draw a sleek vertical page scrollbar on `drawSettingsMenu()` and `drawViewMenu()` plus clear "BACK / SAVE" button hints on every submenu. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawSettingsMenu`, `drawViewMenu` in `khkt.ino`

### DF-0428 — ESP32 Dual-Theme Sync for TFT Sub-Views (`v24_views` & `extra_views`)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Audit all color constants in `v24_views.h` and `extra_views.h` so every view respects Light Mode and Dark Mode `themeBg`/`themeText` palette changes cleanly. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateThemePalette()` in `khkt.ino`

### DF-0429 — ESP32 Dual-Button Quick Action for View Menu & Settings

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a quick audio-visual chirp & icon toast confirming which hold gesture (`View Menu`, `Settings`, `Next View`) is about to trigger after 400ms of holding a button. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleHardwareButtons` in `khkt.ino`

### DF-0430 — ESP32 Continuous Hardware Watchdog (`esp_task_wdt`)

- **Category:** ESP32 Station Firmware & Display Views
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Enable the ESP32 hardware Task Watchdog Timer (10-second timeout) fed in `loop()` so any rare network stall recovers automatically via clean reboot. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `loop()` in `khkt.ino`

---

## 11. Hardware Redesign, PCB & Expansion Modules

### DF-0431 — PWM Backlight Control Transistor on ST7789 `BLK` Pin

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Route the ST7789 `BLK` pin through an NPN/MOSFET driver to an available ESP32 GPIO (e.g., GPIO 13) instead of hard-wiring 3.3V, enabling true 0–100% screen dimming and sleep-off. `[Feasibility: Requires additional components]`
- **Dependencies:** Existing ST7789 display

### DF-0432 — Custom 2-Layer DeskFlow Station Rev 2 PCB

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Design an integrated KiCad 2-layer carrier PCB eliminating jumper wires for ESP32-S3/WROOM, ST7789 header, 24-LED NeoPixel ring footprint, buzzer MOSFET, USB-C, and TP4056/LiPo charger. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** None

### DF-0433 — Migrate MCU to ESP32-S3-WROOM-1 (8 MB Flash / 8 MB PSRAM)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Upgrade from ESP32-WROOM-32 (4 MB flash, no PSRAM) to ESP32-S3 with Octal PSRAM so full-screen 240×320 RGB565 framebuffers, TLS certificates, album art decoding, and USB-OTG DFU fit effortlessly. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0432

### DF-0434 — Dedicated I2C Temperature, Humidity & CO2 Air-Quality Sensor (SHT40 / SCD41)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Add an I2C SHT40 or Sensirion SCD41 sensor on GPIO 21/22 (after reassigning `TFT_CS`) to actually implement room temperature, humidity, and CO2 ventilation alerts (fixing the missing sensor gap). `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0435 — BH1750 / VEML7700 Ambient Light Sensor for Auto-Brightness

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a tiny I2C BH1750 lux sensor on the front bezel to dim both the ST7789 backlight and WS2812B LED ring smoothly according to ambient room light. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0431, DF-0434

### DF-0436 — Rotary Encoder with Push Switch Replacing 3-Button Navigation

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add an EC11 quadrature rotary encoder + push button alongside `PLAY`/`BACK` keys for effortless scrolling through 18 views, 13 settings items, Spotify volume, and LED brightness. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0437 — Capacitive Touchscreen Display Upgrade (2.8" ST7789 + FT6336U / CST816S)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Upgrade the display module to an I2C capacitive-touch 240×320 or 320×480 IPS panel to enable tap-to-tick notes, swipe views, and on-screen math alarm keypads. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0433

### DF-0438 — Dedicated Hardware RTC (`DS3231` + Coin Cell) for Offline Timekeeping

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add an I2C DS3231 RTC with CR2032 backup battery so alarms, Pomodoro schedules, and clock faces remain accurate even across power cycles without Wi-Fi/NTP. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0434

### DF-0439 — I2S Amplifier (`MAX98357A`) + 3W Speaker Audio Upgrade

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Replace or supplement the piezoelectric buzzer (`GPIO 32`) with an I2S MAX98357A DAC/amp + 4Ω 3W speaker for polyphonic chimes, spoken TTS morning briefings, and lo-fi white noise. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0440 — USB-C PD Power Delivery & Dedicated Li-Po Fuel Gauge (`MAX17048`)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Replace raw ADC voltage-divider battery estimation (`PIN_BATTERY = 34`) with an I2C MAX17048 fuel gauge + USB-C charging IC (`BQ25895`/`TP4056` + load sharing) for exact SoC% and charging detection. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0441 — Dedicated NeoPixel Power Gate MOSFET (Zero Quiescent Sleep Draw)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Insert a high-side P-MOSFET switch controlling the 5V supply to the 24 WS2812B LEDs so turning the lamp off eliminates the ~24 mA idle quiescent current when on battery. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0442 — Hardware Power Slide Switch & USB-C ESD Protection

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add USBLC6-2SC6 ESD diodes on USB-C data lines, an inline battery cut-off switch, and a resettable PTC polyfuse for safe classroom/desk operation. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0443 — 3D-Printed Angled Desk Enclosure with Diffuser Ring (STEP/STL)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Design an open-source 25°-ergonomic 3D-printable enclosure featuring a frosted acrylic/PETG light diffuser for the 24-LED ring and hidden USB-C rear routing. `[Feasibility: Requires additional components]`
- **Dependencies:** None

### DF-0444 — Magnetic Pogo-Pin Expansion Bus for Modular Desk Add-Ons

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** ESP32
- **Description:** Expose 4-pin magnetic pogo pads (`3V3`, `GND`, `SDA`, `SCL`) on the side of the enclosure for snap-on sensor pods, macro keypads, or desk lamp arms. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432, DF-0443

### DF-0445 — 24 GHz mmWave Desk Presence & Posture Radar (`LD2410B`)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Integrate a UART/GPIO LD2410B mmWave radar sensor to detect seated desk presence accurately without camera privacy concerns, powering auto-wake screens and sit-time alerts. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0446 — I2S MEMS Microphone (`INMP441`) for Sound-Reactive & Noise Meter

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add an INMP441 digital microphone enabling room dB noise-level monitoring (library quiet alert) and local FFT audio visualizer LED modes without cloud audio streaming. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0447 — High-CRI Warm/Cool Dual-Channel COB Desk Lamp Driver

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Add two constant-current PWM LED driver channels (2700K + 6500K high-CRI >95 COB task light) separate from the decorative RGB NeoPixel ring for genuine eye-safe reading illumination. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0448 — PN532 / RC522 NFC Reader Module for Physical Study Cards

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Embed an I2C/SPI NFC reader under the station top bezel so tapping a subject NFC card (e.g., "Math", "Physics") starts a tagged Pomodoro or displays that subject's formula deck. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432, DF-0033

### DF-0449 — MicroSD Card Slot for Offline MIDI, Fonts & Screenshots

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Share the VSPI/HSPI bus (dedicated CS pin) with a MicroSD socket to store thousands of `.mid` songs, offline vocabulary decks, and high-res boot BMPs. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0450 — Ultrasonic ToF Distance Sensor (`VL53L0X`) for Slouch / Eye-Distance Alert

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Mount a front-facing VL53L0X laser time-of-flight sensor to detect when the student leans too close (<30 cm) to the desk/screen and flash a gentle posture warning. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0434

### DF-0451 — E-Paper Secondary Desk Companion Module (`2.9" / 4.2" EPD`)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** ESP32, Backend
- **Description:** Build an ultra-low-power battery-operated e-ink satellite tag (ESP32-C3 + EPD) displaying today's TKB, pinned sticky note, and countdowns for weeks per charge. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** None

### DF-0452 — 4-Key Mechanical Hot-Swap Macro Pad Module (USB HID + MQTT)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** ESP32, Windows, Linux, macOS
- **Description:** Add Cherry MX/Kailh hot-swap switches on an ESP32-S3 station acting simultaneously as DeskFlow station controls and a USB-HID macro pad (Mute Mic, Play/Pause, Start Focus, Pin Clipboard). `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0433

### DF-0453 — IR Blaster Transmitter (`GPIO` + 940nm LED) for Room AC/Fan Control

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Include an IR emitter transistor stage (`ESP32 RMT` peripheral) so DeskFlow can turn on a study fan or AC automatically before scheduled evening Focus sessions. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0454 — External WS2812B Desk-Edge Light Strip Expansion Header (JST-XH 3-Pin)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Break out `5V`, `GND`, and buffered data-out (`DOUT`) from the 24-LED ring to a rear JST connector to drive an external behind-monitor bias-light LED strip in sync. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0455 — Hardware Mute Toggle Switch for Buzzer & Notifications

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a physical side slide switch on the buzzer gate or dedicated GPIO so students in a library can physically verify mute state at a touch. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0456 — Vibration / Haptic Motor (`DRV2605L` / Coin ERM) for Silent Desk Alerts

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a small haptic coin motor inside the base for silent tactile desk taps when buzzer mute is active during exams or late-night study. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0457 — USB-C Dual-Role Data Bridge for Offline PC Telemetry

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Windows, Linux, macOS
- **Description:** Stream PC CPU/RAM/Spotify data directly over USB CDC Serial from desktop clients to the station when Wi-Fi is restricted or on campus captive portals. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing USB Serial on ESP32

### DF-0458 — Larger 3.5" 480×320 SPI/Parallel Display Option (ESP32-S3)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Offer an alternate "DeskFlow Pro" 3.5" 480×320 IPS variant driven by ESP32-S3 8-bit/16-bit LCD interface for multi-column TKB + Calendar split views. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0433

### DF-0459 — Qi / Qi2 Wireless Phone Charging Pad Integrated Into Station Base

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** ESP32, Android
- **Description:** Integrate a standalone 15W Qi wireless charger coil in the angled desk base with a hall/coil-active sense pin so placing the phone down triggers Focus Mode automatically. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0443

### DF-0460 — Hardware Watchdog Supervisor IC (`TPL5010` / External Reset)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add an external low-power hardware watchdog IC to recover reliably from extreme brownout or Wi-Fi radio lockups in long-running unattended deployments. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0461 — Piezo Knock / Tap Sensor for Snooze or Screen Wake

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Wire a tiny piezo disc or MEMS accelerometer (`LIS3DH`) to detect a double-tap on the desk enclosure to toggle the lamp or wake the screen. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0462 — External High-Gain PCB / IPEX Wi-Fi Antenna Option

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Use an `ESP32-WROOM-32U` / `ESP32-S3-WROOM-1U` IPEX connector variant inside metal-accented desks or dorm rooms with weak Wi-Fi RSSI. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0463 — Level-Shifter (`74AHCT125`) on WS2812B Data Line (`GPIO 2`)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a 3.3V-to-5V logic level shifter on `LED_PIN` plus a 330Ω series resistor and 1000µF decoupling cap to eliminate WS2812B first-LED flicker and GPIO2 boot-strap conflicts. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0464 — Move `LED_PIN` Off Strapping Pin GPIO 2 in Rev 2 PCB

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Reassign `LED_PIN` away from `GPIO 2` (which is an ESP32 boot strapping / onboard LED pin) to a clean non-strapping GPIO (e.g., GPIO 25 or GPIO 16) in Rev 2 hardware. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432, DF-0463

### DF-0465 — Built-In 18650 / 3000mAh Li-Po Battery Tray with Thermal NTC

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Design an enclosure battery bay with JST-PH connector and 10kΩ NTC thermistor connected to the charger IC for safe unattended desk charging. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0440, DF-0443

### DF-0466 — Hardware Status LEDs for Charging / Wi-Fi / Power Rails

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add subtle rear-facing SMD indicator LEDs (Charging Amber, Charged Green, 3V3 Power) so battery state is visible even when the TFT is off. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

### DF-0467 — Motorized / Servo Physical "Do Not Disturb" Flag Indicator

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Drive a micro SG90 servo or magnetic flip-dot badge on an expansion port that raises a physical "STUDYING" flag during active Deep Work sessions. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0444

### DF-0468 — Thermal Printer Receipt Output for Daily Study Plan & Sticky Notes

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Backend
- **Description:** Connect a 58mm TTL serial thermal printer over UART2 to print daily TKB checklists, morning briefings, and Pomodoro completion receipts physically. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0469 — PoE / Ethernet Wired Desk Dock Variant (`W5500` / `ESP32-POE`)

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Offer an Ethernet-enabled station variant for campus dorms or enterprise networks where Wi-Fi IoT devices are blocked by 802.1X portals. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** None

### DF-0470 — Matte Anti-Glare Glass Front Lens & Magnetic Bezel

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add a snap-on magnetic bezel with an etched anti-glare acrylic/glass window covering the ST7789 panel to reduce overhead desk lamp reflections. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0443

### DF-0471 — Dedicated Analog Potentiometer Dimmer Knob

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Connect a compact slide or rotary potentiometer to an ADC1 pin (`GPIO 35`) for instant analog LED ring brightness control even before boot finishes. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0472 — Ultrasonic Mist / Aroma Diffuser Relay Trigger

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Expose an opto-isolated 5V relay/MOSFET output to pulse a desktop USB aroma diffuser for 10 minutes at the start of Focus Mode. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0444

### DF-0473 — ESP-NOW Local Mesh Bridge for Secondary Desk Accessories

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Use ESP-NOW peer-to-peer packets from the main DeskFlow station to control remote room smart bulbs or door-mounted "In Focus" e-ink signs without Wi-Fi router hops. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0451

### DF-0474 — Hardware Acoustic Foam & Resonator Chamber for Buzzer

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Design an acoustic Helmholtz cavity behind the buzzer mount in the 3D-printed enclosure to improve lower-frequency clarity for `melody.h` and `alarm_tune.cpp`. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0443

### DF-0475 — Open-Source KiCad BOM, Gerber, and Assembly Guide in Repo

- **Category:** Hardware Redesign, PCB & Expansion Modules
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a `/hardware/` directory containing verified schematics, KiCad project files, pinout diagrams, and a JLCPCB-ready BOM for community builders. `[Feasibility: Requires PCB redesign]`
- **Dependencies:** DF-0432

---

## 12. Smart Lighting & WS2812B LED Effects

### DF-0476 — Smooth Gamma-Corrected Color Transitions Between Modes

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Apply CIE 1931 / gamma-2.2 lookup tables and 300ms cross-fade interpolation in `updateLampLed()` so brightness and color changes look silky at low dimming levels. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateLampLed()` in `khkt.ino`

### DF-0477 — Accurate Blackbody Kelvin Curve (1800K Candle – 6500K Daylight)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Replace the linear Kelvin approximation (`handleMenuNext` lines 4690–4691) with Tanner Helland's accurate Kelvin-to-RGB formula and expose a Kelvin slider on all apps. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MENU_LED_KELVIN` in `khkt.ino`

### DF-0478 — Per-LED Custom Segment Painting (24-Segment Studio)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Let users paint individual colors onto each of the 24 NeoPixels (or mirrored quadrants) in a circular ring editor and save custom static/rotating palettes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `NUM_LEDS = 24`

### DF-0479 — Clock Ring Mode Enhancement (Hour = Amber, Minute = Cyan, Second = Sweep)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Refine the `"clock"` LED effect (`LED_EFFECT_IDS[6]`) so hour, minute, and smoothly interpolated second markers blend additively around the 24-LED ring. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `"clock"` effect in `khkt.ino`

### DF-0480 — Focus Phase LED Color Coding Profile

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Allow configuring distinct LED presets for `WORK` (e.g., calm cool white/blue), `BREAK` (emerald green), and `EXPIRED_LOCKED` (amber/red pulse). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `focusPhase` sync

### DF-0481 — Spotify BPM Beat-Reactive Pulse Refinement

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android
- **Description:** Sync subtle brightness/hue ripples on the 24-LED ring to real track tempo (BPM) metadata pushed alongside `spotify_update` when `/api/app/control/lamp/bpm-sync` is enabled. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `setBpmSync`, `spotify_update`

### DF-0482 — Aurora Borealis & Ocean Wave Multi-Hue Shaders

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Add Perlin-like sine-interference `"aurora"` and `"ocean"` animated presets to `LED_EFFECT_IDS` for relaxing background study ambiance. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateLedEffects()` in `khkt.ino`

### DF-0483 — Weather-Reactive Ambient Lighting Preset

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Add a `"weather"` LED mode mapping sunny skies to warm gold, overcast to soft silver-blue, rain to gentle falling blue droplets, and storms to occasional soft flashes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `deskflow/weather`

### DF-0484 — PC CPU/RAM Load Dual-Arc Gauge on LED Ring

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Split the 24-LED ring into two 12-LED arcs visualizing live laptop CPU% (left) and RAM% (right) from green to red during `stats` view. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `srvStats.lp_cpu`, `srvStats.lp_ram`

### DF-0485 — Custom Gradient Palette Library (Sunset, Cyber, Matcha, Mocha)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Bundle 12 curated dual-hex gradient presets (matching `tokens.json` warm gold/cyan aesthetics) accessible across all clients. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `lampColor`, `lampColor2`, `ledGradientMode`

### DF-0486 — Nightlight Auto-Fade Timer (15m / 30m / 60m)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Gradually dim warm amber LEDs from current brightness down to 0% over 15–60 minutes as a bedtime reading fade-out timer. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `ledBrightness`, `ledState`

### DF-0487 — Notification Priority Edge-Flash Patterns

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Support non-destructive LED overlay flashes (`webhook_flash`) that pulse 2 times and cleanly resume the prior lamp color/effect afterward. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `webhook_flash` in `khkt.ino`

### DF-0488 — Minimum Brightness Floor (1% Ultra-Dim Mode)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Use dithering or selective pixel lighting (e.g., lighting every 4th LED at lowest PWM value) so `1%–5%` brightness is genuinely dim in pitch-dark bedrooms. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `ledBrightness`

### DF-0489 — Sync Hardware `led_effect`, `led_speed`, & `led_kelvin` Back to Server

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Include `led_effect`, `led_speed`, `led_color`, `led_rgb`, and `led_kelvin` in `publishHardwareSettingsUpdate()` so changes made on the ESP32 physical menu reflect immediately in apps. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `publishHardwareSettingsUpdate()` in `khkt.ino`

### DF-0490 — Home Assistant / WLED UDP Realtime Sync Bridge

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Accept optional WLED-compatible UDP DDP/DRGB packets on the local LAN so external light controllers or SignalRGB/Hyperion can drive the 24-LED ring at 60fps. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing Wi-Fi + `Adafruit_NeoPixel`

### DF-0491 — Power-Limit Current Clamp for USB Port Safety

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Cap combined RGB channel sum across all 24 NeoPixels in `updateLampLed()` / `updateLedEffects()` to stay under a configurable mA budget (e.g., 450 mA on laptop USB ports) preventing voltage-drop resets. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `NUM_LEDS = 24`

### DF-0492 — Countdown Urgency Color Shift on LED Ring

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Optionally shift an accent quadrant of the ring toward amber/red during the final 5 minutes of a Pomodoro or Focus session. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `focusRemainingSeconds`

### DF-0493 — Pomodoro Breathing Pacer (4-7-8 Relax Breathing Light)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Guide 4-second inhale (expand cyan ring), 7-second hold, and 8-second exhale (fade warm blue) during break mindfulness exercises. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0031

### DF-0494 — Circadian Task Lighting Auto-Curve

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Shift white task-lamp Kelvin automatically across the day (5500K crisp morning -> 4500K neutral afternoon -> 3000K warm evening -> 2400K bedtime). `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0477, Existing NTP time

### DF-0495 — Two-Way Direction & Rotation Toggle for Chase/Rainbow Effects

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Let users reverse spin direction (clockwise/counter-clockwise) and adjust trail tail length for `chase` and `rainbow` ring animations. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateLedEffects()`

### DF-0496 — Morse Code Visual LED Flashlight Mirror

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Flash the 24-LED ring synchronized with `updateMorsePlayback()` dots and dashes so Morse messages are readable silently without the buzzer. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateMorsePlayback()` in `khkt.ino`

### DF-0497 — Favorite Lighting Scene Slots (Quick-Recall 1–4)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Save 4 favorite lighting combinations (color, effect, brightness, speed, Kelvin) for one-tap switching from widgets, MenuBarExtra, and ESP32 menu. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing LED NVS state

### DF-0498 — Flicker-Free FastLED / RMT Peripheral Driver Option

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Ensure NeoPixel updates use the ESP32 RMT hardware peripheral (`rmt_write_items` / ESP32 Arduino RMT) instead of interrupt-disabling bit-banging so Wi-Fi/SPI never glitches LEDs. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `Adafruit_NeoPixel`

### DF-0499 — "Candle / Fireplace Study" Flicker Tuning

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Refine the `"fire"` (`LỬA TRẠI`) effect in `khkt.ino` with warm amber-orange randomness bounded to gentle brightness variance so it doesn't distract peripherals while reading. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `"fire"` effect in `khkt.ino`

### DF-0500 — Smooth Power-On Wipe & Power-Off Fade Animation

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Animate a 400ms radial fill wipe when turning the LED ring on and a soft fade-out when turning it off instead of abrupt snap switching. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `updateLampLed()`

### DF-0501 — Night-Mode LED Brightness Cap Preference

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Set an automatic maximum LED brightness ceiling (e.g., 25%) during scheduled night hours even if daytime brightness was 100%. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `darkModeSetting`, `ledBrightness`

### DF-0502 — LED Status Indicator Mode ("Subtle Corner Dot")

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Light only 1–2 bottom NeoPixels softly when the main desk lamp is "off" to indicate Focus active, alarm armed, or unread sticky note silently. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `NUM_LEDS = 24`

### DF-0503 — Custom Color Temperature Presets ("Study 5000K", "Read 3500K", "Sleep 2400K")

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Provide one-tap named lighting presets in every client matching the ESP32 `MENU_LED_KELVIN` range without requiring manual hex entry. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0477

### DF-0504 — LED Rainbow Speed & Saturation Control

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Add a pastel/saturation slider alongside speed (`ledSpeed`) so rainbow effects can be soft pastel instead of full-saturation neon. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `wheelRgb()` in `khkt.ino`

### DF-0505 — Multi-Color Split Halo (Top Warm White + Bottom Accent)

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Split the 24-LED ring into a bright warm-white upper desk task arc and a subtle colored lower mood arc simultaneously. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `strip` in `khkt.ino`

### DF-0506 — Morse & Pomodoro End Visual Strobe Safety Cap

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Add a photosensitivity-safe "Gentle Pulse Only" mode replacing rapid red alarm strobes and police flashes with slow sine-wave pulsing. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `isAlarmActive` strobe, `LED_EFFECT_IDS`

### DF-0507 — Live LED Ring Preview Canvas in Desktop & Mobile Apps

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Render an animated 24-LED circular ring preview inside the LED Control screen mirroring the active solid/gradient/effect before or while sending to ESP32.
- **Dependencies:** Existing Station control pages

### DF-0508 — Per-View Automatic LED Color Themes

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Optionally bind gentle subtle ring colors to specific station views (e.g., Spotify green on `lyrics`/`vinyl`, cyan on `weather`, amber on `tkb`). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `srvStats.activeView`

### DF-0509 — Dual-Tone Gradient Rotation Animation

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Allow the two-color gradient (`lampColor` -> `lampColor2`) to rotate smoothly around the 24-LED ring at `ledSpeed`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `ledGradientMode`

### DF-0510 — Countdown Day-Progress Arc on LED Ring

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Light `N` of 24 LEDs proportional to current wake-day progress (e.g., 06:00 to 22:00) during `clock` view for peripheral time awareness. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `getLocalTime`

### DF-0511 — ESP32 Startup LED Color Memory Fix & Fade-In

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Ensure all LED settings (`ledState`, `ledEffect`, `ledRgbMode`, `ledGradientMode`, `ledKelvin`) load atomically from NVS on boot with a smooth 0-to-target ramp. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `setup()` NVS load in `khkt.ino`

### DF-0512 — Web Portal Live Interactive Color Wheel & Effect Tester

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Web
- **Description:** Add an HTML5 color picker, gradient second-color input, effect selector, and speed slider to the ESP32 local portal (`HTML_PAGE`). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `HTML_PAGE`, `/api/led` in `khkt.ino`

### DF-0513 — Battery-Safe Thermal Throttling for Full-White 100% LED

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Automatically step down full-white (`#FFFFFF`) 100% brightness slightly after 30 minutes on battery to prevent enclosure heat soak near Li-Po cells. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0491

### DF-0514 — MQTT Command Batching for Instant Multi-Property LED Scene Update

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Support a single `led_scene` payload on `deskflow/display` combining `state`, `hex`, `hex2`, `gradient`, `effect`, `speed`, `brightness`, and `kelvin` atomically. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `onMqttMessage` in `khkt.ino`

### DF-0515 — "Focus Flash" Subtle Breathing Cue at Halfway Mark

- **Category:** Smart Lighting & WS2812B LED Effects
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Perform a single calm 1-second cyan pulse on the LED ring at 50% Pomodoro completion as a silent progress landmark. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `focusRemainingSeconds`, `focusTotalSeconds`

---

## 13. Audio, Buzzer, MIDI & Morse Studio

### DF-0516 — Local Browser/App Audio Preview for Morse Code Studio

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Synthesize real-time square/sine sidetone audio directly through the phone or desktop speakers when testing Morse patterns before sending to the ESP32 buzzer.
- **Dependencies:** Existing `MorseCodeConverter`

### DF-0517 — Morse Code Listening Practice & Quiz Trainer

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Play randomized letters, numbers, or common Vietnamese/English words via ESP32 buzzer or local speakers and score the user's decoded answers with WPM speed progression.
- **Dependencies:** Existing Morse Studio, DF-0516

### DF-0518 — Tap-Key Straight-Key / Iambic Paddle Morse Input Mode

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Android
- **Description:** Let users tap `BTN_PLAY` on the ESP32 (or an on-screen telegraph key on Android) to input live dits/dahs decoded in real time to text on screen. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MorseCodeConverter`

### DF-0519 — Morse WPM Speed & Farnsworth Timing Mode

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Replace raw `unit_ms` guessing with standard Words-Per-Minute (5–30 WPM) plus optional Farnsworth character-spacing stretch for easier Morse learning.
- **Dependencies:** Existing `startMorsePlayback`, `/api/app/control/morse/play`

### DF-0520 — MIDI Multi-Track Selector & Tempo Override Before Upload

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Extend Android's `/api/app/control/melody/inspect` MIDI parser across desktop apps so users can preview tracks, select the best melody track (not just track 0), and adjust tempo/octave.
- **Dependencies:** Existing `/api/app/control/melody/inspect`

### DF-0521 — Local Polyphonic-to-Monophonic Arpeggio Fallback for Chords

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** When parsing MIDI chords in `melody.h` or the backend converter, automatically pick the highest melody voice or fast arpeggiate chord notes instead of dropping overlapping notes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `melody.h` `melodyParse()`

### DF-0522 — Buzzer PWM Duty Cycle Volume Control (`ledcWrite`)

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Replace Arduino `tone()` fixed 50% duty square waves in `khkt.ino`, `melody.h`, and `alarm_tune.cpp` with ESP32 `ledcAttach`/`ledcWrite` duty scaling for a software buzzer volume slider (10%–100%). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `BUZZER_PIN = 32`

### DF-0523 — Custom Buzzer Chirp Library for System Events

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Define distinct short non-blocking acoustic signatures (2-tone rising = Focus Start, 3-note chime = Break, low double-blip = Error, soft click = Navigation). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `alarm_tune.cpp` pattern

### DF-0524 — ESP32 Active Playback Progress Screen During MIDI Melody

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Display song title, note index progress bar, current pitch frequency (Hz), and a `[PLAY: Stop]` prompt on the ST7789 while `melodyPlaying` is active. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `melodyCurrentTitle`, `melodyIdx`, `melodyCount`

### DF-0525 — Offline Built-in Jukebox Library in ESP32 PROGMEM

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Bundle 6 compact classic MIDI/note-array jingles (Fur Elise excerpt, Nokia ringtone, Victory Fanfare, Gentle Lullaby) in `PROGMEM` playable offline from the Hardware Menu. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `SAMPLE_MELODY_MID` in `melody.h`

### DF-0526 — Desktop & Mobile RTTL / ABC / Text-Score Note Editor

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Allow typing or pasting simple RTTTL/note strings (e.g., `C5:4 D5:4 E5:2`) in addition to the tap Mini-Piano to compose and save custom DeskFlow buzzer tunes.
- **Dependencies:** Existing `playMelodyNotes`, `SavedMelodyAndMiniPianoCard`

### DF-0527 — Silent Visual-Only Morse Decoder View on ESP32

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Render incoming `morse_play` patterns as scrolling `.` / `-` blocks and decoded letters across the ST7789 screen while flashing the LED ring. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `startMorsePlayback` in `khkt.ino`

### DF-0528 — MIDI Playback Loop & Queue Mode

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Allow queuing 2–5 saved melodies or toggling single-track repeat from the Melody Library UI.
- **Dependencies:** Existing `/api/app/control/melody/library`

### DF-0529 — ESP32 Buzzer Quiet Hours Auto-Mute Schedule

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Automatically mute non-alarm buzzer beeps (`navBeepEnabled`, notifications, hourly chimes) between configurable quiet hours (e.g., 22:00–06:30) while still allowing math alarms to sound. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `buzzerEnabled`, `isAlarmActive`

### DF-0530 — Audio Tone Generator & Frequency Calibration Tool

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Add a piezo-resonator sweep tester (400 Hz–4000 Hz) in Hardware Settings to find the loudest and clearest resonant frequency of the user's specific buzzer capsule. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MORSE_TEST_FREQ` in `khkt.ino`

### DF-0531 — Morse Code Flash-Card Cheat Sheet Screen on ESP32

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a compact A–Z / 0–9 Morse lookup page in the ESP32 Formulas/Reference view for quick offline reference. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawFormulasView` in `extra_views.h`

### DF-0532 — MIDI Note Count Increase via Streaming / Heap Buffer

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Dynamically allocate `melodyNotes` (or stream chunks from LittleFS/MQTT) up to 2,048 notes when playback starts instead of permanently reserving 2 KB static BSS for `MELODY_MAX_NOTES = 512`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `melody.h`, DF-0422

### DF-0533 — Desktop Local MIDI File Synth Preview

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Preview `.mid` or saved note melodies using a lightweight monophonic square-wave synthesizer on desktop speakers before flashing/sending to ESP32.
- **Dependencies:** DF-0267, DF-0323, DF-0362

### DF-0534 — Custom Alarm Tune Builder in App UI

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users design a custom looping 8–18 note `AlarmTuneNote` motif in the app and assign it as their signature wake-up alarm tune.
- **Dependencies:** Existing `alarm_tune.cpp`, `/api/app/control/melody/library`

### DF-0535 — Vietnamese Tone-Mark Extended Morse Encoding Mode (Telex Suffix)

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Offer an optional lossless Telex-style mode in `MorseCodeConverter` (e.g., `đ -> dd`, `á -> as`) alongside the current lossy diacritic stripping so Vietnamese texts round-trip accurately.
- **Dependencies:** Existing `MorseCodeConverter`

### DF-0536 — Buzzer Test Safety Auto-Stop Timeout

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Clamp `triggerBuzz` / `triggerBuzzTone` / `morse_play` durations safely (max 5,000 ms for single buzz) and ensure `noTone` + pin HIGH/idle state always leaves passive buzzers drawing zero DC standby current. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stopBuzzer()` in `khkt.ino`

### DF-0537 — Interactive Morse Chat Relay Between Paired Devices & ESP32

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Let study partners send quick playful Morse nudges ("BREAK?", "DONE!") that briefly display and tap out quietly on a paired desk station.
- **Dependencies:** Existing Morse API

### DF-0538 — Spoken TTS Alert Preview on Desktop & Mobile (Zero Hardware Audio Needed)

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Speak timer transitions and incoming notification summaries softly via OS speech synthesis when studying with headphones on.
- **Dependencies:** DF-0107

### DF-0539 — MIDI File Metadata & Duration Estimator on Upload

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Show exact parsed track count, note count, BPM, and estimated playback seconds from `/melody/inspect` before adding a `.mid` file to the library.
- **Dependencies:** Existing `/api/app/control/melody/inspect`

### DF-0540 — Ambient Brown/Pink Noise Generator on Upgraded I2S Hardware

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Synthesize real-time LFSR pink/brown noise directly on ESP32 I2S DMA (`MAX98357A`) for distraction-free study audio with zero SD card files required. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0439

### DF-0541 — Custom Pomodoro Tick-Tock Sound Styles (Woodblock, Bell, Waterdrop)

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Play crisp synthesized micro-chimes on desktop/mobile speakers at Pomodoro start, halfway, and completion transitions.
- **Dependencies:** DF-0538

### DF-0542 — Buzzer Melody Share Links / QR Codes

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Encode compact Mini-Piano note arrays (`[freq, dur]`) into shareable `deskflow://melody?...` links or QR codes for friends to import.
- **Dependencies:** Existing Mini-Piano library

### DF-0543 — Morse Prosign Support (`<AR>`, `<SK>`, `<SOS>`, `<BT>`)

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Add standard ITU procedural signals without inter-character gaps (`SOS`, `AR`, `BT`, `SK`) in `MorseCodeConverter` for amateur radio / STEM club use.
- **Dependencies:** Existing `MorseCodeConverter`

### DF-0544 — Synchronized LED Beat Pulse During MIDI Playback

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Pulse the 24 WS2812B LEDs smoothly in pitch-mapped hues (low bass = warm purple/red, high treble = cyan/gold) while `melodyUpdate()` plays notes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `melody.h`, `NeoPixel`

### DF-0545 — ESP32 Buzzer Polarity / Active-vs-Passive Driver Mode Setting

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a Hardware Menu option (`Active HIGH` vs `Active LOW` / `Passive PWM` vs `Active DC`) so community builders with different buzzer modules avoid inverted idle humming. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `alarm_tune.cpp` line 40 (`digitalWrite(BUZZER_PIN, HIGH)`)

### DF-0546 — Desktop Keyboard Piano Input for Mini-Piano Studio

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Map home-row keys (`A S D F G H J K`) to C4–C5 piano notes when composing buzzer melodies on desktop apps.
- **Dependencies:** DF-0267, DF-0323, DF-0362

### DF-0547 — Audio Cue for Focus Unlock Success & Failure

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Trigger a short celebratory ascending triad on ESP32 when a math unlock challenge passes and a low double-buzz on wrong answer. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `/api/focus/verify`

### DF-0548 — Morse Playback Pause & Repeat Loop Toggle

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Allow looping a Morse practice phrase N times with a 2-second pause between repetitions.
- **Dependencies:** Existing `startMorsePlayback`

### DF-0549 — WAV/MP3 Voice Memo Playback on I2S Station Upgrade

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Android, Backend
- **Description:** Allow recording a 10-second voice reminder on Android and streaming compressed audio to an I2S-upgraded ESP32 station alarm. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0439

### DF-0550 — Real-Time Sound Level Decibel Calibration for Classroom/Library Mode

- **Category:** Audio, Buzzer, MIDI & Morse Studio
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Display live SPL dB bar and flash amber/red on the LED ring if desk noise exceeds 55 dB on stations equipped with an `INMP441` microphone. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0446

---

## 14. Notes, Flashcards & Knowledge Management

### DF-0551 — Built-In Spaced-Repetition Flashcard Engine (SM-2)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Add full front/back flashcard decks with SM-2 interval scheduling (`Again`, `Hard`, `Good`, `Easy`) reviewable in-app and via ESP32 `PREV`/`PLAY`/`NEXT`.
- **Dependencies:** Existing Notes infrastructure

### DF-0552 — Sticky Note Editing (`PUT /api/app/control/notes/{id}`) & Color Sync

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow editing existing sticky notes and updating their color badge in place instead of requiring delete-and-recreate.
- **Dependencies:** Existing `/api/app/control/notes`

### DF-0553 — Rich Sticky Note Color Categories & Filter Chips

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Expose color presets (`Yellow=Reminder`, `Cyan=Formula`, `Green=Done`, `Red=Urgent`, `Purple=Idea`) across all 4 clients and render matching border accents on ESP32 `notes` view.
- **Dependencies:** Existing `NoteItem.color`

### DF-0554 — Markdown & KaTeX Math Rendering in Notes Preview

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Support checklists (`- [ ]`), bold/code spans, and math formulas in app note cards while sending clean plain-text strips to the 240×320 ESP32 screen.
- **Dependencies:** Existing Notes screens

### DF-0555 — Interactive To-Do Checkboxes Inside Sticky Notes

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Support checkable `- [ ]` task items synced across devices and checkable from Android widgets and ESP32 `PLAY` button.
- **Dependencies:** DF-0389, Existing `/api/app/control/notes`

### DF-0556 — Full-Text Search & Tag Filtering Across Notes

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add instant search bar and `#tag` chips above the Sticky Notes list on all 4 client platforms.
- **Dependencies:** Existing Notes API

### DF-0557 — Note Pin Rotation Carousel on ESP32 (Auto-Cycle Multiple Pinned Notes)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Allow pinning up to 3–5 priority notes to a rotating ESP32 carousel that switches every 30 seconds or on button press. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stationNotes[]` in `khkt.ino`

### DF-0558 — Quick Scratchpad Drawer Accessible From Any Tab

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Provide a collapsible quick-capture bar/drawer so users can jot down a thought during a Focus session without losing their place on Dashboard or Timetable.
- **Dependencies:** Existing Notes API

### DF-0559 — Note Archive & Soft-Delete Trash Bin (30-Day Recovery)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Move deleted notes into a recoverable 30-day archive instead of immediate permanent deletion, with an "Undo" toast right after delete.
- **Dependencies:** Existing `DELETE /api/app/control/notes/{id}`

### DF-0560 — Pinned Note Character-Length Live Preview for ESP32 Screen

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show a live 240×320 preview box with line-wrapping and truncation indicator while typing a Sticky Note so users know exactly how it fits on the physical TFT.
- **Dependencies:** Existing OLED Simulator views

### DF-0561 — Custom Subject Formula Sheet Builder Synced to ESP32

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Let students create and edit custom Math, Physics, Chemistry, and Code cheat-sheet cards in-app and sync them directly to the ESP32 `formulas` view. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawFormulasView` in `extra_views.h`

### DF-0562 — Irregular Verbs & Grammar Reference Deck

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Add an optional searchable English Irregular Verbs (`V1 / V2 / V3`) and key grammar structure tab inside Notes/Study Reference and ESP32 `formulas`. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0561

### DF-0563 — Pomodoro Session Study Logbook Auto-Linked to Notes

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow attaching brief session completion notes ("Finished Ch. 4 exercises 1–10") linked automatically to the active subject note or Focus history entry.
- **Dependencies:** Existing Focus History, Notes API

### DF-0564 — Import/Export Markdown Notes Folder (Obsidian Vault Compatible)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Sync or export DeskFlow sticky notes and study summaries as standard `.md` files with YAML frontmatter for Obsidian and Logseq users.
- **Dependencies:** Existing Notes API

### DF-0565 — Dual-Language Flashcard Audio & Auto-Advance Mode

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Hands-free flashcard review mode that reads Question -> pauses 4s -> reveals & reads Answer while user commutes or stretches during breaks.
- **Dependencies:** DF-0107, DF-0551

### DF-0566 — Exam Mistake Notebook ("Error Log")

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Dedicated study template for logging practice-test mistakes with Subject, Root Cause (concept gap vs. careless math), and scheduled 3-day/7-day re-test reminders.
- **Dependencies:** DF-0551

### DF-0567 — Knowledge Graph / Tag Co-Occurrence Mini-Map

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows, Linux, macOS
- **Description:** Visualize connections between `#subject` tags, notes, flashcards, and countdown exams on desktop screens.
- **Dependencies:** DF-0556

### DF-0568 — Quick Note Templates (Cornell Notes, Feynman Sheet, Daily Top-3)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Provide one-click note starter templates so students can structure revision notes quickly without blank-page friction.
- **Dependencies:** Existing Notes creation UI

### DF-0569 — Pin Specific Note to ESP32 with Custom Expiry Alarm

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend, ESP32
- **Description:** Attach an optional due time to a pinned Sticky Note so the ESP32 chimes once and highlights the card in amber when due.
- **Dependencies:** Existing `pinNote`, `notif_ticker`

### DF-0570 — Collaborative Shared Study Deck Link (Read-Only Export)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, Web
- **Description:** Generate a shareable link or JSON bundle for a flashcard deck or formula sheet so classmates can import it into their DeskFlow station.
- **Dependencies:** DF-0551, DF-0561

### DF-0571 — Note Version History (Last 10 Revisions)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Store edit snapshots whenever a sticky note or study summary is modified so accidental overwrites can be rolled back cleanly.
- **Dependencies:** DF-0552

### DF-0572 — Image & Diagram Attachment Support in Study Notes

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Attach cropped textbook figures or whiteboard photos to app-side study notes (while keeping text-only summaries synced to ESP32).
- **Dependencies:** Existing Notes API

### DF-0573 — Pin Top Priority Note Directly onto Desktop HUD & Android Widget

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Display the currently pinned ESP32 Sticky Note right on the home screen widget and desktop mini-HUD so both PC and station show the same active focus cue.
- **Dependencies:** Existing `active_note_id`, DF-0035, DF-0218

### DF-0574 — Flashcard Mastery Progress Bar per Exam Countdown

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Link a flashcard deck to an Exam Countdown to track `% cards mastered` alongside `days_left` until the exam.
- **Dependencies:** DF-0551, Existing Countdowns

### DF-0575 — Cloze Deletion ("Fill-in-the-Blank") Flashcard Support

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Support `{{c1::answer}}` cloze syntax in flashcards for rapid definition, reaction equation, and code syntax drills.
- **Dependencies:** DF-0551

### DF-0576 — Quick Citation & Source Link Field on Study Notes

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Store an optional clickable URL or textbook page reference (`p. 142`) on notes for instant jumping back to lecture slides.
- **Dependencies:** Existing Notes API

### DF-0577 — Sticky Note Priority Sorting & Manual Pin Order

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users sort notes by Pinned, Priority, Color, Updated Date, or Custom Order across all clients.
- **Dependencies:** Existing `/api/app/control/notes`

### DF-0578 — Bulk Note Selection & Batch Delete / Archive / Export

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Allow multi-selecting notes in the list to archive, tag, or export cleanly after finishing a semester.
- **Dependencies:** Existing Notes UI

### DF-0579 — Flashcard Review Streak & Daily Card Goal

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Track daily reviewed flashcards (e.g., target 30 cards/day) alongside Focus time on the unified Dashboard.
- **Dependencies:** DF-0551

### DF-0580 — LaTeX Formula Preview Renderer on ESP32 (Pre-Rasterized Bitmap)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Backend, ESP32
- **Description:** Have the backend render complex LaTeX integrals/chemistry structures into compact 1-bit 200×64 bitmaps pushed to ESP32 `formulas` view so equations look textbook-grade. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `extra_views.h`

### DF-0581 — Offline Note Draft Sync Queue

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Save newly created or edited notes locally when offline with a `"Pending sync"` badge and commit via `POST /api/app/control/notes` automatically once connectivity returns.
- **Dependencies:** Existing Notes API, DF-0235

### DF-0582 — Voice Note Transcription Attachment

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, macOS, Windows, Linux
- **Description:** Record brief spoken study thoughts and save both the transcript text and optional audio snippet in local note storage.
- **Dependencies:** DF-0160

### DF-0583 — Reading List & Textbook Chapter Progress Tracker

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Track current page / total pages (`pp. 120/340`) for study books or PDFs with progress bars and estimated Focus hours remaining.
- **Dependencies:** DF-0053

### DF-0584 — Keyboard-First Flashcard Review Mode (`Space` Flip, `1-4` Grade)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Support Anki-style zero-mouse keyboard shortcuts (`Space` to flip, `1/2/3/4` to rate recall) in desktop flashcard sessions.
- **Dependencies:** DF-0551

### DF-0585 — Automatic "Tomorrow's Gear" Checklist Derived from TKB

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Auto-generate a checkable nightly packing checklist at 20:00 based on `tomorrow`'s TKB subjects (e.g., Compass for Geometry, Lab Coat, PE uniform).
- **Dependencies:** Existing `/api/app/control/timetable/today`

### DF-0586 — Quick Note Pin from System Clipboard History

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Offer a "Paste & Pin to ESP32" one-click button inside the Quick Menu/Tray to push copied equations or tracking codes directly onto the desk display.
- **Dependencies:** Existing `pinNote`

### DF-0587 — Smart Duplicate-Note Merger & Cleanup Suggestion

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Detect near-identical sticky notes and offer one-click merge/cleanup to keep the 10-note ESP32 buffer tidy.
- **Dependencies:** Existing `MAX_STATION_NOTES = 10`

### DF-0588 — Study Session Bookmarking ("Pick Up Where I Left Off")

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Auto-save a single-line breadcrumb note at the end of a Focus session (`"Resume at Problem 14, p. 88"`) and surface it on the next session start.
- **Dependencies:** DF-0017

### DF-0589 — Custom Formula Quiz Mode on ESP32 (`PLAY` Reveal)

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a self-test toggle inside `drawFormulasView()` that hides the right-hand formula body until `PLAY` is pressed for active recall at the desk. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawFormulasView` in `extra_views.h`

### DF-0590 — Unified Global Search Across Notes, Countdowns, Calendar & TKB

- **Category:** Notes, Flashcards & Knowledge Management
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Provide a universal search bar returning matching sticky notes, exam countdowns, calendar events, and timetable classes in one unified list.
- **Dependencies:** Existing Notes, Countdowns, Calendar, TKB models

---

## 15. Timetable (TKB), Calendar & Exam Countdowns

### DF-0591 — Interactive Weekly Timetable Grid Editor Across All Platforms

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Let users view and edit the full Mon–Sat/Sun weekly TKB schedule, lesson times, rooms, and uniforms directly in all 4 apps instead of relying solely on Excel upload or Discord.
- **Dependencies:** Existing `/api/app/control/timetable/today`

### DF-0592 — Desktop Excel Timetable Upload Parity (`Win / Linux / macOS`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Wire `/api/app/control/timetable/upload-excel` file upload buttons into Windows, Linux, and macOS Timetable tabs for parity with Android.
- **Dependencies:** Existing `/api/app/control/timetable/upload-excel`

### DF-0593 — Live Current-Lesson & Break Countdown Banner Across Clients

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Display the ESP32's live TKB status (`live_label`, `live_subject`, `live_mins_left`, `mins_to_dismissal`) as a live progress banner on all desktop and mobile Timetable screens.
- **Dependencies:** Existing TKB live fields in `khkt.ino`

### DF-0594 — Uniform Reminder Schedule & Night-Before Push Alert

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Highlight tomorrow's `dp_sang` / `dp_chieu` uniform distinctly starting at 20:00 and send a gentle reminder alert for PE / special uniform days.
- **Dependencies:** Existing TKB `dp_sang`, `dp_chieu`

### DF-0595 — Multi-Term / Semester Timetable Profiles (HK1 / HK2 / Summer)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Store multiple named timetable presets (Semester 1, Semester 2, Extra Tutoring) and switch active schedules cleanly without overwriting historical stats.
- **Dependencies:** Existing TKB API

### DF-0596 — Class Substitute / Canceled Period One-Day Override

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow marking a specific lesson today as canceled, swapped, or room-changed without permanently altering the recurring weekly TKB template.
- **Dependencies:** DF-0591

### DF-0597 — Google Calendar Event Edit (`PUT/PATCH`) Support

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow editing an existing Google Calendar event's title, date/time, location, and description instead of only creating or deleting events.
- **Dependencies:** Existing `/api/app/calendar/events`

### DF-0598 — Multiple Google Calendar Overlay & Color Coding

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow toggling visibility of multiple selected Google Calendars simultaneously (Classes, Personal, Deadlines, Birthdays) with distinct color dots on apps and ESP32.
- **Dependencies:** Existing `calendars[]` in `CalendarStatus`

### DF-0599 — Google Calendar Event Push / Webhook Incremental Sync

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Backend
- **Description:** Use Google Calendar API `watch` webhooks or `syncToken` incremental polling on the backend so calendar changes reflect on ESP32 `sync_calendar` within seconds.
- **Dependencies:** Existing `/api/app/calendar/sync`

### DF-0600 — Countdown Editing, Category Icons & Milestone Sub-Markers

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Allow editing existing Exam Countdowns (`target_date`, `name`), assigning icons (Exam, Contest, Trip, Project), and marking 30d/7d/1d milestones.
- **Dependencies:** Existing `/api/app/control/countdowns`

### DF-0601 — Exact Hours/Minutes Countdown Mode for Imminent Exams (`< 24h`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Automatically switch Exam Countdowns from `"N days left"` to live `"HHh MMm"` precision on apps and ESP32 `countdown` view during the final 24 hours.
- **Dependencies:** Existing Countdowns API

### DF-0602 — Unpin Exam Countdown Endpoint & UI Control (`POST /countdowns/unpin`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend, ESP32
- **Description:** Add an explicit unpin countdown API and UI button matching `/api/app/control/notes/unpin` (currently ESP32 supports `clear_countdown` over MQTT, but clients lack unpin symmetry).
- **Dependencies:** Existing `/api/app/control/countdowns`, `khkt.ino` `clear_countdown`

### DF-0603 — Multiple Pinned Countdowns Carousel on ESP32

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Allow cycling through all synced `stationCountdowns[]` with `PREV`/`NEXT` and displaying the top 2 pinned deadlines simultaneously on the ESP32 countdown card. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stationCountdowns[]` in `khkt.ino`

### DF-0604 — School Bell Schedule Profile Configuration (Period Start/End Times)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Let users customize exact period bell start/end times (`Tiết 1: 07:15–08:00`, recess windows) so `live_mins_left` and `mins_to_dismissal` match any school or university.
- **Dependencies:** Existing TKB API

### DF-0605 — iCal / `.ics` File Import & Export for Offline Timetables

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Export DeskFlow TKB + Exam Countdowns as a standard `.ics` calendar feed or import university `.ics` schedules alongside Google Calendar.
- **Dependencies:** Existing Calendar iCal support

### DF-0606 — Assignment & Homework Due-Date Tracker Linked to Subjects

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Track upcoming homework deadlines per TKB subject with completion checkboxes and automatic prioritization on Dashboard.
- **Dependencies:** Existing TKB & Countdowns

### DF-0607 — Recurring Google Calendar Event Creation (`RRULE`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add weekly/monthly recurrence selectors when creating events via `/api/app/calendar/events` (tutoring sessions, club meetings, exam prep blocks).
- **Dependencies:** Existing `/api/app/calendar/events`

### DF-0608 — Google Calendar Attendee & Video-Link ("Join Meet") Quick Button

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Parse Google Meet / Zoom links from event `location`/`description` and show a 1-click "Join Meeting" button on event cards 10 minutes before start.
- **Dependencies:** Existing `CalendarEventItem`

### DF-0609 — Vietnamese National Holidays & Lunar Festival Calendar Overlay

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Overlay Vietnamese public holidays (Tết Nguyên Đán, Giỗ Tổ Hùng Vương, 30/4, 2/9) and lunar dates onto all calendar month grids.
- **Dependencies:** DF-0388, Existing Calendar UI

### DF-0610 — Exam Room, Seat Number & Checklist Card on Countdown View

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Attach optional metadata (`Room B204`, `Seat 18`, `Bring Scientific Calculator`) to Exam Countdowns and display it on the ESP32 countdown detail card.
- **Dependencies:** Existing Countdowns API

### DF-0611 — "Count-Up" Milestone Tracker (Days Since Habit / Project Start)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Support positive "Days Since..." counters alongside countdowns (e.g., "42 days coding streak" or "18 days sugar-free") using the same widget pipeline.
- **Dependencies:** Existing Countdowns API

### DF-0612 — TKB Teacher & Classroom Location Subfields

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Store optional classroom/lab name and instructor per TKB period and display them in app `LessonRow` cards and ESP32 `tkb` detail lines.
- **Dependencies:** Existing `TimetableDay`

### DF-0613 — Automated Google Calendar OAuth Loopback Redirect for Desktop Apps

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Backend
- **Description:** Spin up a temporary `http://127.0.0.1:<port>` loopback listener or deep-link callback when starting Google OAuth on desktop so Calendar auto-syncs right after browser consent without manual polling.
- **Dependencies:** Existing `/api/app/calendar/oauth/start`

### DF-0614 — Desktop Agenda Popover & Today's Schedule Summary Widget

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Add a unified "Today at a Glance" agenda card on the desktop Dashboard merging today's TKB classes, Google Calendar events, and due countdowns chronologically.
- **Dependencies:** Existing TKB, Calendar, Countdowns

### DF-0615 — Countdown Sharing Card Generator (Export PNG Image)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Render a styled dark-gold DeskFlow countdown card image (`100 days to THPT National Exam`) for sharing on Discord or study blogs.
- **Dependencies:** Existing `tokens.json` palette

### DF-0616 — Exam Countdown Target Time-of-Day Support (`YYYY-MM-DD HH:MM`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Allow specifying exam start time (`07:30`) in addition to date (`YYYY-MM-DD`) so morning exams don't prematurely show `0 days left` or `expired` at midnight.
- **Dependencies:** Existing `CountdownItem`

### DF-0617 — Calendar Event Conflict Highlighting with TKB Classes

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Flag Google Calendar events that overlap with scheduled TKB class periods using a warning badge on both Calendar and Timetable views.
- **Dependencies:** Existing TKB & Calendar models

### DF-0618 — Study Availability Free-Slot Finder

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Compute open 30m–120m gaps between TKB lessons and Calendar meetings today and offer 1-click "Schedule Focus Block" in those free slots.
- **Dependencies:** DF-0617

### DF-0619 — Timetable Subject Color-Coding Across Apps & Widgets

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Assign consistent deterministic or user-picked accent colors to each school subject (`Math=Cyan`, `Literature=Amber`, `English=Green`, `Physics=Purple`) across TKB cards and Android widgets.
- **Dependencies:** Existing `TimetableScreen.kt`, `DeskFlowTkbWidgetProvider.kt`

### DF-0620 — Calendar Quick-Create Preset Chips ("Study 1h", "Mock Test", "Club")

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add quick-fill duration/title chips in the Create Calendar Event dialog so common student events require only a date/time tap.
- **Dependencies:** Existing `/api/app/calendar/events`

### DF-0621 — ESP32 Calendar Event Notification Ticker 15m Prior

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Push `notif_ticker` (`"15m: Math Tutor @ Zoom"`) and a subtle 2-beep chime automatically to the ESP32 before any `stationCalEvents[]` item starts. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stationCalEvents[]`, `notif_ticker` in `khkt.ino`

### DF-0622 — Semester GPA / Grade Target Tracker Linked to TKB Subjects

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Track quiz/midterm/final scores per TKB subject alongside logged Focus hours to correlate study effort with academic performance.
- **Dependencies:** Existing TKB subjects, DF-0033

### DF-0623 — TKB Week Rotation (`Odd Week / Even Week` & `Tuần A / Tuần B`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Support alternating A/B week timetables seamlessly using the backend `week_number` parity (`Tuần chẵn / Tuần lẻ`).
- **Dependencies:** Existing `DualDayTimetable.week_number`

### DF-0624 — Calendar Offline Cached Month Snapshot

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Persist the latest 2-month `CalendarStatus` payload locally (including ESP32 LittleFS) so checking today's meetings works immediately offline.
- **Dependencies:** DF-0235, DF-0422

### DF-0625 — Countdown Progress Percentage Ring (From Creation Date to Exam Date)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Calculate elapsed preparation percentage (`(today - created_at) / (target_date - created_at)`) and render a circular or horizontal prep progress bar.
- **Dependencies:** Existing `CountdownItem`

### DF-0626 — TKB Tomorrow Sneak-Peek Card Widget on Android

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add a Today/Tomorrow toggle button directly on `DeskFlowTkbWidgetProvider` so students packing backpacks at night see tomorrow's classes and uniform without opening the app.
- **Dependencies:** Existing `DeskFlowTkbWidgetProvider.kt`

### DF-0627 — Google Calendar Read-Only Guest / Family Shared Link

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Support pasting multiple public/private `.ics` feed URLs (e.g., university academic calendar + personal club calendar) alongside Google OAuth.
- **Dependencies:** Existing `ical_url` in `CalendarStatus`

### DF-0628 — ESP32 Dismissal Countdown Celebration Banner

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Highlight the `mins_to_dismissal` field in green when under 10 minutes left in the final TKB period of the day. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `srvStats.minsToDismissal` in `khkt.ino`

### DF-0629 — Exam Countdown Template Library (THPT, IELTS, Midterms, Finals)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Provide one-tap presets for common national/standardized exam dates with pre-filled names and study tags.
- **Dependencies:** Existing Countdowns creation UI

### DF-0630 — Calendar Event Location Quick-Map Open (Maps / Browser)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Make physical event addresses in `CalendarEventItem.location` clickable to open Google Maps / Apple Maps / OpenStreetMap directly.
- **Dependencies:** Existing Calendar event cards

### DF-0631 — Daily TKB Subject Count & Workload Heatmap

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Visualize weekly class load (morning + afternoon periods per day) in Timetable Stats to identify lighter days ideal for deep project work.
- **Dependencies:** Existing `/api/app/control/timetable/stats`

### DF-0632 — Calendar Event Reminder Snooze (5m / 10m)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add a "Snooze 5m" action on 15-minute pre-meeting notifications so alerts don't get forgotten while finishing a paragraph.
- **Dependencies:** DF-0055, DF-0225

### DF-0633 — TKB Excel Template Generator (Download Blank `.xlsx`)

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Offer a "Download Sample TKB Excel Template" button right next to Upload Excel so new users never struggle with expected column headers.
- **Dependencies:** Existing `/api/app/control/timetable/upload-excel`

### DF-0634 — Calendar All-Day Banner Pinning on ESP32 `main` View

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Show today's all-day Google Calendar event (e.g., "Science Fair", "Mom's Birthday") as a subtle top pill on the ESP32 `main` and `calendar` views. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stationCalEvents[]`

### DF-0635 — Automated Timetable Sync Checksum to Avoid Redundant MQTT Broadcasts

- **Category:** Timetable (TKB), Calendar & Exam Countdowns
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Hash synced TKB and Calendar payloads so the backend only pushes `sync_calendar` / TKB MQTT updates when data actually changed or on client reconnect.
- **Dependencies:** Existing `deskflow/schedule`, `deskflow/display`

---

## 16. Spotify & Media Ecosystem

### DF-0636 — Cross-Platform Spotify Queue, Devices & Transfer Parity

- **Category:** Spotify & Media Ecosystem
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Port Android's Spotify Queue viewer, Connect device list, and playback transfer controls (`/api/app/spotify/queue`, `/devices`, `/transfer`) to all 3 desktop apps.
- **Dependencies:** Existing `/api/app/spotify/*`

### DF-0637 — Cross-Platform Spotify Listening Stats Parity

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Display Android's `/api/app/spotify/stats` (top tracks, top artists, listening time) on Windows, Linux, and macOS Spotify tabs.
- **Dependencies:** Existing `/api/app/spotify/stats`

### DF-0638 — Interactive Multi-Line Synchronized Lyrics Scroller in Desktop & Mobile

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Render the full `lyrics_window` with smooth vertical scroll animation, highlighted `active_lyric_index`, and click-to-copy lyric lines across all 4 clients.
- **Dependencies:** Existing `SpotifyStatus.lyrics_window`

### DF-0639 — Spotify Seek Scrubbing Bar (`POST /api/app/spotify/seek`)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Make the Spotify progress bar interactive so dragging/clicking jumps to any timestamp in the playing track.
- **Dependencies:** Existing `progress_ms`, `duration_ms`

### DF-0640 — Spotify Shuffle, Repeat & Like Track Buttons

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add Shuffle toggle, Repeat (`off`/`context`/`track`) cycle, and Heart/Save-to-Liked-Songs buttons to the Spotify player card.
- **Dependencies:** Existing `/api/app/spotify/playback`

### DF-0641 — One-Tap Focus Study Playlists Drawer

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Pin 3–6 user-favorite study playlists (Lo-Fi Beats, Deep Focus, Piano, Rain Sounds) inside the Spotify & Focus pages for instant playback start.
- **Dependencies:** Existing Spotify integration

### DF-0642 — ESP32 Lyrics View Smooth Word-Wrap & Bilingual Accent Support

- **Category:** Spotify & Media Ecosystem
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Improve `lyrics` view in `khkt.ino` to wrap long Vietnamese/English lyric lines cleanly using `vn_font.h` without mid-word clipping on the 240px screen. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawUtf8Text`, `vn_font.h`

### DF-0643 — ESP32 Vinyl View Play/Pause Spindle Animation State

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Sync `is_playing` boolean into `spotify_update` so `drawSpotifyVinylView()` pauses the spinning disc groove dot and lifts the tonearm when music is paused. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawSpotifyVinylView` in `extra_views.h`

### DF-0644 — Spotify Volume Fine-Control & Mute Toggle on ESP32 Main Screen

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Allow toggling mute/unmute on `MENU_VOLUME` or when `lyrics`/`vinyl` view is active without losing the previous volume percentage. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MENU_VOLUME`, `spotifyVolume` in `khkt.ino`

### DF-0645 — Album Art Palette Extraction for UI Background Tint

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Sample dominant color from `cover_url` artwork to apply a subtle radial ambient gradient behind the Spotify Now Playing card across desktop and mobile.
- **Dependencies:** Existing `SpotifyStatus.cover_url`

### DF-0646 — Local Offline Audio / Focus Soundscape Mixer (Rain, Cafe, Fireplace, White Noise)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add a multi-channel ambient sound mixer (independent sliders for Rain, Café, Wind, Brown Noise) playable locally when Spotify Premium isn't connected.
- **Dependencies:** DF-0257

### DF-0647 — Unified "Now Playing" Abstraction (Spotify + Local OS Media)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Allow desktop/Android clients to optionally publish local YouTube/Apple Music/VLC track metadata to `deskflow/display` `spotify_update` when Spotify Cloud is inactive so the ESP32 `lyrics`/`vinyl` screen stays alive.
- **Dependencies:** DF-0276, DF-0306, DF-0353

### DF-0648 — Spotify Karaoke-Style Word Highlight Progress Bar

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Show a slim real-time line-duration indicator below `lyricCurr` so the user sees how close the next lyric (`lyricNext`) is.
- **Dependencies:** Existing `lyricCurr`, `lyricNext`

### DF-0649 — Auto-Lower Spotify Volume During Active Alarm / Voice Notification

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Temporarily duck or pause Spotify playback when `math_alarm_trigger` or `math_alarm_wakeup_check` fires so the wake-up alert is clearly audible.
- **Dependencies:** Existing `/api/app/spotify/playback`, `/volume`

### DF-0650 — Mini-Player Compact Dock on All Desktop Pages

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Pin a sleek 48px persistent Now Playing bar at the bottom of the desktop sidebar when music is playing so play/pause/skip never requires switching tabs.
- **Dependencies:** Existing Spotify status polling

### DF-0651 — Spotify Podcast / Lecture Speed & +15s/-15s Seek Controls

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Detect podcast episode playback in Spotify status and switch Prev/Next buttons to `-15s` / `+15s` rewind/forward jumps.
- **Dependencies:** Existing `/api/app/spotify/playback`

### DF-0652 — Spotify Album Art Caching & Offline Thumbnail Placeholder

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Cache recently fetched `cover_url` images in memory/disk so 1-second Spotify status polls never re-download the same artwork repeatedly.
- **Dependencies:** Existing `UpdateSpotifyCover` (Win), `AsyncTrackArtwork` (Android)

### DF-0653 — Adaptive Spotify Poll Cadence (1s When Active, 10s When Paused/Hidden)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Backend
- **Description:** Back off `/api/app/spotify/status` polling from 1s to 10s when Spotify is paused or disconnected, cutting unnecessary HTTP requests by 90%.
- **Dependencies:** Existing 1s telemetry loops

### DF-0654 — Spotify Connection Health & Token Expiry Recovery Banner

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Surface a clear "Spotify disconnected — reconnect OAuth" action link when `SpotifyStatus.connected == false` instead of displaying an empty track card.
- **Dependencies:** Existing `SpotifyStatus.connected`

### DF-0655 — ESP32 Audio Spectrum Visualizer Bars (Simulated from Track Energy/BPM)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Render 8 smooth vertical EQ bars on the bottom of `lyrics` / `vinyl` view animated from track BPM/loudness hints when playing. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawSpotifyVinylView`

### DF-0656 — Study Playlist Auto-Resume Only During `WORK` Phase

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Optionally pause music automatically on `BREAK` (encouraging silent rest) and resume on the next Pomodoro `WORK` phase.
- **Dependencies:** Existing Focus & Spotify APIs

### DF-0657 — Spotify Lyrics Romanization / Translation Toggle

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Transliterate Japanese/Korean/Chinese Spotify lyrics to Romaji/Pinyin on demand so learners and ESP32 ASCII/Latin fonts can display non-Latin tracks cleanly.
- **Dependencies:** Existing `lyric_curr`, `lyric_next`

### DF-0658 — Spotify Volume Step Granularity Setting (1%, 2%, 5%, 10%)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Make the hardware volume step size (currently hardcoded `5%` in `khkt.ino` `MENU_VOLUME`) configurable for fine late-night listening control. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `MENU_VOLUME` in `khkt.ino`

### DF-0659 — Spotify Session History Log ("Studied While Listening To")

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Tag Focus History entries with the top tracks played during that session so students can rediscover albums that helped them achieve deep flow.
- **Dependencies:** Existing Focus History, Spotify status

### DF-0660 — Radio / Lo-Fi Livestream Presets (YouTube Audio / SomaFM)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Include curated ad-free SomaFM / royalty-free ambient internet radio streams directly inside the desktop/mobile audio tab.
- **Dependencies:** DF-0646

### DF-0661 — Desktop Media Key Bindings Synced to ESP32 Remote

- **Category:** Spotify & Media Ecosystem
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Allow physical ESP32 `PLAY`/`NEXT`/`PREV` presses to optionally emulate OS media play/next/prev keys on the paired desktop when Spotify cloud isn't active.
- **Dependencies:** Existing `deskflow/button_action`

### DF-0662 — Lyrics Font Size & Scroll Speed Preferences

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Let users choose Compact vs. Large lyrics typography on both app screens and the ESP32 `lyrics` view. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `lyrics` view

### DF-0663 — "Save Current Track to Study Favorites" One-Tap Action

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Let a quick button action or app button bookmark the current Spotify song into a dedicated `"DeskFlow Focus Favorites"` playlist.
- **Dependencies:** Existing Spotify integration

### DF-0664 — Spotify Connect Wake-On-Device Helper

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Automatically target the user's preferred active Spotify Connect device when starting Focus music if no active device is currently playing.
- **Dependencies:** Existing `/api/app/spotify/devices`, `/transfer`

### DF-0665 — Track-Change Subtle ESP32 Toast Overlay

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Briefly show a 3-second bottom ticker (`♪ Track - Artist`) on `main` or `focus` views whenever Spotify advances to a new song without switching views. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `notif_ticker`, `spotify_update`

### DF-0666 — Audio Balance / Fade-Out on Sleep Timer

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Smoothly ramp Spotify volume down over the final 2 minutes of a bedtime/nap timer before pausing playback.
- **Dependencies:** DF-0105, Existing `/api/app/spotify/volume`

### DF-0667 — Vinyl Disc Custom Center Label Color Matching Album Art

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Pass a primary RGB565 accent hex in `spotify_update` to color the center label of `drawSpotifyVinylView()` dynamically per album. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `drawSpotifyVinylView` in `extra_views.h`

### DF-0668 — Spotify Lyrics Sync Offset Fine-Tuner (+/- 500ms)

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add a manual `-2.0s` to `+2.0s` lyric timing offset slider to compensate for network/broker latency between Spotify playback and ESP32 display.
- **Dependencies:** Existing `spotify_update`

### DF-0669 — Study Pomodoro Completion Chime Over Ducking Music

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Lower Spotify volume temporarily by 50% for 3 seconds while the ESP32 or desktop chime announces a Pomodoro phase change, then restore smoothly.
- **Dependencies:** Existing `/api/app/spotify/volume`

### DF-0670 — Multi-Track Lyrics Search & Jump-To-Timestamp

- **Category:** Spotify & Media Ecosystem
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Allow clicking any line in the full lyrics sheet to seek Spotify directly to that lyric's timestamp.
- **Dependencies:** DF-0638, DF-0639

---

## 17. PC Telemetry, Server Monitoring & Weather

### DF-0671 — Real-Time CPU/RAM/Battery Sparkline Charts on Desktop & Mobile

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Plot 60-sample rolling sparklines for Server CPU/RAM, Laptop CPU/RAM/Temp, and ESP32 Battery/RSSI on the Dashboard instead of single static text numbers.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0672 — Multi-PC Telemetry Selector & Simultaneous Monitoring

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Let users switch between multiple paired workstations (e.g., Home Windows PC, Linux Laptop, MacBook) in the Dashboard telemetry card instead of overwriting one shared `computer` slot.
- **Dependencies:** Existing `/api/app/control/telemetry`, `/api/focus/devices`

### DF-0673 — Configurable Telemetry Polling Rate (1s / 2s / 5s / 10s / Off)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Add a Settings slider for desktop telemetry reporting interval so users on metered connections or laptops can dial back the hardcoded 1-second HTTP loop.
- **Dependencies:** Existing 1s timers in Win/Linux/macOS

### DF-0674 — Explicit "Unknown / Desktop Plugged In" Battery State Display

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, ESP32, Backend
- **Description:** Distinguish desktop PCs with no battery (`battery = -1` / `AC`) cleanly from `0%` battery on Backend and ESP32 `stats` view so desktops don't show misleading `0%` battery alerts.
- **Dependencies:** Existing `ReadBatteryPercent()` in `DeskFlowApiClient.cs`

### DF-0675 — Network Upload/Download Throughput & Ping Latency Telemetry

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, ESP32, Backend
- **Description:** Report host NIC Rx/Tx KB/s and ping latency in `/api/app/control/status` and add a live network meter line to the ESP32 `stats` view.
- **Dependencies:** Existing `/api/app/control/telemetry`

### DF-0676 — Disk Space & Docker/Service Health Badges in Server Stats

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Report backend service health (MQTT broker up, PocketBase/DB up, disk % warning threshold) inside `/api/app/control/status` `server` object.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0677 — ESP32 `stats` View Sparkline History Graph

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Store the last 30 samples of server/laptop CPU% in a tiny ring buffer on ESP32 and draw a mini line chart on the `stats` view. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stats` view in `khkt.ino`

### DF-0678 — Multi-City Weather Switcher & Auto-Locate Option

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend, ESP32
- **Description:** Save 2–4 weather cities (moving beyond default Ha Long) and allow switching the active station city directly from all 4 apps.
- **Dependencies:** Existing `/api/app/control/weather/forecast?city=`

### DF-0679 — Air Quality (AQI), PM2.5, UV Index & Feels-Like Details Parity

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Display AQI, PM2.5, UV index, humidity, wind speed, and sunrise/sunset times in desktop Weather pages (parity with ESP32 `weatherAqi`/`weatherUv` fields).
- **Dependencies:** Existing `weatherAqi`, `weatherUv` in `khkt.ino`

### DF-0680 — Severe Weather & High-UV Push Notification Alerts

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Push urgent alerts when forecast predicts heavy rain/thunderstorms, extreme heat (`>= 37°C`), or unhealthy AQI (`>= 150`) before scheduled commute hours.
- **Dependencies:** Existing Weather Forecast API

### DF-0681 — Weather Forecast Hourly Chart & Rain Probability Timeline

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Render a smooth 24-hour temperature curve + precipitation bar chart from `WeatherInterval[]` instead of plain text rows.
- **Dependencies:** Existing `WeatherInterval` model

### DF-0682 — Server Telemetry Alert Thresholds (CPU > 90%, Disk > 90%, RAM > 90%)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Trigger an alert notification when the self-hosted DeskFlow VPS hits critical disk, RAM, or CPU saturation.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0683 — ESP32 Telemetry History (Battery Discharge Curve & Wi-Fi RSSI Log)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Log periodic ESP32 battery voltage and Wi-Fi RSSI samples on the backend to help users estimate battery runtime and diagnose Wi-Fi dead spots.
- **Dependencies:** Existing `deskflow/status_update`

### DF-0684 — Safe Authenticated Server Restart / Service Status Controls

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Replace the unauthenticated `deskflow/system/restart` MQTT trigger in `v24_views.h` with an authenticated confirmation-gated backend health/restart endpoint.
- **Dependencies:** Existing `triggerEmergencyBackendRestart()` in `v24_views.h`

### DF-0685 — Laptop Charging & AC Power Adapter Telemetry Field

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Backend, ESP32
- **Description:** Include `is_charging` boolean in desktop `/api/app/control/telemetry` payloads (`GetSystemPowerStatus.ACLineStatus` on Win, `psutil.sensors_battery().power_plugged` on Linux, `IOPSCopyPowerSourcesInfo` on macOS).
- **Dependencies:** Existing telemetry collectors

### DF-0686 — Per-Core CPU & Process Top-3 Hog Summary

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Expand the local Dashboard workstation card to list the top 3 CPU/memory-consuming processes when system load exceeds 80%.
- **Dependencies:** Existing Dashboard pages

### DF-0687 — Room Temperature & Humidity Sensor Dashboard Card (For Upgraded Stations)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Display real indoor room temperature, humidity %, and CO2 ppm in Dashboard and ESP32 header when an external SHT40/SCD41 sensor is detected on I2C. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0434

### DF-0688 — Telemetry Privacy Toggle (Pause PC Spec Upload)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Allow users on shared or work laptops to disable background CPU/RAM/battery telemetry reporting in Settings while keeping DeskFlow controls active.
- **Dependencies:** Existing telemetry timers

### DF-0689 — Weather Forecast Widget Card & Desktop Header Pill

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Show compact live temperature and rain icon in the desktop window header bar alongside connection status.
- **Dependencies:** Existing Weather Forecast API

### DF-0690 — ESP32 Weather City Auto-Sync From Phone GPS (Optional)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Backend
- **Description:** Optionally update the backend weather city via coarse Android location (`ACCESS_COARSE_LOCATION`) when traveling between cities.
- **Dependencies:** DF-0678

### DF-0691 — Server Uptime & Last Restart Timestamp Card

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Show backend service version, uptime, active MQTT client count, and last restart reason on the Server Telemetry card.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0692 — Rain Radar / Cloud Map Link in Weather Screen

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add a quick "Open Live Rain Radar" link centered on the configured weather city coordinates in the Weather Forecast screen.
- **Dependencies:** Existing Weather screens

### DF-0693 — Historical Telemetry Export (CSV) for Benchmarking

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Windows, Linux, macOS
- **Description:** Export logged PC CPU/RAM/temp and ESP32 battery voltage series as CSV for hardware/thermal analysis.
- **Dependencies:** DF-0683

### DF-0694 — ESP32 Wi-Fi Signal Strength Quality Meter & Channel Display

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Show Wi-Fi channel, SSID, BSSID, and packet-loss/reconnect count alongside RSSI dBm in `stats` view and app Station Telemetry. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WiFi.RSSI()` in `khkt.ino`

### DF-0695 — GPU Temperature & VRAM Usage Support on Desktop Dashboard

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Backend
- **Description:** Render dedicated GPU utilization and VRAM cards on the Dashboard when desktop telemetry reports non-zero GPU metrics.
- **Dependencies:** DF-0268, DF-0307, DF-0352

### DF-0696 — Battery Health & Cycle Count Advisory on Laptops/ESP32

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Windows, Linux, macOS
- **Description:** Warn if the ESP32 Li-Ion battery voltage drops faster than historical baseline (indicating cell aging) or laptop battery drops rapidly.
- **Dependencies:** DF-0683

### DF-0697 — Weather-Aware Study Break Suggestion ("Cool Breeze Outside")

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Highlight pleasant outdoor weather (`18–27°C`, no rain, low AQI) during Pomodoro breaks to encourage stepping away from the desk for fresh air.
- **Dependencies:** Existing Weather Forecast, Break phase

### DF-0698 — Multi-Timeframe Weather Summary (Today Morning / Afternoon / Tonight)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Group the 3-hour forecast intervals into crisp Morning, Afternoon, and Evening summaries matching student commute windows.
- **Dependencies:** Existing `WeatherInterval` list

### DF-0699 — Telemetry Offline Stale-Data Timestamp Indicator

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Show `"Last seen 4m ago"` with muted styling whenever ESP32 or PC telemetry hasn't updated within 15 seconds rather than displaying stale numbers as live.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0700 — Weather Forecast Offline Cache (Last 24h Snapshot)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Cache the most recent `/api/app/control/weather/forecast` response locally with fetch timestamp so forecasts remain readable during transient offline periods.
- **Dependencies:** Existing Weather Forecast API

### DF-0701 — Weather Clothing & Umbrella Icon Badge on ESP32 `main` View

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Display a crisp 12×12 umbrella badge beside the header temperature on the ESP32 whenever rain probability within the next 6 hours exceeds 60%. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `deskflow/weather`

### DF-0702 — Laptop Telemetry Historical Peak Summary ("Max CPU / Min Battery Today")

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Track daily peak CPU temperature, peak RAM load, and lowest battery level observed across the day on Dashboard.
- **Dependencies:** Existing `/api/app/control/telemetry`

### DF-0703 — Multi-Server Health Endpoint Monitoring (Homelab Watch)

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Allow configuring 2–3 extra HTTP/TCP health probe URLs (NAS, router, personal blog) on the backend so `stats` view shows homelab service UP/DOWN pills.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0704 — Atmospheric Pressure & Forecast Trend Arrow

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Surface barometric pressure (hPa) and rising/falling trend arrows in weather responses to anticipate incoming storms.
- **Dependencies:** Existing Weather Forecast API

### DF-0705 — ESP32 Station Screen "Hardware Stats" Auto-Page Toggle

- **Category:** PC Telemetry, Server Monitoring & Weather
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Alternate between VPS server telemetry, paired laptop telemetry, and ESP32 internal health every 8 seconds inside `stats` view so every metric fits comfortably at 240×320. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `stats` view in `khkt.ino`

---

## 18. Device Management, Pairing & Multi-Device Sync

### DF-0706 — Full-Access vs. Read-Only Scope Badge & Guided Upgrade Flow

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Clearly show `"Full Access"` vs `"Read-Only (no control scope)"` badges per paired device in Settings and offer a 1-click re-pair upgrade flow without manually unpairing first.
- **Dependencies:** Existing `scopes[]` in `PairResponse`, `insufficient_scope`

### DF-0707 — Multi-Station Targeting (Control Specific ESP32 Unit)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Scope MQTT topics by `device_id` (`deskflow/{device_id}/display`) instead of global `deskflow/display` so users with multiple ESP32 stations can control each independently. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `/api/app/control/device/selected`, `khkt.ino` MQTT topics

### DF-0708 — Station-to-App QR Pairing Approval Without Discord

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Allow generating a full-access desktop/mobile pairing session directly from an already-paired desktop app or the ESP32 `MENU_PAIR_DEVICE` screen without needing Discord `/pair`.
- **Dependencies:** Existing `pair-code` on ESP32, `approvePairSession` on Android

### DF-0709 — Desktop QR Pairing Approval Parity (`Approve / Reject` Mobile Sessions)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Let an already-paired Windows, Linux, or macOS client approve/reject incoming pairing session IDs (parity with Android `approvePairSession`).
- **Dependencies:** Existing `/api/focus/pair/session/{id}/approve`

### DF-0710 — Device Online/Offline & Last-Seen Timestamps Across All Clients

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Show platform icons (Android, Windows, Linux, macOS, ESP32), firmware/client version, and relative `last_seen_at` status in the Paired Devices list.
- **Dependencies:** Existing `/api/focus/devices`

### DF-0711 — Remote Revoke / Unpair Other Devices With Confirmation

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Unify remote device revocation across all 4 clients with confirmation dialogs and clear distinction between "Unlink another device" and "Unpair this device".
- **Dependencies:** Existing `/api/focus/unpair`

### DF-0712 — Cross-Platform Settings Profile Cloud Sync

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Sync user preferences (preferred Pomodoro lengths, language, Scheduled Dark Mode hours, weather city, LED favorite scenes) across devices via backend profile settings.
- **Dependencies:** Existing `/api/app/control/settings`

### DF-0713 — Device Naming Collision & Auto-Host-Detection Default

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Pre-populate `device_name` from OS hostname (`Environment.MachineName`, `socket.gethostname()`, `Host.current().localizedName`, `Build.MODEL`) during first pairing instead of generic defaults.
- **Dependencies:** Existing `PairRequest`

### DF-0714 — ESP32 Station Provisioning Wizard via Mobile Bluetooth / SoftAP

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, ESP32
- **Description:** Add an in-app Android "Setup New ESP32 Station" wizard that connects to `"DeskFlow-Station"` SoftAP, submits home Wi-Fi credentials & MQTT broker over `192.168.4.1`, and verifies cloud check-in.
- **Dependencies:** Existing `khkt.ino` SoftAP & `/api/connect_wifi`

### DF-0715 — ESP32 Hardware Identity MAC-Derived Device ID

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Use `ESP.getEfuseMac()` (e.g., `df-esp32-A1B2C3`) instead of static `"DeskFlow-ESP32"` in `clock_styles.cpp` and `khkt.ino` MQTT client IDs so multiple stations never collide on the broker. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `sendClockStyleAck`, `reconnectMqtt()` in `khkt.ino`

### DF-0716 — Real-Time Station Screen (`active_view`) Sync Badge Across All Apps

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Highlight the live `station.current_view` cleanly in the Display Switcher across all 4 clients without overwriting user preview selection (extending Win/Linux pattern to Android/macOS).
- **Dependencies:** Existing `live_station_view` pattern

### DF-0717 — OTA Firmware Version Check & Remote Flash Parity on Desktop

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Port Android's `/api/app/control/ota/status`, `/check-update`, and `/flash` controls to Windows, Linux, and macOS Station settings.
- **Dependencies:** Existing `/api/app/control/ota/*`

### DF-0718 — Device Hardware Capabilities Negotiation Handshake

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Have each ESP32 station publish a `capabilities` manifest on MQTT connect (`screen: "240x320"`, `leds: 24`, `touch: false`, `sensors: ["battery_adc"]`) so apps hide unsupported controls. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `publishDeviceStatus()` in `khkt.ino`

### DF-0719 — Unified Version Sync Script Coverage Verification (`sync_version.py --check`)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add a `--check` verification flag to `scripts/sync_version.py` (and run in CI) confirming every client, manifest, update-checker string, and firmware matches `VERSION`.
- **Dependencies:** Existing `scripts/sync_version.py`

### DF-0720 — Station Hardware Settings Version Conflict Resolution UI

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Leverage `hardware_settings_ack` (`applied` / `rejected` `stale_version`) to synchronize local ESP32 menu edits back to backend state cleanly instead of overwriting newer station edits.
- **Dependencies:** Existing `sendHardwareSettingsAck` in `khkt.ino`

### DF-0721 — Device Activity & Last Command Audit Log

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Record which paired `device_id` triggered Focus, LED changes, alarms, or unpins so multi-device users can trace unexpected state changes.
- **Dependencies:** Existing `ActivityStore` (Android), `/api/focus/devices`

### DF-0722 — Temporary Guest Device Pairing (Auto-Expires in 24 Hours)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Support issuing time-limited pairing codes (e.g., 24h TTL) for lab computers or borrowed tablets that automatically revoke themselves.
- **Dependencies:** Existing `/api/focus/pair`

### DF-0723 — Seamless Server Endpoint Migration / Multi-Environment Switcher

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Offer quick-select presets in Settings (`Production Cloud`, `Local Dev 127.0.0.1:8787`, `Custom LAN`) matching `openapi.yaml` servers while keeping separate tokens per server URL.
- **Dependencies:** Existing `openapi.yaml` servers

### DF-0724 — ESP32 Multiple Saved Wi-Fi Priority Reordering

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Web
- **Description:** Allow dragging/prioritizing saved networks in the ESP32 portal (`wifiListJson`) and showing signal RSSI per saved SSID when scanning. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `saveNetworkToArray`, `handleGetSavedWifi` in `khkt.ino`

### DF-0725 — Device Group / Room Assignment ("Bedroom Desk", "Dorm Desk")

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Group paired PCs and ESP32 stations into named rooms so scene triggers (lights off, Focus start) apply only to the devices in that workspace.
- **Dependencies:** DF-0707

### DF-0726 — Desktop & Mobile "Find My Station" Ping (Buzz + Strobe)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Add a 1-tap "Ping Station" button in Device Management that plays 3 crisp beeps and flashes cyan LEDs to identify which physical ESP32 corresponds to a selected device entry.
- **Dependencies:** Existing `triggerBuzz`

### DF-0727 — Cross-Device Clipboard Sync Snippet ("Send to PC / Phone")

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Add an optional end-to-end-encrypted quick-send ephemeral clipboard relay between paired DeskFlow devices (auto-clearing after 5 minutes).
- **Dependencies:** Existing Bearer auth pairing

### DF-0728 — Pairing QR Scanner on Windows & Linux via Webcam

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux
- **Description:** Allow Windows and Linux laptops with webcams to scan a pairing QR displayed on ESP32 (`MENU_PAIR_DEVICE`) or Android to complete pairing in 1 step.
- **Dependencies:** Existing pairing flows

### DF-0729 — Automatic Device Rename Sync to OS Hostname Changes

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Offer a "Sync Name with Device Hostname" option in Device Settings so renamed laptops update their DeskFlow device entry cleanly.
- **Dependencies:** Existing `/api/focus/devices/{id}/rename`

### DF-0730 — Station NVS Settings Cloud Backup & Restore

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Include ESP32 station configuration (view order, dark mode, LED presets, clock style, custom boot title, language) inside `/api/app/control/backup` for seamless replacement flashes.
- **Dependencies:** Existing `/api/app/control/backup`, `restore`

### DF-0731 — Pairing Code Deep Link Auto-Submit

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** When opening `deskflow://pair?code=ABCD1234` or scanning a QR payload, validate and submit `/api/focus/pair` automatically with clear progress feedback.
- **Dependencies:** DF-0247

### DF-0732 — Paired Device Scope Inspector & Permission Checklist

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Display a clear checkmark table in Settings showing exactly what capabilities (`Focus`, `Hardware Control`, `Spotify`, `Calendar`) the current device token is authorized for.
- **Dependencies:** Existing `scopes[]` in config

### DF-0733 — ESP32 Local Web Portal Auth PIN / Password Option

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Protect destructive local portal routes (`/api/config_broker`, `/api/connect_wifi`, `/api/delete_wifi`, `/api/action`) with a user-configurable PIN/BasicAuth on LAN. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WebServer server(80)` in `khkt.ino`

### DF-0734 — Automatic Token Refresh / Silent Re-Auth Before Expiry

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Support rotating short-lived access tokens with refresh tokens transparently so long-lived desktop installs don't require manual re-pairing while still limiting stolen-token blast radius.
- **Dependencies:** Existing Bearer auth

### DF-0735 — Cross-Device "Active Study Device" Handoff Banner

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show which paired client started the current Focus session (`"Started on MacBook • 18m left"`) with a 1-tap button to bring controls into focus locally.
- **Dependencies:** Existing `/api/focus/status`

### DF-0736 — ESP32 Boot-Time Hardware Self-Test & Pin Diagnostic Mode

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Hold `PLAY` during power-on to run a hardware check cycling Red/Green/Blue on all 24 NeoPixels, testing the buzzer tone, printing TFT color bars, and testing all 3 buttons. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `setup()` in `khkt.ino`

### DF-0737 — Multi-Platform Release Checksum Verification in Clients

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android, Backend
- **Description:** Publish unified `SHA256SUMS.txt` across all platforms in `.github/workflows/release.yml` (expanding macOS's `SHA256SUMS-macOS.txt`) and verify hashes in client updaters.
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0738 — ESP32 Firmware Channel Selector (`Stable` vs `Beta` OTA)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend, Android, Windows, Linux, macOS
- **Description:** Let adventurous users opt into `beta` ESP32 OTA builds from the OTA settings card while keeping `stable` as the default channel.
- **Dependencies:** Existing `/api/app/control/ota/*`

### DF-0739 — Synced "Do Not Disturb" Status Badge Across Devices

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Propagate a lightweight `user_status` (`Studying`, `In Class`, `Sleeping`, `Available`) across paired clients and the ESP32 header.
- **Dependencies:** Existing `/api/app/control/status`

### DF-0740 — Automatic Cleanup of Stale Unseen Devices (>90 Days)

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Flag or optionally auto-prune paired devices with `last_seen_at > 90 days` after warning the user to keep `/api/focus/devices` tidy.
- **Dependencies:** Existing `/api/focus/devices`

### DF-0741 — Device-Specific Telemetry Opt-In Nickname & Icon

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Allow customizing device icons (Laptop, Desktop Tower, Tablet, Phone, Station) in the Paired Devices list.
- **Dependencies:** Existing `/api/focus/devices`

### DF-0742 — ESP32 Serial-Over-WebSocket Live Log Stream in Local Portal

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Web
- **Description:** Replace the 2-second `/api/logs` polling in `HTML_PAGE` with an `AsyncWebSocket` / SSE stream (`serverLogs`) for smooth real-time ESP32 debugging from any browser. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleApiLogs` in `khkt.ino`

### DF-0743 — Unified Cross-Client Pairing Test Fixtures in `shared/`

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Store canonical JSON test fixtures under `shared/api-contracts/fixtures/` consumed by Android, Windows, Linux, and macOS contract test suites so schema drift fails all tests immediately.
- **Dependencies:** Existing `shared/api-contracts/`

### DF-0744 — Instant "Switch Display Target" Quick Bar on Multi-Station Accounts

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Put a compact Station selector pill at the top of the Station Control tab when more than one ESP32 station is paired.
- **Dependencies:** Existing `/api/app/control/device/selected`

### DF-0745 — SoftAP Password Generation & QR Code on TFT Boot/Menu

- **Category:** Device Management, Pairing & Multi-Device Sync
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Replace the open empty-password SoftAP (`WiFi.softAP("DeskFlow-Station", "")`) with a unique per-device WPA2 passphrase printed on the setup TFT screen as a `WIFI:T:WPA;S:...;P:...;;` QR code. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WiFi.softAP` in `khkt.ino`

---

## 19. Networking, MQTT, WebSockets & Offline Resilience

### DF-0746 — Real-Time WebSocket / SSE Event Stream Replacing 1s Desktop Polling

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Backend, Windows, Linux, macOS, Android
- **Description:** Introduce a backend WebSocket or Server-Sent Events (`/api/app/events`) push channel for Focus, Alarm, Spotify, and Station state changes, dropping redundant 1s HTTP status polls.
- **Dependencies:** Existing REST polling loops

### DF-0747 — Complete OpenAPI 3.0 Spec Synchronization (`shared/api-contracts/openapi.yaml`)

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Cross-platform, Backend
- **Description:** Document all 45+ actually implemented endpoints (Calendar, Spotify, Alarms, Clock-style hyphen route, Pairing sessions, AI, OTA, Telemetry, Melody) with request/response schemas in `openapi.yaml`.
- **Dependencies:** Existing `shared/api-contracts/openapi.yaml`

### DF-0748 — Complete MQTT Contract Synchronization (`shared/api-contracts/mqtt-contracts.json`)

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform, ESP32, Backend
- **Description:** Align `mqtt-contracts.json` with `khkt.ino`'s real topics (`deskflow/display`, `deskflow/alarm`, `deskflow/schedule`, `deskflow/focus/status`, `deskflow/status_update`, `deskflow/button_action`, etc.).
- **Dependencies:** Existing `shared/api-contracts/mqtt-contracts.json`, `khkt.ino`

### DF-0749 — Exponential Backoff & Jitter on All Client Network Retries

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Replace fixed-interval retry timers (e.g., ESP32 5s MQTT retry, Android 12s poll) with jittered exponential backoff (2s -> 4s -> 8s -> 30s cap) during server outages to prevent thundering herds.
- **Dependencies:** Existing network clients

### DF-0750 — MQTT Over TLS (`MQTTS :8883`) + Username/Password Auth on ESP32

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Upgrade `khkt.ino` from plaintext `WiFiClient` port `1883` to TLS `WiFiClientSecure` port `8883` (with root CA verification) and per-device MQTT credentials stored in NVS. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `PubSubClient`, `mqttBroker` in `khkt.ino`

### DF-0751 — Dynamic ESP32 MQTT JSON Buffer Sizing & Chunked Sync

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Fix the mismatch between `mqtt.setBufferSize(8192)` and `DynamicJsonDocument doc(32768)` in `khkt.ino`—paginate large `sync_calendar` (90 events) and `sync_notes` payloads or bump MQTT buffer cleanly without heap fragmentation. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `onMqttMessage`, `setup()` in `khkt.ino`

### DF-0752 — HTTP ETag / `If-None-Match` Conditional Caching on Polling Endpoints

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Return `ETag` headers and `304 Not Modified` on `/api/app/control/status`, `/timetable/today`, `/calendar/status`, and `/notes` to cut mobile data and CPU parsing cost.
- **Dependencies:** Existing REST clients

### DF-0753 — Local LAN Direct Fallback Mode When Cloud Backend Is Unreachable

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Automatically route LED, View, Buzz, and Morse commands directly to the ESP32 local HTTP API (`http://deskflow-station.local/api/*`) when the internet/cloud VPS is down.
- **Dependencies:** DF-0412, Existing `khkt.ino` WebServer

### DF-0754 — Persistent Offline Mutation Queue Across Desktop & Mobile

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Queue offline create/update/pin operations for Notes, Countdowns, and Alarms in local storage and replay them cleanly in order with conflict notice upon reconnect.
- **Dependencies:** DF-0235, DF-0290

### DF-0755 — ESP32 Wi-Fi Captive Portal Check & Auto-Recovery Reconnect

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Detect when campus/cafe Wi-Fi connects at L2 (`WL_CONNECTED`) but blocks traffic behind a captive portal, surfacing a clear `"PORTAL BLOCKED"` banner on TFT instead of silent MQTT errors. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `checkLocalInternet()` in `khkt.ino`

### DF-0756 — Configurable HTTP Request Timeouts & Proxy Support on Desktop

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Respect OS/environment HTTP/HTTPS proxies (`HTTP_PROXY`/`HTTPS_PROXY` on Linux `urllib` and WinHTTP/CFNetwork) and expose an optional timeout slider for slow campus Wi-Fi.
- **Dependencies:** Existing API clients

### DF-0757 — ESP32 Non-Blocking Async WebServer (`ESPAsyncWebServer`) Migration

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Replace synchronous `WebServer` (`server.handleClient()`) with `ESPAsyncWebServer` so simultaneous local portal browser tabs never stall 60fps animations or button polling. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WebServer server(80)` in `khkt.ino`

### DF-0758 — MQTT Retained State Reconciliation on ESP32 Boot

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Ensure ESP32 receives authoritative retained or immediate on-connect sync snapshots for Focus, TKB, Calendar, Notes, Countdowns, and Weather within 1 second of `reconnectMqtt()`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `reconnectMqtt()` in `khkt.ino`

### DF-0759 — ESP32 DNS Cache & Fallback IP for MQTT Broker

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Cache resolved DuckDNS IP in RAM/NVS and fall back briefly if local router DNS flakes out, while checking dynamic DNS updates periodically. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `mqttBroker` in `khkt.ino`

### DF-0760 — Client Connection State Machine (`Connected` / `Degraded` / `Offline`)

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Replace binary paired/error banners with a clean 3-state live connectivity pill (`Online • 42ms`, `Reconnecting...`, `Offline Mode`) in every app header.
- **Dependencies:** Existing health checks

### DF-0761 — Local Mosquitto / Self-Hosted Docker Compose Stack Documentation

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Cross-platform
- **Description:** Provide a turnkey `docker-compose.yml` template (or mock local dev server matching `http://127.0.0.1:8787` + Mosquitto `1883`) for contributors developing offline without hitting production.
- **Dependencies:** Existing `openapi.yaml` local server URL

### DF-0762 — ESP32 SNTP Periodic Re-Sync & Drift Compensation

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Configure `sntp_set_sync_interval(3600000)` and fall back to backend HTTP `Date` header if UDP port 123 NTP is blocked by a school firewall. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `configTime` in `khkt.ino`

### DF-0763 — GZIP Response Compression Across REST Clients

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Send `Accept-Encoding: gzip` on Linux `urllib.request`, Windows `HttpClient` (`DecompressionMethods.All`), macOS `URLSession`, and Android OkHttp to shrink Calendar and Focus History payloads.
- **Dependencies:** Existing HTTP client stacks

### DF-0764 — ESP32 Static IP / DHCP Hostname Configuration Option

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Web
- **Description:** Allow configuring a custom static IP/gateway/subnet/DNS and custom mDNS hostname in the ESP32 web portal for networks with unreliable DHCP. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `HTML_PAGE` Wi-Fi manager

### DF-0765 — Client Request Coalescing & Debouncing on Rapid Sliders

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Debounce rapid slider drags (LED brightness, LED speed, Spotify volume, clock accent color) to 150ms–250ms and cancel superseded in-flight requests so the ESP32 never lags behind queued bursts.
- **Dependencies:** Existing slider controls across all 4 apps

### DF-0766 — MQTT QoS 1 Delivery & Idempotency Keys for Critical Commands

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32
- **Description:** Attach monotonic `msg_id` / `cmd_id` values and QoS 1 publishing to critical alarm triggers, Focus lock updates, and OTA commands so transient Wi-Fi packet loss never drops an alarm. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `PubSubClient`

### DF-0767 — Smart Dual-Server Failover URL List

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Allow configuring a secondary fallback backend/MQTT host (e.g., LAN server IP + primary cloud URL) with automatic failover when primary health fails.
- **Dependencies:** Existing `apiUrl` settings

### DF-0768 — Network Latency & Packet Diagnostics Ping Tool in Settings

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Expand the "Test Connection" button in Settings into a step-by-step diagnostic checklist (DNS resolution, TLS handshake, `/api/app/health`, Auth token check, ESP32 MQTT online check).
- **Dependencies:** Existing `/api/app/health`

### DF-0769 — ESP32 Wi-Fi Roaming Scan & Weak-RSSI Auto-Switch

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Periodically trigger a non-blocking `WiFi.scanNetworks(true)` when connected RSSI drops below `-82 dBm` for 2 minutes and switch to a stronger saved AP/repeater. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `autoConnectMultiWiFi()` in `khkt.ino`

### DF-0770 — Payload Schema Validation Warnings in Client Debug Builds

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Log structured non-fatal schema drift warnings in debug builds whenever the backend omits expected fields or changes field types (like `week_number`).
- **Dependencies:** Existing API models

### DF-0771 — Desktop Single-Instance Lock & IPC Focus Raise (`--focus` / `--show`)

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Enforce single-instance behavior on Windows (Named Mutex/Pipe) and Linux (`Gio.Application` unique ID instead of `NON_UNIQUE`), raising the existing window when launched again.
- **Dependencies:** Existing `main.py` (`NON_UNIQUE`), `Program.cs`

### DF-0772 — ESP32 Local Web Portal REST API CORS & JSON Consistency

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Standardize all `http://<station-ip>/api/*` responses as proper `application/json` objects (`{"ok":true}`) so local companion scripts and mobile LAN mode parse them cleanly. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` `/api/*` handlers

### DF-0773 — Telemetry Ring-Buffer Batching During Short Wi-Fi Drops

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Discard stale transient telemetry samples instead of queueing them during disconnects, sending only the freshest OS metrics on reconnect.
- **Dependencies:** Existing telemetry reporters

### DF-0774 — ESP32 Heap-Safe Chunked Screenshot Upload (`240×320`)

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Stream the 8 RLE screenshot strips incrementally over HTTP chunked encoding in `captureAndUploadScreenshot()` rather than holding the full `std::vector<uint8_t> rle` + TLS buffers simultaneously, and reconnect MQTT immediately afterward. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `captureAndUploadScreenshot()` in `extra_views.h`

### DF-0775 — MQTT Keep-Alive Tuning & Socket Timeout Diagnostics

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Expose MQTT keepalive interval (15s–60s) and last disconnect `mqtt.state()` reason codes in the ESP32 diagnostics screen for debugging flaky NAT routers. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `reconnectMqtt()` in `khkt.ino`

### DF-0776 — Rate-Limit-Aware `Retry-After` Countdown UI

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Disable retry/verify buttons automatically with a live `"Try again in 14s"` countdown whenever backend returns HTTP `429` with `retry_after` (already parsed in `api_client.py`).
- **Dependencies:** Existing `ApiResult.retry_after` in Linux `api_client.py`

### DF-0777 — IPv6 Dual-Stack Compatibility Verification

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Enable `WiFi.enableIpV6()` option on ESP32 and ensure desktop/mobile `httpClient` configurations handle IPv6-only mobile hotspots cleanly. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing network stacks

### DF-0778 — Lightweight Binary Protobuf / MessagePack Option for ESP32 MQTT

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Backend
- **Description:** Optionally serialize high-frequency telemetry and 90-event calendar sync payloads in compact MessagePack (`ArduinoJson` native support) to cut ESP32 RAM and bandwidth by ~50%. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `ArduinoJson` in `khkt.ino`

### DF-0779 — Clean Graceful Disconnect Notification on App Close

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Send a final `online: false` telemetry ping on normal desktop app exit so the ESP32/Dashboard immediately marks that computer Offline.
- **Dependencies:** Existing `/api/app/control/telemetry`

### DF-0780 — ESP32 NTP Sync Failure Manual Time Sync Fallback

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Web, Backend
- **Description:** Allow syncing the ESP32 system clock (`settimeofday`) via an MQTT `set_clock` epoch payload (already listed in `mqtt-contracts.json`) or from the local browser portal if NTP UDP is blocked. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `mqtt-contracts.json` `set_clock`

### DF-0781 — Background Sync Battery/Network Constraint Respect on Mobile

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Respect Android Data Saver (`ConnectivityManager.restrictBackgroundStatus`) for non-critical polling while preserving essential Focus and Alarm alerts.
- **Dependencies:** Existing `DeskFlowApp.kt`

### DF-0782 — Contract Codegen Script From `openapi.yaml` for Models

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Cross-platform
- **Description:** Add a validation/codegen helper checking DTO parity across Kotlin (`ApiModels.kt`), C# (`ApiModels.cs`), Python (`models.py`), and Swift (`ApiModels.swift`) against `openapi.yaml`.
- **Dependencies:** DF-0747

### DF-0783 — ESP32 Watchdog Ping Latency Metric in Telemetry

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Measure round-trip time of an MQTT echo or `/api/app/health` ping and include `ping_ms` in `deskflow/status_update`. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `publishDeviceStatus()`

### DF-0784 — Automatic URL Trailing-Slash & HTTPS Normalization Helper

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Validate custom API URL inputs in Settings, auto-prepending `https://` for remote domains (allowing `http://` only for `localhost`/`127.0.0.1`/RFC1918 LAN IPs) and stripping trailing slashes.
- **Dependencies:** Existing Settings URL inputs

### DF-0785 — Split Read/Write Timeout Profiles (Fast Telemetry vs. Slow AI/OTA)

- **Category:** Networking, MQTT, WebSockets & Offline Resilience
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Give `/api/app/ai/chat`, `/timetable/upload-excel`, and `/ota/check-update` generous 30s–45s read timeouts while keeping 1s–5s fast timeouts on telemetry/health probes.
- **Dependencies:** Existing `ApiClientFactory` (8s timeout), `api_client.py` (10s timeout)

---

## 20. External Integrations & Webhooks

### DF-0786 — Browser Extension Companion Sync (Chrome / Firefox / Edge)

- **Category:** External Integrations & Webhooks
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Web, Backend, Android, Windows, Linux, macOS
- **Description:** Build/publish the WebExtension referenced in `openapi.yaml` that blocks distracting tabs during Focus Mode using `/api/focus/classify-url` and mirrors active study timer in the browser toolbar.
- **Dependencies:** Existing `/api/focus/classify-url`, `openapi.yaml`

### DF-0787 — Discord Rich Presence (RPC) Local Desktop Integration

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Connect to the local Discord IPC socket (`discord-ipc-0`) to display `"Focusing: Math Prep (18m left) • DeskFlow"` as live Discord Rich Presence activity.
- **Dependencies:** Existing Focus status

### DF-0788 — GitHub Notifications & PR Review Status on ESP32 `github` View

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Expand `/api/app/control/github/sync` to show open PRs, unread GitHub notifications, and CI build status on the ESP32 `github` view and `notif_ticker`.
- **Dependencies:** Existing `drawGitHubView`, `/api/app/control/github/sync`

### DF-0789 — Notion Database Two-Way Task & Study Note Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Connect a Notion integration token on the backend to pull "Today" tasks into DeskFlow Sticky Notes and push completed Focus session logs back to a Notion study tracker database.
- **Dependencies:** Existing Notes & Focus History APIs

### DF-0790 — Canvas LMS / Google Classroom Assignment Deadlines Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Import upcoming Canvas LMS / Google Classroom homework and quiz deadlines automatically into DeskFlow Countdowns and Calendar.
- **Dependencies:** Existing Countdowns & Calendar APIs

### DF-0791 — Todoist / Microsoft To Do / Google Tasks Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Sync a designated task list (e.g., `"DeskFlow"` tag) from Todoist or Google Tasks into Sticky Notes and ESP32 `notes` view.
- **Dependencies:** Existing Notes API

### DF-0792 — Pomodoro & Focus Webhook Outbound Triggers (Generic JSON POST)

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Let power users register outbound webhook URLs (n8n, Zapier, Make, custom scripts) triggered on `focus.started`, `focus.completed`, `alarm.triggered`, and `button.pressed`.
- **Dependencies:** DF-0171

### DF-0793 — Inbound Generic Webhook API for ESP32 Flash & Ticker

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Expose a scoped webhook endpoint (`POST /api/hooks/notify`) allowing CI pipelines, Uptime Kuma, or home servers to trigger `webhook_flash` and `notif_ticker` on the station.
- **Dependencies:** Existing `webhook_flash`, `notif_ticker` in `khkt.ino`

### DF-0794 — Home Assistant MQTT Discovery (`homeassistant/light/...`)

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Publish optional Home Assistant MQTT Auto-Discovery payloads for the 24-LED RGB ring (Light entity), buzzer (Switch/Button), battery %, and Focus binary sensor. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `PubSubClient` in `khkt.ino`

### DF-0795 — WakaTime / IDE Coding Activity Sync to Focus Analytics

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Pull daily coding hours and top languages from WakaTime API (or local VS Code extension) to enrich Developer Study Dashboards and ESP32 `github` screen.
- **Dependencies:** Existing `/api/app/control/github/sync`

### DF-0796 — AnkiConnect Local Desktop Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, ESP32
- **Description:** Query local Anki (`http://127.0.0.1:8765` AnkiConnect) from desktop DeskFlow clients to show due review card count on Dashboard and ESP32 `main` view.
- **Dependencies:** Existing desktop clients

### DF-0797 — Obsidian Local REST API / Vault Sync Plugin Bridge

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Push daily Focus session summaries and completed tasks directly into today's Obsidian Daily Note via local file append or Local REST API.
- **Dependencies:** DF-0564

### DF-0798 — Philips Hue / Yeelight / Tuya Desk Room Light Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Windows, Linux, macOS
- **Description:** Mirror DeskFlow Focus/Break/Alarm lighting scenes to local LAN Philips Hue or Yeelight room bulbs alongside the ESP32 24-LED ring.
- **Dependencies:** DF-0172

### DF-0799 — Discord Bot Two-Way Interactive Study Card Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend
- **Description:** Enhance the companion Discord bot integration so users can pin notes, check ESP32 battery/screen view, and answer Focus challenges via Discord DM/slash commands seamlessly.
- **Dependencies:** Existing Discord `/pair` workflow

### DF-0800 — Telegram Bot Notifications & Remote Quick Commands

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Allow linking a Telegram bot chat ID for instant alerts on server health, missed alarms, or sending quick notes straight to the ESP32 screen.
- **Dependencies:** Existing Backend notification system

### DF-0801 — Apple Health / Google Health Connect Focus Mindful Minutes Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, macOS
- **Description:** Optionally log completed breathing exercises and uninterrupted Focus sessions as Mindful Minutes in Google Health Connect (Android) or HealthKit (macOS/iOS).
- **Dependencies:** DF-0031

### DF-0802 — Slack / Microsoft Teams Automatic "In Focus" Status Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Windows, Linux, macOS
- **Description:** Set Slack or Teams user status to `"Focusing until HH:MM"` with snoozed notifications when DeskFlow Focus Mode starts and clear on unlock.
- **Dependencies:** Existing `/api/focus/status`

### DF-0803 — RSS / Study News & Contest Ticker Feed on ESP32

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Allow subscribing to 1–2 lightweight RSS feeds (school announcements, LeetCode daily problem title, tech news) displayed cleanly in the ESP32 bottom ticker during breaks.
- **Dependencies:** Existing `notif_ticker` in `khkt.ino`

### DF-0804 — LeetCode / Codeforces Daily Problem & Contest Countdown Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32, Android, Windows, Linux, macOS
- **Description:** Auto-import upcoming Codeforces/AtCoder contests into DeskFlow Countdowns and display today's LeetCode daily problem difficulty on the ESP32 ticker.
- **Dependencies:** Existing Countdowns API

### DF-0805 — GitLab & Gitea Self-Hosted CI Status Parity

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Support GitLab/Gitea project pipeline badges alongside GitHub in the ESP32 `github` / Dev CI view.
- **Dependencies:** Existing `drawGitHubView` in `extra_views.h`

### DF-0806 — IFTTT / n8n Official Webhook Templates & Documentation

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Web
- **Description:** Provide ready-to-import n8n/IFTTT workflow JSON blueprints demonstrating DeskFlow triggers (exam countdown alerts, rain LED, study logging).
- **Dependencies:** DF-0792, DF-0793

### DF-0807 — Pomodoro Forest / Beeminder / Habitica Goal Hook

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Send completed daily Pomodoro counts to Habitica or Beeminder APIs to earn external habit rewards automatically.
- **Dependencies:** Existing Focus History

### DF-0808 — Trello / Linear Issue Pinning to ESP32 Sticky Note

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Pull assigned `"In Progress"` cards from Linear or Trello and let the user pin the active ticket directly onto the ESP32 OLED.
- **Dependencies:** Existing `pinNote`

### DF-0809 — Outlook / Microsoft 365 Calendar Integration Alongside Google Calendar

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Add Microsoft Graph OAuth calendar sync so students and developers using school Microsoft 365 accounts get full calendar parity.
- **Dependencies:** Existing `/api/app/calendar/*`

### DF-0810 — Web Dashboard SPA (`https://df.api.thetechdude.io.vn`) Unified Control

- **Category:** External Integrations & Webhooks
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** Web, Backend
- **Description:** Maintain a responsive Web Control Center sharing `tokens.json` design tokens and QR session approval for Chromebook or library browser access.
- **Dependencies:** Existing `shared/design-tokens/tokens.json`

### DF-0811 — OBS Studio WebSocket "On Air / Recording" Desk Indicator

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, ESP32
- **Description:** Connect desktop clients to local OBS WebSocket (`4455`) to turn the ESP32 LED ring solid red and show `"RECORDING / LIVE"` when streaming or recording a tutorial.
- **Dependencies:** Existing `lamp/color`, `notif_ticker`

### DF-0812 — VS Code / JetBrains IDE Extension ("Focus & Pin Code Note")

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Backend
- **Description:** Build an IDE plugin letting developers start a DeskFlow 25m/50m Focus sprint, see remaining time in the IDE status bar, and pin `TODO:` lines straight to the ESP32.
- **Dependencies:** Existing `/api/focus/enable`, `/api/app/control/notes`

### DF-0813 — Raycast / Alfred / GNOME Extension Quick Actions

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** macOS, Linux
- **Description:** Ship lightweight launcher scripts for Raycast (macOS) and GNOME/Rofi (Linux) calling DeskFlow CLI/REST actions in 1 keystroke.
- **Dependencies:** DF-0316, DF-0349

### DF-0814 — Windows PowerToys Run / Command Palette Plugin

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Add a PowerToys Run plugin (`df focus 25`, `df led off`, `df note ...`) for instant Windows keyboard control without opening the main WinUI window.
- **Dependencies:** Existing `DeskFlowApiClient.cs`

### DF-0815 — Steam / Discord Game Activity Auto-Suppress Focus Prompt

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Respect explicit gaming sessions outside scheduled study hours by pausing non-urgent study nudges while full-screen games are running.
- **Dependencies:** DF-0288

### DF-0816 — YouTube Music / Apple Music Web Companion Bridge

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Web, Backend, ESP32
- **Description:** Allow the browser extension to report YouTube Music or SoundCloud now-playing track info and timestamps to the ESP32 `lyrics`/`vinyl` views.
- **Dependencies:** DF-0786, DF-0647

### DF-0817 — IFTTT / Smart Plug Integration for Desk Lamp / Fan Power

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, ESP32
- **Description:** Trigger a Tasmota/ESPHome smart plug over LAN HTTP or backend webhook when a Focus session starts or bedtime alarm turns off.
- **Dependencies:** DF-0172

### DF-0818 — School Portal / Moodle ICS Auto-Import Helper

- **Category:** External Integrations & Webhooks
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Provide a guided Moodle/university calendar `.ics` feed setup flow with automatic assignment deadline extraction into Countdowns.
- **Dependencies:** Existing `ical_url` config

### DF-0819 — Pomodoro CSV / Google Sheets Auto-Append Integration

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Automatically append each completed Focus session row (`date`, `duration`, `subject`, `rating`) to a linked Google Sheet via OAuth.
- **Dependencies:** Existing Google OAuth setup

### DF-0820 — Uptime Kuma / Prometheus `/metrics` Scrape Endpoint on Backend

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend
- **Description:** Expose optional authenticated Prometheus metrics (`/metrics`) for self-hosters monitoring DeskFlow MQTT queue depth, connected stations, and HTTP latency.
- **Dependencies:** Existing `/api/app/health`

### DF-0821 — Email-to-Sticky-Note Forwarding Alias

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend
- **Description:** Generate a private inbound webhook/email alias allowing important school notices to be forwarded and summarized directly into a DeskFlow note.
- **Dependencies:** DF-0134

### DF-0822 — Stream Deck / Loupedeck Official Action Profile

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, macOS
- **Description:** Publish a Stream Deck plugin/icon pack calling DeskFlow REST endpoints to display live Pomodoro countdown and toggle ESP32 views/LEDs on physical LCD keys.
- **Dependencies:** Existing REST API

### DF-0823 — Spotify Podcast / Audiobook Chapter Bookmark Sync

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Save a timestamped Sticky Note (`"Podcast @ 34:12 — key quote"`) directly from the Spotify player screen in one click.
- **Dependencies:** Existing Spotify + Notes APIs

### DF-0824 — QR Code Business/Study Card Generator in Tools

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Generate downloadable QR codes for arbitrary URLs, Wi-Fi shares, or study links using the built-in QR libraries across platforms.
- **Dependencies:** Existing QR renderers

### DF-0825 — Public Read-Only "Study With Me" Live Status Embed Widget

- **Category:** External Integrations & Webhooks
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Web, Backend
- **Description:** Let streamers or bloggers embed an opt-in `/api/public/status` live badge showing current Pomodoro timer, study subject, and current track without exposing private notes.
- **Dependencies:** Existing `/api/public/status`

---

## 21. UI/UX, Design Tokens & Localization

### DF-0826 — Enforce `shared/design-tokens/tokens.json` Code Generation Across All 4 Apps

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Cross-platform
- **Description:** Generate Kotlin (`Color.kt`/`Shape.kt`), C# XAML brushes, Linux `CUSTOM_CSS`, SwiftUI `Color` extensions, and ESP32 RGB565 theme constants directly from `shared/design-tokens/tokens.json`.
- **Dependencies:** Existing `shared/design-tokens/tokens.json`

### DF-0827 — Unify `stationViews` (9 -> 18) and `clockStyles` in `tokens.json`

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Update `tokens.json` `stationViews` to list all 18 implemented ESP32 views (`calendar`, `vinyl`, `matrix`, `github`, `formulas`, `game`, `analog`, `lunar`, `stopwatch`, etc.) and drive every client's Display Switcher from it.
- **Dependencies:** Existing `tokens.json`, `VIEW_MENU_ITEMS` in `khkt.ino`

### DF-0828 — Consistent 4:3 OLED/TFT Simulator Components Across All 4 Clients

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Upgrade the simulated 240×320 TFT previews on all 4 platforms to accurately mirror clock style, accent hex, dark/light mode, pinned note, and active view identically to `khkt.ino`.
- **Dependencies:** Existing OLED Simulator views

### DF-0829 — Shared Multilingual String Catalog Audit & Zero-Fallback Linter

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add a CI script checking `AppStrings.kt`, `values-vi/strings.xml`, Win `Strings.cs`, Linux `i18n.py`, macOS `Localization.swift`, and ESP32 `tr()` for missing keys or untranslated strings.
- **Dependencies:** Existing i18n files across all 5 targets

### DF-0830 — Independent App Language vs. ESP32 Station Language Clarity

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Fix current coupling where changing language on Windows (`MainWindow.xaml.cs` lines 2330–2381) silently overwrites both `Language` and `Esp32Language`, offering a clear "Sync Station Language" toggle instead.
- **Dependencies:** Existing language selectors

### DF-0831 — Additional UI Languages (Japanese, Korean, French, Spanish)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Structure client localization tables for community-contributed translations beyond Vietnamese and English (with UTF-8 fallback guidelines for the 240×320 ESP32 font).
- **Dependencies:** DF-0829

### DF-0832 — Custom Accent Theme Presets (Gold Amber, Ocean Cyan, Matcha, Rose, Mono)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Allow users to switch app accent palettes beyond the default Amber Gold (`#FAC772`) while preserving contrast ratios.
- **Dependencies:** Existing `tokens.json`

### DF-0833 — Interactive Empty States with Direct Onboarding Actions

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Replace blank lists (No Notes, No Alarms, Calendar Not Connected, Spotify Idle) with helpful illustrated empty cards and 1-click primary action buttons.
- **Dependencies:** Existing UI screens

### DF-0834 — Unified Confirmation Dialog Style & Destructive Action Undo

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Standardize delete confirmations and post-action banners/toasts across all 4 clients so deleting notes, countdowns, or alarms feels consistent and safe.
- **Dependencies:** Existing confirm dialogs

### DF-0835 — Skeleton Loading Shimmers Instead of Blank Flicker on Refresh

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show subtle animated skeleton placeholders during initial fetch of Timetable, Calendar, and Telemetry cards on app launch.
- **Dependencies:** Existing UI screens

### DF-0836 — Customizable Dashboard Card Order & Visibility

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Allow hiding unused Dashboard cards (e.g., hide Server Stats or Spotify if unused) and reordering priority cards per device.
- **Dependencies:** Existing Dashboard screens

### DF-0837 — Smooth 12/24-Hour Time Format Preference Across All Apps & ESP32

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Propagate a unified `12h` / `24h` time display preference across alarms, calendar times, weather intervals, and the ESP32 `ClockConfig.timeFormat`.
- **Dependencies:** Existing `ClockConfig.timeFormat`

### DF-0838 — Consistent App Icon & Brand Asset Pipeline (`deskflow-icon.svg`)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add a script generating Android adaptive mipmap PNGs, Windows `.ico`/Store logos, macOS `.icns`, and Linux `.svg` from the single canonical `shared/assets/deskflow-icon.svg`.
- **Dependencies:** Existing `shared/assets/deskflow-icon.svg`

### DF-0839 — First-Launch Interactive Pairing & Feature Tour on Desktop

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Bring Android's `OnboardingScreen.kt` 3-slide visual introduction (Focus Lock, ESP32 Station, TKB/Calendar) to Windows, Linux, and macOS pairing gates.
- **Dependencies:** Existing `OnboardingScreen.kt`, desktop pairing gates

### DF-0840 — Clock Style Studio Live Interactive Preview on All Desktop Clients

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Render true live previews of all 7 watch faces (`Digital Classic`, `Minimal`, `Neon`, `Analog`, `Flip`, `Binary`, `Word`) using the user's chosen `accent_color` and `12h/24h` format.
- **Dependencies:** Existing Clock Style Studio panels

### DF-0841 — Compact vs. Comfortable Density Mode on Desktop

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Provide a "Compact Density" layout switch for smaller 13-inch laptop screens to fit more notes, alarms, and telemetry cards without scrolling.
- **Dependencies:** Existing desktop layouts

### DF-0842 — Inline Validation Feedback on All Forms (Date, Time, Hex, URL)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show live inline field validation messages (`HH:MM`, `YYYY-MM-DD`, `#RRGGBB`, pairing code >=6 alphanumeric) before form submission instead of relying on server 400 errors.
- **Dependencies:** Existing input forms

### DF-0843 — Tactile / Sound-Effect Optional UI Micro-Interactions

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add subtle completion animations (checkmark bounce, progress ring glow) when tasks, Focus sessions, or math challenges succeed.
- **Dependencies:** Existing UI animations

### DF-0844 — Smart Date Formatting ("Today", "Tomorrow", "In 3 days")

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Format upcoming Calendar dates, Exam Countdowns, and Activity timestamps using localized relative labels (`Hôm nay` / `Today`, `Ngày mai` / `Tomorrow`).
- **Dependencies:** Existing i18n layers

### DF-0845 — Guided QR Pairing Troubleshooting Tips Inline

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show clear context-sensitive hints on the Pairing Gate ("Code expires in 5 min", "Ensure Discord `/pair` full-access flag is on", "Clock skew check") when pairing fails.
- **Dependencies:** Existing `ERROR_CODE_MESSAGES`

### DF-0846 — Custom ESP32 `Main Dashboard` Widget Layout Selector

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Let users choose which 2 info blocks appear below the clock on the ESP32 `main` view (e.g., `Weather + Next TKB`, `Pinned Note + Countdown`, or `Focus + Spotify`). `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `main` view in `khkt.ino`

### DF-0847 — Desktop Sidebar Collapse / Icon-Only Rail Toggle

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Allow collapsing the desktop navigation sidebar to icon-only mode (`64px`) while preserving tooltips and live Focus/Connection indicators.
- **Dependencies:** Existing `NavigationView` (Win), `Paned` (Linux), `NavigationSplitView` (Mac)

### DF-0848 — Unified Error Banner With "Retry" & "Copy Details" Action

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Equip every error `InfoBar`/`Toast`/`Snackbar` with a direct "Retry" button and optional technical code expander so users recover cleanly from transient network blips.
- **Dependencies:** Existing error banners

### DF-0849 — Waterdrop Navigation Bar Customization on Android

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Allow users to pick which 5 tabs populate `WaterdropNavigationBar` (e.g., swapping `Timetable` for `Calendar` or `Dashboard`) and toggle bottom vs. top placement cleanly.
- **Dependencies:** Existing `WaterdropNavigationBar.kt`, `navBarPosition`

### DF-0850 — Smooth Cross-Fade Transitions on ESP32 View Switches

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Implement the currently-empty `playSlideTransition()` stub in `v24_views.h` with a fast horizontal wipe bar on the ST7789 without blocking loop responsiveness. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `playSlideTransition()` stub in `v24_views.h`

### DF-0851 — Weather Unit Toggle (`°C` vs `°F`, `km/h` vs `mph`)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32, Backend
- **Description:** Support switching metric (`°C`, `km/h`) and imperial (`°F`, `mph`) display units consistently across all Weather views and ESP32 header.
- **Dependencies:** Existing Weather Forecast UI

### DF-0852 — Calendar First-Day-of-Week Setting (Monday vs Sunday)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Allow configuring whether monthly Calendar grids start on Monday (`T2` standard in Vietnam) or Sunday (`CN`) across all apps and `drawCalendarView()` on ESP32.
- **Dependencies:** Existing Calendar grids

### DF-0853 — Printable Weekly Timetable & Study Plan PDF Export

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Export the weekly TKB + Exam Countdowns + Study Goals as a clean printable A4 PDF card to pin beside the physical desk.
- **Dependencies:** Existing TKB & Countdowns

### DF-0854 — Consistent Pairing QR Dialog Countdown Timer Across Desktop

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Show remaining validity seconds (`expires_in`) and an automatic "Refresh QR" button on desktop QR pairing gates before sessions expire.
- **Dependencies:** Existing `create_pair_session`

### DF-0855 — Visual Accent Color Sync Between Clock Style & App Highlight

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Extend Linux's `clock_accent_provider` dynamic CSS preview highlight cleanly to Windows, macOS, and Android simulator frames.
- **Dependencies:** Existing `clock_accent_provider` in `window.py`

### DF-0856 — Clear Visual Distinction Between Active Focus Lock vs. Normal Mode

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Apply a subtle amber/crimson top status strip and lock badge in the window header whenever Focus Lock is active so users always know why closing is blocked.
- **Dependencies:** Existing Focus lock UI

### DF-0857 — Rich Tooltips & Keyboard Shortcut Cheat-Sheet Overlay (`?`)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Press `?` or `F1` on desktop to open a clean modal listing all DeskFlow keyboard shortcuts and ESP32 physical button hold gestures.
- **Dependencies:** Existing desktop apps

### DF-0858 — Animated "DeskFlow" Branded Splash / Empty-State Vector Art

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Replace raw emoji icons in desktop cards (`⏳`, `🖥️`, `🎵`, `⚙️`) with crisp native vector icons (`FluentIcon`, `Adw` symbolic icons, `SF Symbols`, Material Icons) for polished OS integration.
- **Dependencies:** Existing desktop UI templates

### DF-0859 — Sticky Note Character Counter & Multi-Line Truncation Warning

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show live character count (`64 / 160`) when composing a note intended for ESP32 pinning so important endings aren't clipped off the 240×320 TFT.
- **Dependencies:** Existing Notes input fields

### DF-0860 — Smart Contrast Checker on Custom LED / Clock Accent Hex Colors

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Warn when a user picks a near-black clock accent hex (e.g. `#050505`) for Dark Mode on the ESP32 TFT so digits never become unreadable.
- **Dependencies:** Existing Clock Style Studio color pickers

### DF-0861 — Drag-and-Drop Reordering for ESP32 Favorite Views

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Let users drag-reorder their preferred ESP32 view cycle sequence right inside the Display Switcher panel.
- **Dependencies:** DF-0403

### DF-0862 — Bilingual Search Aliasing (Search `"thời tiết"` or `"weather"`)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Index both Vietnamese and English keywords in the Command Palette (`Ctrl+K`/`Cmd+K`) and Control search bar regardless of active UI language.
- **Dependencies:** DF-0328, DF-0371

### DF-0863 — Smooth Theme Cross-Fade on Scheduled Dark Mode Switch

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Avoid jarring instant flashes when `ScheduledDarkModeEvaluator` crosses a boundary during active reading by animating background transitions smoothly.
- **Dependencies:** Existing `ScheduledDarkModeEvaluator`

### DF-0864 — Unified "What's New" Changelog Viewer Inside Settings

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Render recent entries from `CHANGELOG.md` / GitHub Releases directly inside an "About & What's New" sheet across all 4 clients.
- **Dependencies:** Existing `CHANGELOG.md`, release APIs

### DF-0865 — ESP32 Vietnamese Accent Font Completeness Audit (`vn_font.h`)

- **Category:** UI/UX, Design Tokens & Localization
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Audit and generate any missing uppercase/lowercase Vietnamese glyph codepoints and punctuation (`–`, `•`, `°`, `₫`) in `vn_font.h` so quotes, calendar events, and lyrics never render tofu boxes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `vn_font.h`

---

## 22. Accessibility & Ergonomics

### DF-0866 — Full Screen Reader Semantic Labels (`TalkBack`, `Narrator`, `Orca`, `VoiceOver`)

- **Category:** Accessibility & Ergonomics
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add descriptive `contentDescription`, `AutomationProperties.Name`, GTK `Accessible` labels, and SwiftUI `.accessibilityLabel` across every icon button, LED swatch, and OLED preview card.
- **Dependencies:** Existing UI components

### DF-0867 — Reduced Motion Mode Respecting OS Preferences

- **Category:** Accessibility & Ergonomics
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Honor OS "Reduce Motion" settings (`ANIMATOR_DURATION_SCALE`, `UISettings.AnimationsEnabled`, `gtk-enable-animations`, `accessibilityReduceMotion`) to disable slide transitions, pulsing rings, and rapid LED animations.
- **Dependencies:** Existing animations & `clockCfg.animationEnabled`

### DF-0868 — High-Contrast UI Theme & Dyslexia-Friendly Font Option

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Offer an optional high-contrast border/text palette and OpenDyslexic / Atkinson Hyperlegible font option for long study sessions.
- **Dependencies:** Existing `tokens.json` themes

### DF-0869 — Large-Print / "Senior & Low-Vision" Mode on ESP32 Display

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add an accessibility toggle on ESP32 boosting clock, sticky note, and TKB text to minimum `textSize >= 2` with high-contrast yellow-on-black palette. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` display views

### DF-0870 — Color-Blind Safe Status Indicators (Icons + Shapes, Not Just Green/Red)

- **Category:** Accessibility & Ergonomics
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Pair every color-coded status (Online/Offline, CI Pass/Fail, Focus Work/Break, Math Right/Wrong) with distinct icons/shapes (`✓`/`✕`, solid/dashed borders) for deuteranopia/protanopia clarity.
- **Dependencies:** Existing status badges

### DF-0871 — Full Tab-Order & Keyboard-Only Navigation Audit on Desktop

- **Category:** Accessibility & Ergonomics
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Verify focus rings, logical Tab/Shift+Tab ordering, and Space/Enter activation for every custom clickable card (e.g., clock style cards, LED preset swatches) on desktop.
- **Dependencies:** Existing desktop XAML/GTK/SwiftUI views

### DF-0872 — Adjustable UI Font Scaling Slider (85% – 150%)

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Support dynamic font scaling cleanly without clipping buttons or cards when users configure 130%–150% OS text size.
- **Dependencies:** Existing layouts

### DF-0873 — Audio-Free Visual Alarm & Timer Accessibility Mode (Deaf / Hard-of-Hearing)

- **Category:** Accessibility & Ergonomics
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Pair muted buzzers with full-screen desktop flash banners, strong Android vibration patterns, and unmistakable ESP32 amber/cyan screen alerts (with optional strobe-safe slow pulse).
- **Dependencies:** DF-0506, Existing `buzzer_enabled`

### DF-0874 — Ergonomic Eye-Strain Blue-Light Reduction Evening Schedule

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Automatically warm up both the ESP32 TFT palette (`themeText` soft cream `#FDF6E2` instead of harsh `#FFFFFF`) and the LED ring (`2700K`) after 21:00.
- **Dependencies:** Existing `tokens.json` `#FDF6E2`, `updateThemePalette()`

### DF-0875 — One-Handed Bottom-Reach Sheet Layout on Large Android Phones

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Keep primary confirm buttons, math challenge numpads, and quick toggles in the lower half of modal sheets (`ModalBottomSheet`) for comfortable one-handed mobile use.
- **Dependencies:** Existing `DeskFlowUnifiedScreen.kt`, `ControlScreen.kt`

### DF-0876 — Custom Math Challenge Custom Numeric Keypad (No Keyboard Pop Delay)

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Include an optional large tactile on-screen number pad inside `ChallengeDialog` and `ActiveAlarmCard` for groggy 6 AM wake-up solving without tiny IME keys.
- **Dependencies:** Existing `ChallengeDialog.kt`

### DF-0877 — ESP32 Long-Press Timing Customization (500ms / 800ms / 1200ms)

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Let users with motor tremor or slower reaction times configure button debounce and long-press hold thresholds (`700ms`/`800ms` currently hardcoded) in Hardware Settings. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleHardwareButtons()` in `khkt.ino`

### DF-0878 — Live Focus Screen Reader Countdown Announcements (Every 5m / 1m)

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Post polite accessibility live-region announcements at 5m, 1m, and completion milestones rather than spamming screen readers every 1 second.
- **Dependencies:** DF-0866

### DF-0879 — Ergonomic Desk Break Micro-Exercise Animations

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Show 3 simple illustrated neck, wrist, and eye-relaxation stretches during Pomodoro 5-minute breaks to prevent repetitive strain injury.
- **Dependencies:** DF-0063

### DF-0880 — Left-Handed / Mirrored ESP32 Button Mapping Option

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Allow swapping `BTN_PREV` and `BTN_NEXT` functions in firmware settings for left-handed desk placement or rotated enclosures. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleHardwareButtons()`, DF-0385

### DF-0881 — Tactile Buzzer Click Feedback Toggle for Hardware Navigation

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Keep `navBeepEnabled` cleanly decoupled from `buzzerEnabled` so visually impaired users can retain subtle 15ms click confirmations while muting loud alerts. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `navBeepEnabled` in `khkt.ino`

### DF-0882 — VoiceOver / Narrator Summary Shortcut for Dashboard ("Read Status")

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Add a single "Read Ecosystem Summary" accessible action summarizing Focus state, ESP32 battery, next TKB lesson, and weather in one clean sentence.
- **Dependencies:** DF-0866

### DF-0883 — Focus Lock Safe-Exit Accessibility Override Note

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Ensure `ChallengeDialog` and Focus unlock buttons are always keyboard-focusable and reachable by VoiceOver/TalkBack/Switch Access even while always-on-top lock is active.
- **Dependencies:** Existing Focus lock dialogs

### DF-0884 — Simplified "Minimal Distraction" App UI Mode

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Offer a toggle hiding Arcade Games, Quote cards, and complex telemetry charts for ADHD/neurodivergent users who prefer a calm timer + task list only.
- **Dependencies:** DF-0836

### DF-0885 — Morse Code Visual Captioning Accessibility Banner

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Display real-time scrolling visual captions alongside Morse playback so deaf or muted users can read Morse patterns effortlessly.
- **Dependencies:** Existing Morse Studio

### DF-0886 — Adjustable Animation Speed for ESP32 Flip/Analog Clocks

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Honor `ClockConfig.animationSpeed` (`0.5`–`2.0`) and `animationEnabled = false` consistently across `flip`, `analog`, `matrix`, and `vinyl` views. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `ClockConfig` in `clock_styles.h`

### DF-0887 — High-Visibility Timer Contrast Mode During Focus

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Offer an ultra-legible giant-digit Focus timer card readable from 2+ meters away across the room.
- **Dependencies:** Existing Focus views

### DF-0888 — Ergonomic Water & Posture Nudge Sensitivity Schedule

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Allow customizing hydration/eye-rest intervals (20m / 30m / 45m / 60m / Off) rather than a fixed 45-minute constant.
- **Dependencies:** DF-0052

### DF-0889 — Clear Focus Lock Keyboard Trap Escape Explanation

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** When a user presses `⌘Q`/`Ctrl+Q`/`Alt+F4` during Focus lock, focus the inline Unlock Challenge input field immediately instead of silently ignoring the keystroke.
- **Dependencies:** Existing Focus lock handlers

### DF-0890 — Haptic Metronome Option on Android for Breathing Exercises

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Pulse soft increasing/decreasing Android vibrations during pre-session breathing exercises so users can close their eyes completely.
- **Dependencies:** DF-0031, DF-0238

### DF-0891 — Colorblind-Tested Default LED Status Palette Preset

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Android, Windows, Linux, macOS
- **Description:** Provide an Okabe-Ito colorblind-friendly status preset (`Blue` = Focus, `Orange` = Break, `Magenta` = Alert) for the 24-LED ring. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0480

### DF-0892 — Touch-Target Size Audit (>= 44–48dp) Across Android & Touch Desktops

- **Category:** Accessibility & Ergonomics
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows
- **Description:** Ensure all interactive chips, delete icons, and color swatches meet `48dp` minimum touch targets on Android and `44px` on Windows touchscreens.
- **Dependencies:** Existing UI screens

### DF-0893 — Low-Glare Warm-Paper Light Theme Variant

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Tune the warm `#FDFBF7` / `#F5EFE6` light tokens in `tokens.json` with an ultra-soft sepia e-reader variant for daylight outdoor study.
- **Dependencies:** Existing `tokens.json` light palette

### DF-0894 — ESP32 Contrast/Gamma Curve Selector for Clone ST7789 Panels

- **Category:** Accessibility & Ergonomics
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add an `invertDisplay(true/false)` and color-order (`RGB` vs `BGR`) toggle in Hardware Settings so off-the-shelf ST7789 breakout boards with inverted IPS matrices display true colors without recompiling. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `hwTft->invertDisplay(false)` in `khkt.ino`

### DF-0895 — Ergonomic "Desk Check-Out" End-of-Session Stretch & Shutoff Ritual

- **Category:** Accessibility & Ergonomics
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Walk through a 30-second evening wrap-up checklist (Stretch, Log progress, Turn off station LED, Check tomorrow's alarm).
- **Dependencies:** DF-0075

---

## 23. Security, Privacy & Token Protection

### DF-0896 — Cross-Platform Encrypted Credential Storage (DPAPI / Libsecret / Keychain)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Eliminate plaintext `device_token` storage across desktop OSes by unifying behind DPAPI (Windows), GNOME Keyring/SecretService (Linux), and macOS Keychain alongside Android's `EncryptedSharedPreferences`.
- **Dependencies:** DF-0263, DF-0303, DF-0341

### DF-0897 — Remove `WiFiClientSecure.setInsecure()` & Embed Root CA Bundle on ESP32

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Replace `client.setInsecure()` in `khkt.ino` and `extra_views.h` (pair-code, OTA binary fetch, screenshot upload) with a pinned root CA bundle (`esp_crt_bundle` / ISRG Root X1) so MITM attackers cannot serve malicious OTA firmware. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `WiFiClientSecure` calls in `khkt.ino`, `extra_views.h`

### DF-0898 — Cryptographic Signature Verification for ESP32 OTA Binaries

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Hard
- **Platforms:** ESP32, Backend, Cross-platform
- **Description:** Sign release firmware `.bin` artifacts in CI (Ed25519/ECDSA) and verify the signature in `performOtaUpdate()` or ESP-IDF secure boot before flashing. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `performOtaUpdate()`, `.github/workflows/release.yml`

### DF-0899 — Certificate / Public-Key Pinning (Backup Pins) in Mobile & Desktop Clients

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add configurable SPKI certificate pinning (primary + backup CA pins) for `df.api.thetechdude.io.vn` while keeping pinning disabled for local dev/custom LAN URLs.
- **Dependencies:** Existing HTTP client factories

### DF-0900 — Authenticate ESP32 HTTPS Requests (`pair-code`, `screenshot`, `ota-trigger`)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Issue a hardware-scoped Bearer/HMAC token during station provisioning so `screenshot`, `pair-code`, and `ota-trigger` calls in `khkt.ino` and `extra_views.h` are authenticated and bound to the owner's account. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 HTTPS calls

### DF-0901 — Enforce HTTPS for Non-Local `api_url` Configurations

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Reject plaintext `http://` base URLs for remote hosts across all 4 clients (allowing `http://` only for loopback `127.0.0.1` / `localhost`) so Bearer tokens never travel unencrypted over public networks.
- **Dependencies:** Existing URL validation in `SecurePreferences`, `ConfigStore`, `WindowsAppSettings`, `DeskFlowApiClient.swift`

### DF-0902 — Encrypt ESP32 Saved Wi-Fi Passwords (`NVS Flash Encryption`)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** ESP32
- **Description:** Enable ESP32 NVS encryption (`nvs_sec_cfg`) or AES-GCM wrapping with efuse-derived key for `wifiListJson` so physical flash dumps cannot trivially read saved Wi-Fi passphrases. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `wifiListJson` NVS storage in `khkt.ino`

### DF-0903 — Strip Wi-Fi Passwords & Sensitive Fields From Local Portal Responses

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Audit all `handleApi*` endpoints and `serverLogs` in `khkt.ino` to ensure Wi-Fi passphrases, pair codes, and broker credentials are never echoed back in `/api/logs` or HTTP responses. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleApiLogs`, `handleGetSavedWifi`

### DF-0904 — HTML Escaping & CSRF Protection on ESP32 Local Web Portal

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Escape SSID strings in `handleScanWifi()` / `handleGetSavedWifi()` (preventing stored XSS via malicious nearby Wi-Fi SSID names) and validate `Origin`/POST methods on mutating portal routes. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `handleScanWifi()`, `handleConnectWifi()` in `khkt.ino`

### DF-0905 — Cross-Client Token Redaction CI Unit Tests

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Port Linux's `test_1_valid_pairing_request_and_no_secret_leak_in_logs` log-redaction test to Android, Windows, and macOS test suites to guarantee `device_token` never leaks to diagnostic logs.
- **Dependencies:** Existing `test_linux_app.py`

### DF-0906 — Android `FLAG_SECURE` Option on Settings & Pairing Screens

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Set `WindowManager.LayoutParams.FLAG_SECURE` when displaying pairing QR codes, device tokens, or Google OAuth credential screens to block background task-switcher screenshots.
- **Dependencies:** Existing `MainActivity.kt`, `PairingScreen.kt`

### DF-0907 — Google OAuth `client_secret` Elimination via PKCE Native Flow

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Migrate user-supplied `google_client_id` + `google_client_secret` desktop/mobile setup to standard OAuth 2.0 PKCE or backend-managed multi-tenant OAuth so users never paste raw Client Secrets into app forms.
- **Dependencies:** Existing `/api/app/calendar/config`, `/oauth/start`

### DF-0908 — Remove Unauthenticated `deskflow/system/restart` MQTT Backdoor

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Remove or cryptographically authenticate `triggerEmergencyBackendRestart()` in `v24_views.h` so anyone on an unauthenticated MQTT broker cannot trigger a VPS backend restart. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `v24_views.h` line 114

### DF-0909 — Scoped API Tokens & Per-Device Permission Revocation Audit

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Let users inspect and downgrade individual paired device scopes (`focus`-only vs `control` vs `admin`) without forcing full unpair-and-repair cycles.
- **Dependencies:** Existing `scopes[]` architecture

### DF-0910 — Android `EncryptedSharedPreferences` Migration & Corruption Recovery

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Harden `SecurePreferences.kt` fallback (`deskflow_fallback_prefs`) by alerting the user if Keystore decryption fails instead of silently degrading to unencrypted storage, and re-encrypting upon Keystore recovery.
- **Dependencies:** Existing `SecurePreferences.kt`

### DF-0911 — Signed MQTT Command Envelopes (HMAC-SHA256 + Timestamp Nonce)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32, Backend
- **Description:** Wrap critical MQTT commands (`ota_update`, `pair_code_result`, `stop_alarm`, `hardware_settings`) in HMAC-SHA256 signed JSON envelopes using mbedTLS on ESP32 to prevent replay or spoofing attacks. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `onMqttMessage()` in `khkt.ino`

### DF-0912 — End-to-End Encrypted Sticky Notes & Personal Diary Mode

- **Category:** Security, Privacy & Token Protection
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Support optional client-side AES-GCM note encryption using a user passphrase for private non-station journal notes (keeping ESP32-pinned notes excluded or station-key wrapped).
- **Dependencies:** Existing Notes API

### DF-0913 — Privacy-Safe Telemetry Sanitization (Strip Hostnames/Usernames if Desired)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Add an `"Anonymous Device Name"` privacy switch so OS usernames inside machine hostnames (`MacBook-cua-...`) aren't sent in telemetry or pairing metadata.
- **Dependencies:** Existing `reportTelemetry`

### DF-0914 — Automatic Log Rotation & 7-Day Purge for Crash & HTTP Logs

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Cap `%LOCALAPPDATA%\DeskFlow\crash.log` and `ActivityStore` / diagnostic buffers to bounded size/age so old error logs never accumulate unbounded disk footprints or stale metadata.
- **Dependencies:** Existing `Program.WriteCrashLog`, `ActivityStore.kt`

### DF-0915 — Pairing Code Brute-Force Exponential Rate Limiting UI

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Enforce server-side IP/session lockouts after 5 invalid `/api/focus/pair` attempts and show a clear cooldown timer in client pairing forms.
- **Dependencies:** Existing `/api/focus/pair`

### DF-0916 — One-Click "Wipe Local Data & Unpair" Panic Reset

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Clear `device_token`, cached notes/calendar/activity logs, and custom preferences cleanly on logout/unpair so shared lab PCs retain zero leftover user data.
- **Dependencies:** Existing `clearAuth()`

### DF-0917 — Privacy Blur on Desktop Window During Screen Sharing / OS Idle

- **Category:** Security, Privacy & Token Protection
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS
- **Description:** Optionally blur private Sticky Notes and Calendar event titles when OBS/Zoom screen sharing is detected or via a quick privacy-shield button (`Ctrl+Shift+P`).
- **Dependencies:** DF-0811

### DF-0918 — Strict JSON Input Size & Schema Bounds on ESP32 MQTT Parser

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Validate string lengths, hex color regex (`#[0-9A-Fa-f]{6}`), numeric ranges, and OTA URL allowlist (`https://df.api.thetechdude.io.vn/...` or trusted GitHub Releases) before acting on MQTT messages. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `onMqttMessage()` in `khkt.ino`

### DF-0919 — ESP32 HTTP OTA Host Allowlist Enforcement

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Restrict `performOtaUpdate()` so it refuses `http://` URLs or arbitrary third-party domains not matching the configured DeskFlow API/release origin. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `performOtaUpdate()` in `khkt.ino`

### DF-0920 — Dependency Vulnerability & License Scanning (`Dependabot` + SBOM)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add GitHub Dependabot and CI dependency-audit checks (`gradle` dependency check, `dotnet list package --vulnerable`, `pip-audit`) across all 5 components.
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0921 — Reproducible Signed Checksums & Provenance Attestation in CI

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add GitHub `actions/attest-build-provenance` and unified release `SHA256SUMS.txt` across Android APK, Windows EXE/ZIP, Linux DEB/RPM/AppImage, macOS DMG/ZIP, and ESP32 `.bin`.
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0922 — Android App-Link / `network_security_config.xml` Cleartext Traffic Ban

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Add an explicit `network_security_config.xml` disabling cleartext HTTP globally (`cleartextTrafficPermitted="false"`) except explicit opt-in local RFC1918 LAN IP ranges for ESP32 direct portal sync.
- **Dependencies:** Existing `AndroidManifest.xml`

### DF-0923 — Windows SmartScreen Authenticode Code-Signing Support in CI

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Windows
- **Description:** Add optional Authenticode signing (`signtool` / Azure Trusted Signing) steps in `.github/workflows/release.yml` for `DeskFlow.exe` and `DeskFlow-*-windows-setup.exe`.
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0924 — macOS Hardened Runtime + App Sandbox Verification

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Verify `codesign --options runtime` hardened runtime flags and notarization stapling inside `verify_macos_bundle.sh` whenever signing credentials are present.
- **Dependencies:** Existing `verify_macos_bundle.sh`

### DF-0925 — Redacted Debug Bundle Sanitizer Utility

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Build a shared log-redaction filter stripping Bearer tokens, email addresses, OAuth codes, and home paths before users copy diagnostic logs into GitHub issues.
- **Dependencies:** DF-0255, DF-0280, DF-0322, DF-0380

### DF-0926 — User-Controlled Telemetry & Analytics Opt-Out Dashboard

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Provide a clear "Data & Privacy" control panel showing every piece of synced data (PC metrics, Spotify track, Calendar, Focus history) with granular toggles.
- **Dependencies:** DF-0688

### DF-0927 — ESP32 Wi-Fi Password Redaction on Serial Console (`Serial.printf`)

- **Category:** Security, Privacy & Token Protection
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Audit `Serial.print`/`addLog` calls in `khkt.ino` to verify Wi-Fi passwords, pair codes, and raw MQTT payloads containing sensitive calendar/note secrets are masked on USB serial output. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `addLog()` in `khkt.ino`

### DF-0928 — Session-Idle Auto-Lock for Sensitive Settings & Backup Export

- **Category:** Security, Privacy & Token Protection
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Require OS authentication (Windows Hello, Touch ID, Polkit/PAM, Android Biometric) before exporting unencrypted JSON backups or viewing Google OAuth client configs.
- **Dependencies:** DF-0229

### DF-0929 — Content Security Policy (CSP) on ESP32 Local Web Portal

- **Category:** Security, Privacy & Token Protection
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Web
- **Description:** Add `Content-Security-Policy: default-src 'self' 'unsafe-inline'` and `X-Frame-Options: DENY` headers to `server.send()` in `khkt.ino` to prevent clickjacking or external script injection on LAN. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` `WebServer`

### DF-0930 — Account Data Portability & Full Server Wipe Request Endpoint

- **Category:** Security, Privacy & Token Protection
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Provide a "Delete All Cloud Data" option in Settings alongside Backup Export so users have full GDPR-style control over their stored notes, history, and paired device records.
- **Dependencies:** Existing `/api/app/control/backup`

---

## 24. Reliability, Performance, Testing & Developer Tools

### DF-0931 — Automated Cross-Platform Contract Test Suite in GitHub Actions PRs

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Run Linux `unittest`, Windows `dotnet test`, Android `testDebugUnitTest`, macOS `swift test`, and ESP32 `arduino-cli compile` on every pull request (currently CI only builds on tag `v*` / `workflow_dispatch`).
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0932 — Local Python/FastAPI Mock Backend Server for Contributor Testing

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Backend, Cross-platform
- **Description:** Add a lightweight `scripts/mock_backend.py` implementing all DeskFlow REST endpoints on `http://127.0.0.1:8787` so developers can run and UI-test all 4 native clients locally without production access.
- **Dependencies:** DF-0747

### DF-0933 — ESP32 Host-Compiled Unit Tests (Native C++ / PlatformIO `unity`)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Extract pure firmware logic (`calculateBatteryPct`, `melodyParse`, `clockHexToRGB565`, `getFormattedClockTime`, lunar math, `tr()`) so `g++` / PlatformIO runs native unit tests in CI on Linux without hardware. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `firmware-esp32/khkt/`

### DF-0934 — Eliminate `khkt.ino.pre_validation_backup` & Enforce Clean Tree Check

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Remove the stale `firmware-esp32/khkt/khkt.ino.pre_validation_backup` snapshot from git and add a `.gitignore` / lint check preventing `.backup` files in firmware directories.
- **Dependencies:** Existing `firmware-esp32/khkt/`

### DF-0935 — Fix `sync_version.py` Coverage for All Hardcoded Version Strings

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Fix `DeskFlowApiClient.cs` (`"2.4.0"` in `CheckForUpdatesAsync`) and `DeskFlowInstaller.iss` (`"1.0.9"`) / `build_windows.ps1` (`"1.0.0"`) to read/sync from `VERSION` automatically via `sync_version.py`.
- **Dependencies:** Existing `scripts/sync_version.py`

### DF-0936 — ESP32 Heap Fragmentation & Memory Leak Guard (`ESP.getMaxAllocHeap()`)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Replace dynamic `String` concatenations in `khkt.ino` hot paths (`serverLogs`, `menuSignature`, `onMqttMessage`) with fixed-size `char` buffers / ring buffers to prevent long-uptime heap fragmentation. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino`

### DF-0937 — Linux & Windows `aiohttp`-Free / Cross-Platform Test Cleanliness

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux, Windows
- **Description:** Refactor the skipped `aiohttp` test in `linux/tests/test_linux_app.py` to run on stdlib `unittest` and ensure `dotnet test win/Tests/DeskFlow.Tests.csproj` runs cleanly in Linux CI too.
- **Dependencies:** Existing `test_linux_app.py`, `DeskFlow.Tests.csproj`

### DF-0938 — Android Compose UI Screenshot & Robolectric Tests

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android
- **Description:** Add Compose UI tests (`createComposeRule`) verifying Pairing Gate, Math Challenge dialog, Notes CRUD, and Bottom/Top NavBar switching on every PR.
- **Dependencies:** Existing `android-app/app/src/test/`

### DF-0939 — Windows WinUI 3 Headless UI Automation Test (`FlaUI` / Appium)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows
- **Description:** Automate Windows GUI launch, `--self-test`, tab navigation, and Focus lock `Closing` refusal verification on `windows-latest` CI runners.
- **Dependencies:** Existing `Program.cs` `--self-test`

### DF-0940 — macOS XCUITest Smoke Suite for MenuBarExtra & Focus Lock

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** macOS
- **Description:** Add `XCUITest` or expanded `SelfTestRunner.swift` assertions verifying `FocusWindowLock` `allowTermination()`, MenuBarExtra labels, and split-view navigation.
- **Dependencies:** Existing `SelfTestRunner.swift`, `DeskFlowTests.swift`

### DF-0941 — Shared MQTT Broker Simulator Script for Firmware Testing

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32, Cross-platform
- **Description:** Provide a CLI script (`scripts/mqtt_sim.py`) that simulates backend MQTT dispatches (weather, TKB, math alarm, lyrics, clock styles, OTA) against a local broker to test ESP32 firmware rapidly.
- **Dependencies:** DF-0748

### DF-0942 — ESP32 Virtual Wokwi / QEMU Headless Emulator Config (`wokwi.toml`)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add `wokwi.toml` + `diagram.json` modeling the exact ESP32 + ST7789 + 24-NeoPixel + Buzzer + 3-Button pinout (`khkt.ino`) so contributors can simulate firmware visually in VS Code/CI without physical hardware. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing pin definitions in `khkt.ino`

### DF-0943 — Android StrictMode & LeakCanary Debug Diagnostics

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Enable `StrictMode` disk/network main-thread detection and LeakCanary in debug builds to catch accidental main-thread I/O or `FocusNotificationService` leaks early.
- **Dependencies:** Existing `DeskFlowApp.kt`

### DF-0944 — Structured JSON Logging Option Across All Clients

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Emit structured machine-parseable log lines (`timestamp`, `level`, `component`, `endpoint`, `status`, `latency_ms`) for automated troubleshooting.
- **Dependencies:** Existing client loggers

### DF-0945 — Unified `DeskFlow` Developer CLI (`scripts/dfctl.py`)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add a developer utility script to check API health, inspect `openapi.yaml` vs client parity, run all available local test suites, and bump/sync versions safely.
- **Dependencies:** Existing `scripts/sync_version.py`

### DF-0946 — Windows & Linux Connection Pool Reuse (`SocketsHttpHandler` / `http.client`)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Windows, Linux
- **Description:** Ensure Windows `HttpClient` configures `PooledConnectionLifetime` / DNS refresh and Linux reuses keep-alive HTTPS sockets to eliminate 1s polling socket churn.
- **Dependencies:** Existing `DeskFlowApiClient.cs`, `api_client.py`

### DF-0947 — Android OkHttp Interceptor Performance & Retry Metrics

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Record p50/p95 HTTP latency and error rate in-memory inside `ApiClientFactory` for display in Android Diagnostics Settings.
- **Dependencies:** Existing `ApiClientFactory.kt`

### DF-0948 — Code Formatting & Static Analysis Gates (ktlint, ruff, swiftlint, clang-format)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add repository configuration files (`.editorconfig`, `ruff.toml`, `.swiftlint.yml`, `.clang-format`) and non-blocking CI lint checks for consistent style across all 5 languages.
- **Dependencies:** None

### DF-0949 — ESP32 Partition Table Optimization & Flash Size Budget Reporter

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Report firmware flash `%` and RAM `%` usage in CI step summaries after `arduino-cli compile` so oversized bitmap/font PRs never silently overflow `min_spiffs`.
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0950 — Graceful Shutdown & Thread Cancellation Audit on Desktop Clients

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS
- **Description:** Ensure all background worker threads (`_run_bg` in Linux, timers in Win/Mac) use cancellation tokens/daemon guards so closing the app never hangs waiting on a 10s HTTP timeout.
- **Dependencies:** Existing desktop lifecycle hooks

### DF-0951 — Automated Cross-Platform Screenshot Visual Regression Check

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Linux, Android, ESP32
- **Description:** Capture reference screenshots of Linux GTK4 `--self-test` pages and ESP32 Wokwi/offscreen `FullStripCaptureGFX` views to detect unintended UI layout regressions.
- **Dependencies:** DF-0339, DF-0942

### DF-0952 — Configurable In-App Mock/Demo Mode (No Backend Needed to Preview UI)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Add a `"Demo / Preview Mode"` option on the Pairing Gate that populates realistic mock TKB, Notes, Spotify, Weather, and Telemetry data so reviewers and new users can explore the UI immediately.
- **Dependencies:** Existing Pairing Gates

### DF-0953 — Automatic Core/Exception Breadcrumb Reporting (Opt-In Local Crash Bundle)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Capture uncaught exceptions with OS version, app version, and last 20 redacted API events into a local crash report prompt on next launch.
- **Dependencies:** Existing `Program.WriteCrashLog`

### DF-0954 — `README.md` & Platform Docs Automated Accuracy Check

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Add a CI script verifying that documented CLI flags (`--version`, `--self-test`, `--run-tests`), paths, and endpoint examples in `README.md` and `shared/api-contracts/` actually exist in code.
- **Dependencies:** Existing `README.md`, `MEMORY.md`

### DF-0955 — ESP32 Core Dump Capture to Flash (`esp_core_dump`) & Portal Download

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Save panic backtraces to NVS/flash core-dump partition on ESP32 crashes and expose the decoded crash summary on the `/api/logs` portal after reboot. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` portal

### DF-0956 — Incremental `PlatformIO` Build Alternative (`platformio.ini`)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Add a `platformio.ini` beside `khkt.ino` pinning exact tested versions of `Adafruit GFX`, `ST7789`, `NeoPixel`, `PubSubClient`, and `ArduinoJson` for fast deterministic builds. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `.github/workflows/release.yml` library list

### DF-0957 — Android ProGuard / R8 Keep-Rules Audit for `kotlinx.serialization`

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Verify `android-app/app/proguard-rules.pro` preserves all `@Serializable` DTOs and Retrofit service interfaces so enabling `isMinifyEnabled = true` works without runtime reflection crashes.
- **Dependencies:** DF-0227, Existing `proguard-rules.pro`

### DF-0958 — Linux `PyGObject` Type Stubs (`pygobject-stubs`) & `mypy` Static Type Check

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Linux
- **Description:** Add `mypy` / `pyright` configuration for `linux/src/deskflow/` so attribute typos across GTK4/Adwaita callbacks are caught statically before release.
- **Dependencies:** Existing `linux/src/deskflow/`

### DF-0959 — Windows Publish Directory Verification Script (`resources.pri` & VC++ DLLs)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Windows
- **Description:** Add a post-publish validation check in `build_windows.ps1` and CI verifying `resources.pri`, `DeskFlow.pri`, `vcruntime140.dll`, and `Assets\app.ico` exist inside `DeskFlow-win-x64` before zipping.
- **Dependencies:** Existing `.github/workflows/release.yml`, `build_windows.ps1`

### DF-0960 — Android Gradle Build Cache & Dependency Verification Locking

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android
- **Description:** Enable Gradle build caching and dependency verification checksums in `android-app/gradle/` for faster and supply-chain-safe CI APK builds.
- **Dependencies:** Existing `android-app/build.gradle.kts`

### DF-0961 — ESP32 MQTT Fuzz / Stress Test Harness

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Stress-test `onMqttMessage()` with malformed JSON, oversized 16 KB payloads, missing keys, and rapid burst view switches to verify zero panics or memory leaks.
- **Dependencies:** DF-0933

### DF-0962 — Cross-Platform `TimeSpan` & `ScheduledDarkModeEvaluator` Property Tests

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Exhaustively test all 1,440 minutes of the day (`00:00`–`23:59`) across overnight, same-day, equal, and malformed inputs on every client implementation.
- **Dependencies:** Existing `ScheduledDarkModeEvaluator` tests

### DF-0963 — REST API Latency Budget Telemetry & Slow-Endpoint Warning

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Flag endpoints exceeding 2,000 ms latency in diagnostic logs to help pinpoint slow backend queries (e.g., Calendar sync or weather API upstream hangs).
- **Dependencies:** Existing HTTP latency logging

### DF-0964 — Clean Automated Release Changelog Generation by Platform

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Cross-platform
- **Description:** Configure `.github/release.yml` categories (`Android`, `Windows`, `Linux`, `macOS`, `ESP32 Firmware`, `Bug Fixes`) so GitHub Release notes group changes cleanly per platform.
- **Dependencies:** Existing `.github/workflows/release.yml`

### DF-0965 — Unified Hardware Pinout & Wiring Verification Diagram (SVG)

- **Category:** Reliability, Performance, Testing & Developer Tools
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Generate an accurate SVG wiring schematic in `firmware-esp32/` matching exact `khkt.ino` GPIO pins (`CS=21, DC=19, RST=4, MOSI=23, SCLK=18, LED=2, BUZ=32, BAT=34, BTN=14/27/26`) and explicitly noting no DHT sensor is used.
- **Dependencies:** Existing `khkt.ino` pin definitions

---

## 25. Analytics, Gamification & Experimental Concepts

### DF-0966 — Unified Focus Analytics Dashboard (Daily, Weekly, Monthly, Subject Breakdown)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P1
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Visualize `/api/focus/history` with interactive bar/pie charts of total focus hours, session completion rate, best focus hour-of-day, and subject distribution.
- **Dependencies:** Existing `/api/focus/history`, DF-0033

### DF-0967 — GitHub-Style 365-Day Study Consistency Heatmap

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P1
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Render a year-long daily study intensity heatmap grid showing streaks, peak exam-cram weeks, and daily tooltips across desktop and mobile Analytics tabs.
- **Dependencies:** Existing `/api/focus/history`

### DF-0968 — DeskFlow XP, Study Ranks & Collectible Station Badges

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P2
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Award XP for completed Focus minutes, early morning alarm solves without snooze, and flashcard reviews, unlocking rank badges displayed on Dashboard and ESP32 boot/pet screens.
- **Dependencies:** DF-0966

### DF-0969 — Virtual Desk Pet Ecosystem Synced Across ESP32 & App Widgets

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Android, Windows, Linux, macOS, Backend
- **Description:** Evolve the ESP32 pixel pet (`DF-0391`) using earned Focus XP—unlocking seasonal hats (Tết, Christmas, Graduation), feeding it with completed Pomodoros, and showing it on mobile widgets.
- **Dependencies:** DF-0391, DF-0968

### DF-0970 — Friend Study Leaderboards (Opt-In Weekly Focus Hours)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Let opt-in study groups compare weekly Focus hours, streaks, and morning wake-up consistency via private invite codes.
- **Dependencies:** DF-0028, DF-0966

### DF-0971 — Focus Peak-Hour Chronotype Detector ("Morning Lark vs. Night Owl")

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Analyze session completion vs. abandonment rates by hour of day to identify the user's highest-flow 3-hour daily cognitive window.
- **Dependencies:** DF-0966

### DF-0972 — Subject Balance Radar Chart vs. Exam Countdown Proximity

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Plot studied hours per subject against upcoming exam urgency on a radar chart to catch neglected subjects early.
- **Dependencies:** DF-0033, DF-0966

### DF-0973 — Year-in-Review ("DeskFlow Wrapped") Annual Study Report

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS, Backend
- **Description:** Generate an interactive end-of-year / end-of-semester visual recap (total focus hours, longest streak, favorite study song, total math alarms solved, top ESP32 clock face).
- **Dependencies:** DF-0966

### DF-0974 — "Focus Coin" Virtual Economy for Unlocking Custom LED/Pet Themes

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Reward completed Pomodoros with coins spendable on custom ESP32 boot animations, pet accessories, and seasonal clock themes—keeping motivation playful without real-money microtransactions.
- **Dependencies:** DF-0968, DF-0969

### DF-0975 — Distraction Trigger Correlation Analysis (Weather / Music / Time)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Correlate early Focus session cancellations with music genre, late-night hours, or hot weather to uncover personal environmental bottlenecks.
- **Dependencies:** DF-0017, DF-0659

### DF-0976 — Pomodoro Rhythm Flow-State Score (Completion Without Pauses)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P2
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Compute a 0–100 Focus Quality Index combining uninterrupted block length, low app-switching distraction, and post-session rating.
- **Dependencies:** DF-0015, DF-0017

### DF-0977 — Cooperative Boss Battle Study Raid ("Defeat the Midterm Boss")

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Backend, Android, Windows, Linux, macOS, ESP32
- **Description:** Pool Pomodoro minutes across a 2–5 friend group toward a shared weekly "Boss HP" bar synced to everyone's ESP32 and dashboard before major exams.
- **Dependencies:** DF-0028, DF-0968

### DF-0978 — ESP32 Ambient Desk Mood Ring Based on Daily Progress

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32, Backend
- **Description:** Shift a subtle ambient LED hue spectrum across the day as daily study goal progress climbs from 0% (cool dawn blue) to 100% (radiant warm gold). `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0059

### DF-0979 — Experimental BLE Proximity Auto-Focus Lock ("Phone Left on Desk")

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** ESP32, Android
- **Description:** Use ESP32 Bluetooth Low Energy (BLE) RSSI beacon proximity to verify the paired phone stays placed beside (or away from) the station during Deep Work sessions. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing ESP32 BLE radio

### DF-0980 — Experimental DeskFlow Voice Assistant Wake-Word via ESP32-S3 (`ESP-SR`)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** ESP32
- **Description:** Run offline local wake-word recognition (`"Hi DeskFlow"`) on ESP32-S3 + `INMP441` microphone (`ESP-SR`) for hands-free `"Start 25m Focus"` or `"Lights Off"` without cloud audio recording. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0433, DF-0446

### DF-0981 — Experimental Local Network Peer-to-Peer Station Sync (No Cloud Server)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** Android, Windows, Linux, macOS, ESP32
- **Description:** Allow running a full self-contained DeskFlow ecosystem over home LAN where a desktop client acts as the local MQTT/HTTP coordinator with zero external VPS dependency.
- **Dependencies:** DF-0753, DF-0761

### DF-0982 — Experimental ESP32 Local WebAssembly / Lua Micro-App Sandbox

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** ESP32
- **Description:** Embed a lightweight Lua/Berry scripting VM on ESP32-S3 PSRAM allowing community creators to drop custom 240×320 station widgets and LED shaders without recompiling C++. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0433

### DF-0983 — Experimental Eye-Blink / Fatigue Reminder via Optional Laptop Webcam (On-Device)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** Windows, Linux, macOS
- **Description:** Opt-in strictly local MediaPipe eye-blink/slouch estimator (zero frames saved or uploaded) that nudges a 20-20-20 break when blink rate drops sharply late at night.
- **Dependencies:** DF-0052

### DF-0984 — Experimental Multi-Station Classroom / Study-Cafe Mode

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Backend, ESP32, Web
- **Description:** Synchronize 10+ ESP32 stations in a study hall or robotics lab to a single shared Pomodoro bell schedule and room-wide ambient LED cues.
- **Dependencies:** DF-0707

### DF-0985 — Experimental Pomodoro Heart-Rate / Stress Recovery Sync (Wearable)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android, macOS, Backend
- **Description:** Read resting heart rate / HRV trends from Wear OS / Health Connect to recommend longer breaks or breathing guides when cognitive fatigue spikes.
- **Dependencies:** DF-0231, DF-0801

### DF-0986 — Experimental Gesture-Controlled Lamp & View Switching (APDS9960 / ToF)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add an I2C APDS9960 gesture sensor above the ST7789 bezel so waving hand left/right flips station views and waving up/down dims the LED lamp touchlessly. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0432

### DF-0987 — Experimental Dynamic Adaptive Soundscape Synthesis in App

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Android, Windows, Linux, macOS
- **Description:** Generate procedural WebAudio/DSP rain + binaural 40 Hz gamma focus beats that shift seamlessly into warm drone chimes during breaks.
- **Dependencies:** DF-0646

### DF-0988 — Experimental ESP32 Arcade Two-Player Local Wireless Pong (ESP-NOW)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Connect two nearby DeskFlow ESP32 stations over ESP-NOW during study breaks for real-time 60fps 2-player Ping Pong using physical `PREV`/`NEXT` paddles. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `arcade_games.h` Ping Pong, DF-0473

### DF-0989 — Experimental Solar / Desk-Lamp Trickle-Charge Telemetry Study

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** ESP32
- **Description:** Add a compact 5V amorphous indoor solar panel trickle-charging prototype profile for e-paper companion tags (`DF-0451`). `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0451

### DF-0990 — Experimental Custom 3D-Printed DeskFlow Station Dock for Phone + Watch

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** ESP32
- **Description:** Release modular snap-fit side wings for the 3D-printed enclosure holding a smartphone (MagSafe/angled slot) and earbuds beside the ESP32 TFT screen. `[Feasibility: Requires additional components]`
- **Dependencies:** DF-0443

### DF-0991 — Experimental Focus "Time Capsule" Future-Self Encouragement Note

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Android, Windows, Linux, macOS, Backend, ESP32
- **Description:** Let students write an encouragement note at the start of semester scheduled to auto-pin onto their ESP32 station 3 days before their biggest Exam Countdown.
- **Dependencies:** Existing Notes & Countdowns APIs

### DF-0992 — Experimental AI-Generated Pixel Art Seasonal Badges on ESP32

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32
- **Description:** Push custom 32×32 RGB565 pixel-art holiday stamps (Mid-Autumn lantern, Tết apricot blossom, graduation cap) to the ESP32 `main` corner widget. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0421

### DF-0993 — Experimental "Silent Accountability" Live Desk Pulse Ring

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, ESP32
- **Description:** Show a tiny breathing star/LED dot on the station indicating how many friends in a private study circle are actively in Focus Mode right now. `[Feasibility: Firmware-only]`
- **Dependencies:** DF-0028

### DF-0994 — Experimental Study Session Replay Timeline Visualization

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Windows, Linux, macOS, Android
- **Description:** Plot a multi-track daily timeline showing Focus blocks, Spotify tracks played, TKB classes, and alarm wake-up time side by side.
- **Dependencies:** DF-0659, DF-0966

### DF-0995 — Experimental Predictive Exam Burnout & Rest-Day Recommender

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Medium
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Detect declining Focus Quality scores combined with rising late-night study hours and suggest an intentional recovery evening before burnout hits.
- **Dependencies:** DF-0976, DF-0148

### DF-0996 — Experimental Keyboard Typing Cadence Flow Estimator (Privacy-Local)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Windows, Linux, macOS
- **Description:** Measure aggregate typing/mouse activity cadence (counts per minute only—never keystrokes/content) locally to detect deep-coding flow vs. passive idle reading.
- **Dependencies:** DF-0037

### DF-0997 — Experimental Hardware E-Ink Desk Nameplate & Status Badge (`NFC Powered`)

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Hard
- **Platforms:** Android, ESP32
- **Description:** Support battery-free NFC-powered 1.54" e-paper desk tags updated by tapping an Android phone to display current study goal or student contact QR. `[Feasibility: Requires new hardware platform]`
- **Dependencies:** DF-0451

### DF-0998 — Experimental Automated Weekly PDF/Markdown Parent & Mentor Digest

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Easy
- **Platforms:** Backend, Android, Windows, Linux, macOS
- **Description:** Generate an opt-in shareable weekly summary card (total study hours, attendance/TKB adherence, streak) without exposing private sticky note contents.
- **Dependencies:** DF-0966

### DF-0999 — Experimental Open Plugin SDK for Custom Community Station Views

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P3
- **Difficulty:** Very Hard
- **Platforms:** Cross-platform, ESP32, Backend
- **Description:** Define a declarative JSON UI schema (`text`, `progress`, `sparkline`, `grid`) pushable via MQTT `deskflow/display` `custom_card` so community plugins (crypto/bus tracker/lab queue) render on ESP32 without flashing firmware. `[Feasibility: Firmware-only]`
- **Dependencies:** Existing `khkt.ino` display primitives

### DF-1000 — DeskFlow Ecosystem Unified State Simulator & Digital Twin

- **Category:** Analytics, Gamification & Experimental Concepts
- **Priority:** P2
- **Difficulty:** Hard
- **Platforms:** Cross-platform, Web, Backend
- **Description:** Provide a browser/desktop "DeskFlow Digital Twin" sandbox simulating a virtual ESP32 ST7789 screen, 24 NeoPixels, buzzer audio, and mock Android/PC clients interacting live for rapid UX prototyping and demos.
- **Dependencies:** DF-0747, DF-0748, DF-0932
