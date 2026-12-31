import SwiftUI
#if canImport(AVKit)
import AVKit
#endif
#if canImport(UIKit)
import UIKit
#endif

@main
struct DeskFlowIOSApp: App {
    @StateObject private var model = DeskFlowIOSAppModel()

    var body: some Scene {
        WindowGroup {
            ContentView()
                .environmentObject(model)
        }
    }
}

@MainActor
final class DeskFlowIOSAppModel: ObservableObject {
    let client = DeskFlowAPIClient()
    @Published var pairingCode = ""
    @Published var deviceName = "DeskFlow iPhone"
    @Published var noteDraft = ""
    @Published var countdownName = ""
    @Published var countdownDate = ""
    @Published var focusMinutes = 25
    @Published var focusReason = "Deep Work"
    @Published var challengeAnswer = ""
    @Published var challenge: FocusChallenge?
    @Published var standaloneFocus = StandaloneFocusSession()
    @Published var morsePattern = "... --- ..."
    @Published var melodyPresets: [DeskFlowMelodyPreset] = []
    @Published var selectedMelodyPresetId = "ode_to_joy"
    @Published var alarmTime = "06:30"
    @Published var alarmLabel = "Wake Up"
    @Published var lampBrightness: Double = 70
    @Published var selectedClockStyle = "digital_classic"
    @Published var spotifyVolume: Double = 70
    @Published var message: String?
    @Published var isWorking = false
    @Published private(set) var displayedRemainingSeconds = 0

    private var monitoringTask: Task<Void, Never>?

    var effectiveFocusActive: Bool {
        client.focusStatus.isActive || standaloneFocus.isActive
    }

    var effectiveRemainingSeconds: Int {
        if client.focusStatus.isActive {
            return displayedRemainingSeconds
        }
        return standaloneFocus.remainingSeconds
    }

    func pair() async {
        await run { [self] in
            _ = try await client.pair(code: pairingCode, deviceName: deviceName)
            pairingCode = ""
            deviceName = client.deviceName ?? deviceName
            message = "Paired with DeskFlow."
            await refreshState()
        }
    }

    func unpair() async {
        await run { [self] in
            try await client.unpair()
            displayedRemainingSeconds = 0
            message = "Device unpaired."
        }
    }

    func refresh() async {
        await refreshState(showMessage: true)
    }

    func refreshState(showMessage: Bool = false) async {
        guard client.isPaired, !isWorking else { return }
        await run { [self] in
            async let focus = client.fetchFocusStatus()
            async let notes = client.fetchNotes()
            async let countdowns = client.fetchCountdowns()
            async let station = client.fetchSystemStatus()
            let (f, _, _, _) = try await (focus, notes, countdowns, station)
            displayedRemainingSeconds = max(f.remainingSeconds ?? 0, 0)

            // Best-effort secondary endpoints so partial backend availability never blocks core state
            if let sp = try? await client.fetchSpotifyStatus(), let vol = sp.volume {
                spotifyVolume = Double(vol)
            }
            _ = try? await client.fetchAlarms()
            _ = try? await client.fetchTimetableToday()
            _ = try? await client.fetchDevices()
            if let st = try? await client.fetchSettings() {
                if let b = st.ledBrightness { lampBrightness = Double(b) }
                if let cs = st.clockStyle, !cs.isEmpty { selectedClockStyle = cs }
            }
            if showMessage { message = "DeskFlow refreshed." }
        }
    }

    func startMonitoring() {
        guard monitoringTask == nil else { return }
        monitoringTask = Task { [weak self] in
            guard let self else { return }
            await DeskFlowNotificationManager.shared.refreshStatus()
            await self.refreshState()
            var ticks = 0
            while !Task.isCancelled {
                try? await Task.sleep(nanoseconds: 1_000_000_000)
                guard !Task.isCancelled else { break }
                ticks += 1
                if self.client.focusStatus.isActive {
                    self.displayedRemainingSeconds = max(self.displayedRemainingSeconds - 1, 0)
                    if self.displayedRemainingSeconds == 0 {
                        await self.refreshState()
                    }
                } else if self.standaloneFocus.isActive {
                    self.standaloneFocus.tick()
                    if !self.standaloneFocus.isActive {
                        self.endLiveActivity()
                        self.message = "Standalone Focus session completed."
                    }
                }
                if self.client.isPaired && ticks % 30 == 0 {
                    await self.refreshState()
                }
            }
        }
    }

    func stopMonitoring() {
        monitoringTask?.cancel()
        monitoringTask = nil
    }

    func handleForeground() {
        Task { await refreshState() }
    }

    func startFocus() async {
        let mins = max(1, min(focusMinutes, 300))
        let reason = focusReason.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty ? "Deep Work" : focusReason
        if client.isPaired {
            await run { [self] in
                let status = try await client.startFocus(durationMinutes: mins, reason: reason)
                let rem = max(status.remainingSeconds ?? mins * 60, 0)
                displayedRemainingSeconds = rem
                await DeskFlowNotificationManager.shared.scheduleFocusComplete(inSeconds: rem, reason: reason)
                updateLiveActivity(reason: reason, remaining: rem, standalone: false)
                message = "Synced Focus Mode started (\(mins)m)."
            }
        } else {
            standaloneFocus.start(durationMinutes: mins, reason: reason)
            await DeskFlowNotificationManager.shared.scheduleFocusComplete(inSeconds: mins * 60, reason: reason)
            updateLiveActivity(reason: reason, remaining: mins * 60, standalone: true)
            message = "Standalone Focus started (\(mins)m — no hardware required)."
        }
    }

    func stopStandaloneFocus() {
        standaloneFocus.stop()
        DeskFlowNotificationManager.shared.cancelFocusNotifications()
        endLiveActivity()
        message = "Standalone Focus stopped."
    }

    func requestChallenge() async {
        await run { [self] in
            challenge = try await client.requestChallenge()
        }
    }

    func verifyChallenge() async {
        guard let challenge else { return }
        await run { [self] in
            let result = try await client.verifyChallenge(challengeId: challenge.challengeId, answer: Int(challengeAnswer) ?? 0)
            if result.correct {
                self.challenge = nil
                challengeAnswer = ""
                displayedRemainingSeconds = 0
                DeskFlowNotificationManager.shared.cancelFocusNotifications()
                endLiveActivity()
                message = "Focus Mode unlocked."
            } else {
                self.challenge = result.newChallenge
                message = "Incorrect answer."
            }
        }
    }

    func addNote() async {
        await run { [self] in
            _ = try await client.createNote(text: noteDraft)
            noteDraft = ""
        }
    }

    func deleteNote(_ note: DeskFlowNote) async {
        await run { [self] in
            _ = try await client.deleteNote(id: note.id)
        }
    }

    func addCountdown() async {
        await run { [self] in
            _ = try await client.createCountdown(name: countdownName, targetDate: countdownDate)
            countdownName = ""
            countdownDate = ""
        }
    }

    func deleteCountdown(_ countdown: DeskFlowCountdown) async {
        await run { [self] in
            _ = try await client.deleteCountdown(id: countdown.id)
        }
    }

    func spotifyCommand(_ cmd: String) async {
        await run { [self] in
            try await client.spotifyPlayback(command: cmd)
            _ = try? await client.fetchSpotifyStatus()
        }
    }

    func applySpotifyVolume() async {
        await run { [self] in
            try await client.setSpotifyVolume(Int(spotifyVolume))
            message = "Spotify volume set to \(Int(spotifyVolume))%."
        }
    }

    func switchView(_ view: String) async {
        await run { [self] in
            try await client.switchDisplayView(view)
            message = "Station view switched to \(view)."
        }
    }

    func applyClockStyle(_ style: String) async {
        selectedClockStyle = style
        await run { [self] in
            try await client.setClockStyle(style)
            message = "Clock style updated to \(style)."
        }
    }

    func toggleLamp(on: Bool) async {
        await run { [self] in
            try await client.setLampPower(on: on)
            message = on ? "Lamp turned on." : "Lamp turned off."
        }
    }

    func setLampColor(_ hex: String) async {
        await run { [self] in
            try await client.setLampColor(hex)
            message = "Lamp color set to \(hex)."
        }
    }

    func applyLampBrightness() async {
        await run { [self] in
            try await client.setLampBrightness(Int(lampBrightness))
            message = "Lamp brightness set to \(Int(lampBrightness))%."
        }
    }

    func sendMorse() async {
        await run { [self] in
            try await client.sendMorse(pattern: morsePattern)
            message = "Morse transmitted to DeskFlow speaker."
        }
    }

    func stopMorse() async {
        await run { [self] in
            try await client.stopMorse()
            message = "Morse playback stopped."
        }
    }

    func triggerBuzz() async {
        await run { [self] in
            try await client.triggerBuzz(durationMs: 250)
            message = "Test buzz dispatched to DeskFlow speaker."
        }
    }

    func loadMelodyPresets() async {
        if let presets = try? await client.fetchMelodyPresets(), !presets.isEmpty {
            melodyPresets = presets
            if !presets.contains(where: { $0.id == selectedMelodyPresetId }) {
                selectedMelodyPresetId = presets[0].id
            }
        }
    }

    func playSelectedMelody() async {
        await run { [self] in
            try await client.playMelodyPreset(id: selectedMelodyPresetId)
            message = "Melody playback sent to DeskFlow speaker."
        }
    }

    func stopMelody() async {
        await run { [self] in
            try await client.stopMelody()
            message = "Melody playback stopped."
        }
    }

    func addAlarm() async {
        await run { [self] in
            _ = try await client.createAlarm(time: alarmTime, label: alarmLabel)
            message = "Alarm saved for \(alarmTime)."
        }
    }

    func toggleAlarm(_ alarm: DeskFlowAlarm) async {
        await run { [self] in
            _ = try await client.toggleAlarm(id: alarm.id)
        }
    }

    func deleteAlarm(_ alarm: DeskFlowAlarm) async {
        await run { [self] in
            _ = try await client.deleteAlarm(id: alarm.id)
        }
    }

    func emergencyStopAlarm() async {
        await run { [self] in
            try await client.emergencyStopAlarm()
            message = "Emergency alarm stop sent."
        }
    }

    private func updateLiveActivity(reason: String, remaining: Int, standalone: Bool) {
        #if canImport(ActivityKit)
        if #available(iOS 16.1, *) {
            DeskFlowLiveActivityManager.shared.startOrUpdate(reason: reason, remainingSeconds: remaining, isStandalone: standalone)
        }
        #endif
    }

    private func endLiveActivity() {
        #if canImport(ActivityKit)
        if #available(iOS 16.1, *) {
            DeskFlowLiveActivityManager.shared.endAll()
        }
        #endif
    }

    private func run(_ operation: @escaping () async throws -> Void) async {
        guard !isWorking else { return }
        isWorking = true
        defer { isWorking = false }
        do { try await operation() }
        catch { message = messageFor(error) }
    }

    private func messageFor(_ error: Error) -> String {
        switch error {
        case DeskFlowAPIError.unauthorized:
            return "Session expired. Pair this device again."
        case DeskFlowAPIError.insufficientScope:
            return "This device is read-only. Pair again with control access."
        case DeskFlowAPIError.keychainFailure:
            return "DeskFlow paired, but this iPhone could not save the secure session."
        case DeskFlowAPIError.validation(let text):
            return text
        case DeskFlowAPIError.server(_, _, let text, let retryAfter):
            if let retryAfter { return "\(text) Try again in \(retryAfter)s." }
            return text
        default:
            return "DeskFlow request failed. Check the connection and try again."
        }
    }
}

struct ContentView: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel
    @Environment(\.scenePhase) private var scenePhase

    var body: some View {
        TabView {
            DashboardTab()
                .tabItem { Label("Focus", systemImage: "timer") }

            MusicTab()
                .tabItem { Label("Music", systemImage: "music.note") }

            StationControlTab()
                .tabItem { Label("Station", systemImage: "sparkles") }

            ScheduleTab()
                .tabItem { Label("Schedule", systemImage: "alarm") }

            SettingsTab()
                .tabItem { Label("Settings", systemImage: "gearshape") }
        }
        .tint(.indigo)
        .task { model.startMonitoring() }
        .onDisappear { model.stopMonitoring() }
        .onChange(of: scenePhase) { phase in
            if phase == .active { model.handleForeground() }
        }
    }
}

// MARK: - Brand Logo (matches shared/assets/deskflow-icon.svg)

struct DeskFlowBrandMark: View {
    var size: CGFloat = 28

    var body: some View {
        ZStack {
            RoundedRectangle(cornerRadius: size * 0.24, style: .continuous)
                .fill(LinearGradient(colors: [Color(red: 0.39, green: 0.40, blue: 0.95), Color(red: 0.66, green: 0.33, blue: 0.97)], startPoint: .topLeading, endPoint: .bottomTrailing))
            Circle()
                .stroke(Color.white.opacity(0.95), lineWidth: max(2, size * 0.085))
                .padding(size * 0.2)
            Path { p in
                let c = size / 2
                p.move(to: CGPoint(x: c, y: c - size * 0.18))
                p.addLine(to: CGPoint(x: c, y: c))
                p.addLine(to: CGPoint(x: c + size * 0.12, y: c + size * 0.07))
            }
            .stroke(Color.white, style: StrokeStyle(lineWidth: max(1.8, size * 0.075), lineCap: .round, lineJoin: .round))
            Circle()
                .fill(Color.white)
                .frame(width: size * 0.09, height: size * 0.09)
        }
        .frame(width: size, height: size)
    }
}

// MARK: - Tab 1: Dashboard & Focus (Works with or without hardware)

private struct DashboardTab: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        NavigationStack {
            ScrollView(showsIndicators: false) {
                VStack(alignment: .leading, spacing: 16) {
                    if let message = model.message {
                        StatusBanner(message: message)
                    }
                    FocusCard()
                    if !model.client.isPaired {
                        PairingCard()
                    } else {
                        StationHeroCard()
                        NotesCard()
                        CountdownsCard()
                    }
                }
                .padding(18)
            }
            .background(DeskFlowBackground())
            .navigationTitle("DeskFlow")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .topBarLeading) { DeskFlowBrandMark(size: 26) }
                if model.client.isPaired {
                    ToolbarItem(placement: .topBarTrailing) {
                        Button { Task { await model.refresh() } } label: {
                            Image(systemName: "arrow.clockwise")
                        }
                        .disabled(model.isWorking)
                    }
                }
            }
        }
    }
}

// MARK: - Tab 2: Spotify Remote & AirPlay Companion Audio

private struct MusicTab: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        NavigationStack {
            ScrollView(showsIndicators: false) {
                VStack(alignment: .leading, spacing: 16) {
                    if let message = model.message { StatusBanner(message: message) }

                    DeskFlowCard {
                        HStack {
                            Label("AirPlay Audio to DeskFlow", systemImage: "airplayaudio")
                                .font(.headline)
                            Spacer()
                            AirPlayRoutePicker()
                                .frame(width: 36, height: 36)
                        }
                        Text("Tap the AirPlay button above and choose \"DeskFlow\" to stream Spotify, Apple Music, or any iPhone audio directly to DeskFlow's MAX98357A speaker over Wi-Fi (AirPlay 1 / RAOP).")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    }

                    DeskFlowCard {
                        Label("Spotify Remote Control", systemImage: "music.note.list")
                            .font(.headline)
                        if !model.client.isPaired {
                            Text("Pair your iPhone in the Focus tab to control Spotify playback and sync album artwork to the ESP32 vinyl display.")
                                .font(.subheadline)
                                .foregroundStyle(.secondary)
                        } else {
                            let sp = model.client.spotifyStatus
                            VStack(alignment: .leading, spacing: 6) {
                                Text(sp.track ?? "Nothing Playing")
                                    .font(.title3.weight(.semibold))
                                Text(sp.artist ?? "Open Spotify on any device")
                                    .font(.subheadline)
                                    .foregroundStyle(.secondary)
                                if let dev = sp.deviceName, !dev.isEmpty {
                                    Text("Active Spotify device: \(dev)")
                                        .font(.caption)
                                        .foregroundStyle(.indigo)
                                }
                            }
                            HStack(spacing: 14) {
                                Button { Task { await model.spotifyCommand("previous") } } label: {
                                    Image(systemName: "backward.fill").frame(maxWidth: .infinity)
                                }.buttonStyle(.bordered)
                                Button { Task { await model.spotifyCommand("toggle") } } label: {
                                    Image(systemName: (sp.isPlaying ?? false) ? "pause.fill" : "play.fill").frame(maxWidth: .infinity)
                                }.buttonStyle(.borderedProminent)
                                Button { Task { await model.spotifyCommand("next") } } label: {
                                    Image(systemName: "forward.fill").frame(maxWidth: .infinity)
                                }.buttonStyle(.bordered)
                            }
                            VStack(alignment: .leading, spacing: 4) {
                                HStack {
                                    Text("Spotify Volume")
                                    Spacer()
                                    Text("\(Int(model.spotifyVolume))%").monospacedDigit()
                                }
                                .font(.caption.weight(.medium))
                                Slider(value: $model.spotifyVolume, in: 0...100, step: 5) { editing in
                                    if !editing { Task { await model.applySpotifyVolume() } }
                                }
                            }
                            Button("Show Vinyl Cover on Station") {
                                Task { await model.switchView("vinyl") }
                            }
                            .buttonStyle(.bordered)
                            .frame(maxWidth: .infinity)
                        }
                    }
                }
                .padding(18)
            }
            .background(DeskFlowBackground())
            .navigationTitle("Music & AirPlay")
        }
    }
}

#if canImport(AVKit) && os(iOS)
private struct AirPlayRoutePicker: UIViewRepresentable {
    func makeUIView(context: Context) -> AVRoutePickerView {
        let picker = AVRoutePickerView()
        picker.prioritizesVideoDevices = false
        picker.activeTintColor = UIColor.systemIndigo
        return picker
    }
    func updateUIView(_ uiView: AVRoutePickerView, context: Context) {}
}
#else
private struct AirPlayRoutePicker: View {
    var body: some View { Image(systemName: "airplayaudio") }
}
#endif

// MARK: - Tab 3: Station Hardware Control

private struct StationControlTab: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel
    private let views = ["main", "vinyl", "lyrics", "clock", "weather", "tkb", "calendar", "notes", "focus"]
    private let clockStyles = ["digital_classic", "digital_minimal", "digital_neon", "analog", "flip", "binary", "word"]
    private let lampColors = ["#FFFFFF", "#38BDF8", "#A855F7", "#22C55E", "#F59E0B", "#EF4444"]

    var body: some View {
        NavigationStack {
            ScrollView(showsIndicators: false) {
                VStack(alignment: .leading, spacing: 16) {
                    if let message = model.message { StatusBanner(message: message) }
                    if !model.client.isPaired {
                        DeskFlowCard {
                            Text("Pair your iPhone in the Focus tab to control DeskFlow's LED ring, display views, clock faces, and speaker.")
                                .font(.subheadline)
                                .foregroundStyle(.secondary)
                        }
                    } else {
                        DeskFlowCard {
                            Label("WS2812B LED Ring", systemImage: "lightbulb.fill").font(.headline)
                            HStack {
                                Button("Turn On") { Task { await model.toggleLamp(on: true) } }.buttonStyle(.borderedProminent)
                                Button("Turn Off") { Task { await model.toggleLamp(on: false) } }.buttonStyle(.bordered)
                            }
                            HStack(spacing: 10) {
                                ForEach(lampColors, id: \.self) { hex in
                                    Button(hex.dropFirst()) { Task { await model.setLampColor(hex) } }
                                        .font(.caption2.monospaced())
                                        .buttonStyle(.bordered)
                                }
                            }
                            VStack(alignment: .leading) {
                                HStack {
                                    Text("Brightness")
                                    Spacer()
                                    Text("\(Int(model.lampBrightness))%").monospacedDigit()
                                }.font(.caption)
                                Slider(value: $model.lampBrightness, in: 0...100, step: 5) { editing in
                                    if !editing { Task { await model.applyLampBrightness() } }
                                }
                            }
                        }

                        DeskFlowCard {
                            Label("Display View", systemImage: "display").font(.headline)
                            LazyVGrid(columns: [GridItem(.adaptive(minimum: 95), spacing: 8)], spacing: 8) {
                                ForEach(views, id: \.self) { view in
                                    Button(view.capitalized) { Task { await model.switchView(view) } }
                                        .buttonStyle(.bordered)
                                        .frame(maxWidth: .infinity)
                                }
                            }
                        }

                        DeskFlowCard {
                            Label("Clock Face Studio", systemImage: "clock").font(.headline)
                            Picker("Clock Style", selection: $model.selectedClockStyle) {
                                ForEach(clockStyles, id: \.self) { style in
                                    Text(style.replacingOccurrences(of: "_", with: " ").capitalized).tag(style)
                                }
                            }
                            .pickerStyle(.menu)
                            Button("Apply Clock Style") {
                                Task { await model.applyClockStyle(model.selectedClockStyle) }
                            }
                            .buttonStyle(.borderedProminent)
                        }

                        DeskFlowCard {
                            Label("Speaker & Morse Studio", systemImage: "waveform").font(.headline)
                            TextField("Morse pattern (... --- ...)", text: $model.morsePattern)
                                .textFieldStyle(.roundedBorder)
                            HStack {
                                Button("Play Morse") { Task { await model.sendMorse() } }.buttonStyle(.borderedProminent)
                                Button("Stop") { Task { await model.stopMorse() } }.buttonStyle(.bordered)
                                Button("Test Buzz") { Task { await model.triggerBuzz() } }.buttonStyle(.bordered)
                            }
                            Divider()
                            if !model.melodyPresets.isEmpty {
                                Picker("Melody", selection: $model.selectedMelodyPresetId) {
                                    ForEach(model.melodyPresets) { preset in
                                        Text(preset.title).tag(preset.id)
                                    }
                                }
                                .pickerStyle(.menu)
                            }
                            HStack {
                                Button("Play Melody") { Task { await model.playSelectedMelody() } }.buttonStyle(.borderedProminent)
                                Button("Stop Melody") { Task { await model.stopMelody() } }.buttonStyle(.bordered)
                                Button("Stop Alarm", role: .destructive) { Task { await model.emergencyStopAlarm() } }.buttonStyle(.bordered)
                            }
                            .task { await model.loadMelodyPresets() }
                        }
                    }
                }
                .padding(18)
            }
            .background(DeskFlowBackground())
            .navigationTitle("Station Control")
        }
    }
}

// MARK: - Tab 4: Alarms & Timetable

private struct ScheduleTab: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        NavigationStack {
            ScrollView(showsIndicators: false) {
                VStack(alignment: .leading, spacing: 16) {
                    if let message = model.message { StatusBanner(message: message) }
                    if !model.client.isPaired {
                        DeskFlowCard {
                            Text("Pair your iPhone to manage synced alarms and view today's timetable.")
                                .font(.subheadline)
                                .foregroundStyle(.secondary)
                        }
                    } else {
                        DeskFlowCard {
                            Label("Alarms", systemImage: "alarm.fill").font(.headline)
                            HStack {
                                TextField("HH:MM", text: $model.alarmTime).textFieldStyle(.roundedBorder).frame(width: 90)
                                TextField("Label", text: $model.alarmLabel).textFieldStyle(.roundedBorder)
                                Button("Add") { Task { await model.addAlarm() } }.buttonStyle(.borderedProminent)
                            }
                            if model.client.alarms.isEmpty {
                                Text("No synced alarms.").font(.subheadline).foregroundStyle(.secondary)
                            } else {
                                ForEach(model.client.alarms) { alarm in
                                    HStack {
                                        VStack(alignment: .leading) {
                                            Text(alarm.time).font(.headline.monospacedDigit())
                                            Text(alarm.label ?? "Alarm").font(.caption).foregroundStyle(.secondary)
                                        }
                                        Spacer()
                                        Button((alarm.enabled ?? true) ? "ON" : "OFF") {
                                            Task { await model.toggleAlarm(alarm) }
                                        }.buttonStyle(.bordered)
                                        Button(role: .destructive) {
                                            Task { await model.deleteAlarm(alarm) }
                                        } label: { Image(systemName: "trash") }
                                    }
                                    .padding(.vertical, 4)
                                }
                            }
                        }

                        DeskFlowCard {
                            Label("Today's Timetable", systemImage: "calendar").font(.headline)
                            if let today = model.client.timetable?.today {
                                Text(today.dayName ?? "Today").font(.subheadline.weight(.semibold))
                                if let am = today.morning, !am.isEmpty {
                                    Text("Morning: \(am)").font(.caption)
                                }
                                if let pm = today.afternoon, !pm.isEmpty {
                                    Text("Afternoon: \(pm)").font(.caption)
                                }
                                if let uni = today.uniform, !uni.isEmpty {
                                    Text("Uniform: \(uni)").font(.caption).foregroundStyle(.indigo)
                                }
                            } else {
                                Text("Pull or tap Refresh in Focus tab to load timetable.").font(.subheadline).foregroundStyle(.secondary)
                            }
                        }
                    }
                }
                .padding(18)
            }
            .background(DeskFlowBackground())
            .navigationTitle("Alarms & Timetable")
        }
    }
}

// MARK: - Tab 5: Settings, Notifications & Platform Transparency

private struct SettingsTab: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel
    @ObservedObject private var notifications = DeskFlowNotificationManager.shared
    @State private var supportStats: DonationStatistics?
    @State private var isLoadingSupport = true
    @State private var supportError: String?

    private var appVersion: String {
        (Bundle.main.infoDictionary?["CFBundleShortVersionString"] as? String) ?? "4.0.4"
    }

    private func formatVnd(_ value: Int) -> String {
        let f = NumberFormatter()
        f.numberStyle = .currency
        f.currencyCode = "VND"
        f.locale = Locale(identifier: "vi_VN")
        f.maximumFractionDigits = 0
        return f.string(from: NSNumber(value: value)) ?? "\(value) VND"
    }

    private func loadSupportSummary(silent: Bool = false) async {
        if !silent {
            isLoadingSupport = true
            supportError = nil
        }
        do {
            supportStats = try await model.client.getDonationStatistics()
            supportError = nil
        } catch {
            if !silent { supportError = error.localizedDescription }
        }
        if !silent { isLoadingSupport = false }
    }

    var body: some View {
        NavigationStack {
            List {
                Section("DeskFlow iOS v\(appVersion)") {
                    HStack(spacing: 12) {
                        DeskFlowBrandMark(size: 42)
                        VStack(alignment: .leading) {
                            Text("DeskFlow").font(.headline)
                            Text("Backend: \(model.client.baseURL.absoluteString)").font(.caption).foregroundStyle(.secondary)
                        }
                    }
                    HStack {
                        Text("Session")
                        Spacer()
                        Text(model.client.isPaired ? (model.client.deviceName ?? "Paired") : "Standalone / Unpaired")
                            .foregroundStyle(model.client.isPaired ? .green : .secondary)
                    }
                    if model.client.isPaired {
                        Button("Unpair This iPhone", role: .destructive) {
                            Task { await model.unpair() }
                        }
                    }
                }

                Section("Support DeskFlow") {
                    NavigationLink {
                        DonationSupportView()
                    } label: {
                        HStack(spacing: 12) {
                            Image(systemName: "heart.fill")
                                .foregroundStyle(.pink)
                                .font(.title3)
                            VStack(alignment: .leading, spacing: 2) {
                                HStack(spacing: 6) {
                                    Text("Donate / Support DeskFlow")
                                        .font(.subheadline.weight(.semibold))
                                    Text("Optional")
                                        .font(.caption2.weight(.medium))
                                        .foregroundStyle(.pink)
                                }
                                Text("Completely optional — all DeskFlow features remain free and unlocked. QR & bank details come from DeskFlow Backend.")
                                    .font(.caption)
                                    .foregroundStyle(.secondary)
                            }
                        }
                    }
                    .accessibilityIdentifier("settings_donate_section")

                    if isLoadingSupport {
                        HStack(spacing: 8) {
                            ProgressView()
                            Text("Loading support status from server…")
                                .font(.caption)
                                .foregroundStyle(.secondary)
                        }
                    } else if let supportError {
                        HStack {
                            Text(supportError)
                                .font(.caption)
                                .foregroundStyle(.orange)
                            Spacer()
                            Button("Retry") {
                                Task { await loadSupportSummary() }
                            }
                            .font(.caption.weight(.semibold))
                        }
                    } else if let supportStats {
                        LabeledContent(
                            "Confirmed Community Support",
                            value: "\(formatVnd(supportStats.completedAmountVnd)) (\(supportStats.completedCount))"
                        )
                        .font(.caption)
                    }
                }

                Section("Notifications & Siri Shortcuts") {
                    HStack {
                        Text("Local Notifications")
                        Spacer()
                        Text(notifications.authorizationStatus == .authorized ? "Enabled" : "Not Enabled")
                            .foregroundStyle(.secondary)
                    }
                    Button("Enable Focus Completion Notifications") {
                        Task { _ = await notifications.requestPermission() }
                    }
                    Text("Siri & Shortcuts App Intents are registered: \"Start focus in DeskFlow\", \"Check focus status in DeskFlow\", \"Toggle lamp in DeskFlow\", and \"Switch display in DeskFlow\".")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }

                Section("Focus Enforcement & Screen Time") {
                    Text("DeskFlow supports both synced Focus sessions (server math challenge unlock) and standalone hardware-independent Focus sessions on iOS. System-wide app blocking via Apple's FamilyControls/Screen Time API requires an Apple-approved Family Controls distribution entitlement and is not enabled in unsigned/sideloaded IPA builds.")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }

                if !model.client.devices.isEmpty {
                    Section("Paired Devices") {
                        ForEach(model.client.devices) { dev in
                            HStack {
                                VStack(alignment: .leading) {
                                    Text(dev.deviceName ?? dev.id).font(.subheadline.weight(.medium))
                                    Text(dev.platform ?? "client").font(.caption).foregroundStyle(.secondary)
                                }
                                Spacer()
                                Text((dev.scopes ?? []).joined(separator: ", ")).font(.caption2).foregroundStyle(.secondary)
                            }
                        }
                    }
                }
            }
            .navigationTitle("Settings")
            .task {
                await loadSupportSummary(silent: false)
                while !Task.isCancelled {
                    try? await Task.sleep(nanoseconds: 15_000_000_000)
                    guard !Task.isCancelled else { break }
                    await loadSupportSummary(silent: true)
                }
            }
        }
    }
}

private struct DonationSupportView: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel
    @State private var donorName = ""
    @State private var message = ""
    @State private var anonymous = false
    @State private var donation: DonationResponse?
    @State private var history: [DonationRecord] = []
    @State private var stats: DonationStatistics?
    @State private var isLoadingSummary = true
    @State private var summaryError: String?
    @State private var qrReloadToken = 0
    @State private var confirmedAmount: Int?
    @State private var copiedLabel: String?
    @State private var errorMessage = ""
    @State private var isBusy = false

    private let historyKey = "deskflow_ios_donation_ids_v1"

    private var currencyFormatter: NumberFormatter {
        let f = NumberFormatter()
        f.numberStyle = .currency
        f.currencyCode = "VND"
        f.locale = Locale(identifier: "vi_VN")
        f.maximumFractionDigits = 0
        return f
    }

    private func formatVnd(_ value: Int) -> String {
        currencyFormatter.string(from: NSNumber(value: value)) ?? "\(value) VND"
    }

    private func loadStoredIds() -> [String] {
        UserDefaults.standard.stringArray(forKey: historyKey) ?? []
    }

    private func saveStoredId(_ id: String) {
        let updated = [id] + loadStoredIds().filter { $0 != id }
        UserDefaults.standard.set(Array(updated.prefix(50)), forKey: historyKey)
    }

    private func copyToClipboard(_ value: String, label: String) {
        #if canImport(UIKit)
        UIPasteboard.general.string = value
        #endif
        copiedLabel = label
    }

    private func loadSummary() async {
        isLoadingSummary = true
        summaryError = nil
        do {
            stats = try await model.client.getDonationStatistics()
        } catch {
            summaryError = error.localizedDescription
        }
        let ids = loadStoredIds()
        if ids.isEmpty {
            history = []
        } else if let loaded = try? await model.client.getDonationHistory(ids: ids) {
            history = loaded
        }
        isLoadingSummary = false
    }

    var body: some View {
        List {
            Section {
                HStack(spacing: 12) {
                    Image(systemName: "heart.fill")
                        .foregroundStyle(.pink)
                        .font(.title2)
                    VStack(alignment: .leading, spacing: 4) {
                        Text("Support DeskFlow")
                            .font(.headline)
                        Text("Donations are completely optional and never gate any feature. Payment instructions and QR codes are issued and verified by DeskFlow Backend.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    }
                }
                .padding(.vertical, 4)
            }

            if let confirmedAmount {
                Section {
                    Label(
                        "Received \(formatVnd(confirmedAmount)). Thank you for supporting DeskFlow!",
                        systemImage: "checkmark.circle.fill"
                    )
                    .foregroundStyle(.green)
                }
            }

            if let donation {
                Section("Active Support Request") {
                    HStack {
                        Text("Status")
                        Spacer()
                        Text(donation.donation.status.capitalized)
                            .font(.subheadline.weight(.semibold))
                            .foregroundStyle(donation.donation.status == "completed" ? .green : .orange)
                    }
                    if let amount = donation.donation.amountVnd, amount > 0 {
                        HStack {
                            Text("Amount")
                            Spacer()
                            Text(formatVnd(amount))
                        }
                    }
                    if let payment = donation.payment {
                        if let qrUrl = URL(string: payment.qrImageUrl) {
                            HStack {
                                Spacer()
                                AsyncImage(url: qrUrl) { phase in
                                    switch phase {
                                    case .success(let image):
                                        image
                                            .resizable()
                                            .interpolation(.none)
                                            .scaledToFit()
                                            .frame(width: 220, height: 220)
                                            .background(Color.white)
                                            .clipShape(RoundedRectangle(cornerRadius: 12))
                                    case .failure:
                                        VStack(spacing: 8) {
                                            Text("QR unavailable — use bank details below.")
                                                .font(.caption)
                                                .foregroundStyle(.secondary)
                                                .multilineTextAlignment(.center)
                                            Button("Retry QR") {
                                                qrReloadToken += 1
                                            }
                                            .font(.caption.weight(.semibold))
                                        }
                                    default:
                                        ProgressView()
                                            .frame(width: 220, height: 220)
                                    }
                                }
                                .id("\(payment.qrImageUrl)-\(qrReloadToken)")
                                Spacer()
                            }
                            .padding(.vertical, 6)
                        }
                        LabeledContent("Bank", value: payment.bank)
                        Button {
                            copyToClipboard(payment.account, label: "Account copied")
                        } label: {
                            LabeledContent("Account", value: payment.account)
                        }
                        if let holder = payment.accountHolder, !holder.isEmpty {
                            LabeledContent("Account Holder", value: holder)
                        }
                        Button {
                            copyToClipboard(payment.memo, label: "Transfer memo copied")
                        } label: {
                            LabeledContent("Transfer Memo", value: payment.memo)
                        }
                        Text("Transfer any amount you choose and keep the transfer memo unchanged so the server can verify it automatically.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    } else if donation.donation.status == "pending" {
                        Text("Payment details are not configured on the backend right now. Please try again later.")
                            .font(.caption)
                            .foregroundStyle(.orange)
                    }
                }
            }

            if donation?.donation.status != "pending" || donation?.payment == nil {
                Section("Create Optional Request") {
                    TextField("Donor name (optional)", text: $donorName)
                        .disabled(anonymous)
                    TextField("Message (optional)", text: $message)
                    Toggle("Donate anonymously", isOn: $anonymous)
                    Button {
                        Task {
                            isBusy = true
                            errorMessage = ""
                            confirmedAmount = nil
                            do {
                                let created = try await model.client.createDonation(
                                    amountVnd: nil,
                                    donorName: donorName,
                                    message: message,
                                    anonymous: anonymous
                                )
                                donation = created
                                saveStoredId(created.donation.id)
                                await loadSummary()
                            } catch {
                                errorMessage = error.localizedDescription
                            }
                            isBusy = false
                        }
                    } label: {
                        HStack {
                            Spacer()
                            Text(isBusy ? "Creating..." : "Create Support Request")
                                .fontWeight(.semibold)
                            Spacer()
                        }
                    }
                    .disabled(isBusy)
                }
            }

            if let copiedLabel {
                Section {
                    Text(copiedLabel)
                        .font(.caption)
                        .foregroundStyle(.green)
                }
            }

            if !errorMessage.isEmpty {
                Section {
                    Text(errorMessage)
                        .font(.caption)
                        .foregroundStyle(.red)
                }
            }

            Section("Verified Community Support") {
                if isLoadingSummary {
                    HStack(spacing: 8) {
                        ProgressView()
                        Text("Loading verified totals…")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    }
                } else if let summaryError {
                    HStack {
                        Text(summaryError)
                            .font(.caption)
                            .foregroundStyle(.orange)
                        Spacer()
                        Button("Retry") {
                            Task { await loadSummary() }
                        }
                        .font(.caption.weight(.semibold))
                    }
                } else if let stats {
                    LabeledContent("Confirmed Total", value: formatVnd(stats.completedAmountVnd))
                    LabeledContent("Confirmed Donations", value: "\(stats.completedCount)")
                } else {
                    Text("Verified totals are currently unavailable.")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
            }

            if !history.isEmpty {
                Section("History on This iPhone") {
                    ForEach(history) { item in
                        HStack {
                            Text(item.amountVnd.map { formatVnd($0) } ?? item.paymentCode)
                                .font(.subheadline)
                            Spacer()
                            Text(item.status.capitalized)
                                .font(.caption)
                                .foregroundStyle(.secondary)
                        }
                    }
                }
            }
        }
        .navigationTitle("Support DeskFlow")
        .task {
            await loadSummary()
        }
        .task(id: donation?.donation.id) {
            guard let session = donation?.donation, session.status == "pending" else { return }
            repeat {
                try? await Task.sleep(nanoseconds: 3_000_000_000)
                guard !Task.isCancelled else { return }
                do {
                    let updated = try await model.client.getDonation(id: session.id)
                    if updated.donation.id == session.id {
                        errorMessage = ""
                        donation = updated
                        if updated.donation.status == "completed",
                           let amt = updated.donation.amountVnd, amt > 0 {
                            confirmedAmount = amt
                        }
                        if updated.donation.status != "pending" {
                            await loadSummary()
                            return
                        }
                    }
                } catch {
                    errorMessage = "Connection lost. Retrying..."
                }
            } while Date().timeIntervalSince1970 < Double(session.expiresAt)
            if donation?.donation.status == "pending" {
                errorMessage = "Confirmation timed out."
            }
        }
    }
}

// MARK: - Shared Cards

private struct PairingCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        DeskFlowCard {
            Label("Pair with DeskFlow Station", systemImage: "qrcode.viewfinder").font(.headline)
            Text("Optional: Focus timer works standalone above. Pair with an 8-character code from your DeskFlow station to sync Notes, Countdowns, Spotify, LEDs, and Alarms.")
                .font(.caption)
                .foregroundStyle(.secondary)
            TextField("8-character pairing code", text: $model.pairingCode)
                .textInputAutocapitalization(.characters)
                .autocorrectionDisabled()
                .textFieldStyle(.roundedBorder)
            TextField("Device name", text: $model.deviceName)
                .textFieldStyle(.roundedBorder)
            Button {
                Task { await model.pair() }
            } label: {
                Text(model.isWorking ? "Pairing..." : "Pair Device")
                    .frame(maxWidth: .infinity)
            }
            .buttonStyle(.borderedProminent)
            .disabled(model.isWorking || model.pairingCode.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
        }
    }
}

private struct StationHeroCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        DeskFlowCard {
            HStack {
                VStack(alignment: .leading, spacing: 4) {
                    Text(model.client.deviceName ?? "DeskFlow Station").font(.headline)
                    Text("View: \(model.client.systemStatus?.data?.station?.currentView ?? "main")")
                        .font(.caption).foregroundStyle(.secondary)
                }
                Spacer()
                if let pct = model.client.systemStatus?.data?.station?.batteryPct {
                    Label("\(pct)%", systemImage: "battery.100")
                        .font(.subheadline.weight(.semibold))
                        .foregroundStyle(.green)
                }
            }
        }
    }
}

private struct FocusCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel
    private let presets = [15, 25, 45, 60]

    var body: some View {
        DeskFlowCard {
            HStack {
                Label(model.client.isPaired ? "Focus Mode (Synced)" : "Focus Mode (Standalone)", systemImage: "lock.shield")
                    .font(.headline)
                Spacer()
                Text(model.effectiveFocusActive ? "ACTIVE" : "READY")
                    .font(.caption.weight(.bold))
                    .foregroundStyle(model.effectiveFocusActive ? .orange : .green)
            }

            if model.effectiveFocusActive {
                Text(formatTime(model.effectiveRemainingSeconds))
                    .font(.system(size: 40, weight: .bold, design: .rounded))
                    .monospacedDigit()
                if model.client.focusStatus.isActive {
                    if let ch = model.challenge {
                        Text("Solve to unlock: \(ch.question)").font(.headline)
                        HStack {
                            TextField("Answer", text: $model.challengeAnswer)
                                .keyboardType(.numberPad)
                                .textFieldStyle(.roundedBorder)
                            Button("Verify") { Task { await model.verifyChallenge() } }
                                .buttonStyle(.borderedProminent)
                        }
                    } else {
                        Button("Request Math Unlock Challenge") {
                            Task { await model.requestChallenge() }
                        }
                        .buttonStyle(.bordered)
                    }
                } else {
                    Button("Stop Standalone Session", role: .destructive) {
                        model.stopStandaloneFocus()
                    }
                    .buttonStyle(.bordered)
                }
            } else {
                HStack(spacing: 8) {
                    ForEach(presets, id: \.self) { m in
                        Button("\(m)m") { model.focusMinutes = m }
                            .buttonStyle(.bordered)
                            .tint(model.focusMinutes == m ? .indigo : .secondary)
                    }
                }
                TextField("Session goal", text: $model.focusReason)
                    .textFieldStyle(.roundedBorder)
                Button {
                    Task { await model.startFocus() }
                } label: {
                    Text("Start \(model.focusMinutes)m Focus")
                        .frame(maxWidth: .infinity)
                }
                .buttonStyle(.borderedProminent)
                .disabled(model.isWorking)
            }
        }
    }

    private func formatTime(_ seconds: Int) -> String {
        let s = max(0, seconds)
        return String(format: "%02d:%02d", s / 60, s % 60)
    }
}

private struct NotesCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        DeskFlowCard {
            Label("Sticky Notes", systemImage: "note.text").font(.headline)
            HStack {
                TextField("New note...", text: $model.noteDraft).textFieldStyle(.roundedBorder)
                Button("Add") { Task { await model.addNote() } }
                    .buttonStyle(.borderedProminent)
                    .disabled(model.noteDraft.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
            }
            ForEach(model.client.notes) { note in
                HStack {
                    Text(note.displayText).font(.subheadline)
                    Spacer()
                    Button(role: .destructive) {
                        Task { await model.deleteNote(note) }
                    } label: { Image(systemName: "trash") }
                }
                .padding(.vertical, 2)
            }
        }
    }
}

private struct CountdownsCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        DeskFlowCard {
            Label("Exam Countdowns", systemImage: "calendar.badge.clock").font(.headline)
            HStack {
                TextField("Name", text: $model.countdownName).textFieldStyle(.roundedBorder)
                TextField("YYYY-MM-DD", text: $model.countdownDate).textFieldStyle(.roundedBorder)
                Button("Add") { Task { await model.addCountdown() } }
                    .buttonStyle(.borderedProminent)
                    .disabled(model.countdownName.isEmpty || model.countdownDate.isEmpty)
            }
            ForEach(model.client.countdowns) { cd in
                HStack {
                    VStack(alignment: .leading) {
                        Text(cd.displayName).font(.subheadline.weight(.medium))
                        Text(cd.targetDate ?? "").font(.caption).foregroundStyle(.secondary)
                    }
                    Spacer()
                    if let days = cd.daysLeft {
                        Text("\(days)d").font(.headline.monospacedDigit()).foregroundStyle(.indigo)
                    }
                    Button(role: .destructive) {
                        Task { await model.deleteCountdown(cd) }
                    } label: { Image(systemName: "trash") }
                }
                .padding(.vertical, 2)
            }
        }
    }
}

private struct StatusBanner: View {
    let message: String
    var body: some View {
        Text(message)
            .font(.caption.weight(.medium))
            .padding(10)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Color.indigo.opacity(0.14), in: RoundedRectangle(cornerRadius: 12))
    }
}

private struct DeskFlowCard<Content: View>: View {
    @ViewBuilder let content: Content
    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            content
        }
        .padding(16)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(.ultraThinMaterial, in: RoundedRectangle(cornerRadius: 20, style: .continuous))
        .overlay(
            RoundedRectangle(cornerRadius: 20, style: .continuous)
                .stroke(Color.primary.opacity(0.08), lineWidth: 1)
        )
    }
}

private struct DeskFlowBackground: View {
    var body: some View {
        LinearGradient(
            colors: [Color.indigo.opacity(0.14), Color.purple.opacity(0.08), Color(.systemBackground)],
            startPoint: .topLeading,
            endPoint: .bottomTrailing
        )
        .ignoresSafeArea()
    }
}
