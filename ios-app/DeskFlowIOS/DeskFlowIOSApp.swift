import SwiftUI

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
    @Published var challengeAnswer = ""
    @Published var challenge: FocusChallenge?
    @Published var message: String?
    @Published var isWorking = false

    func pair() async {
        await run { [self] in
            _ = try await client.pair(code: pairingCode, deviceName: deviceName)
            pairingCode = ""
            message = "Paired with DeskFlow."
        }
    }

    func refresh() async {
        await run { [self] in
            async let focus = client.fetchFocusStatus()
            async let notes = client.fetchNotes()
            async let countdowns = client.fetchCountdowns()
            _ = try await (focus, notes, countdowns)
            message = "DeskFlow refreshed."
        }
    }

    func startFocus() async {
        await run { [self] in
            _ = try await client.startFocus(durationMinutes: 25, reason: "Deep Work")
            message = "Focus Mode started."
        }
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

    private func run(_ operation: @escaping () async throws -> Void) async {
        isWorking = true
        defer { isWorking = false }
        do { try await operation() }
        catch { message = messageFor(error) }
    }

    private func messageFor(_ error: Error) -> String {
        switch error {
        case DeskFlowAPIError.unauthorized: return "Session expired. Pair this device again."
        case DeskFlowAPIError.insufficientScope: return "This device is read-only. Pair again with control access."
        case DeskFlowAPIError.validation(let text): return text
        case DeskFlowAPIError.http(_, let text): return text
        default: return "DeskFlow request failed."
        }
    }
}

struct ContentView: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        NavigationStack {
            ZStack {
                DeskFlowBackground()

                ScrollView(showsIndicators: false) {
                    VStack(alignment: .leading, spacing: 18) {
                        if !model.client.isPaired {
                            PairingCard()
                        } else {
                            DashboardHeader()
                            StationHeroCard()
                            FocusCard()
                            NotesCard()
                            CountdownsCard()
                        }
                    }
                    .padding(.horizontal, 18)
                    .padding(.top, 10)
                    .padding(.bottom, 28)
                }
            }
            .navigationTitle("DeskFlow")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .topBarLeading) {
                    Image(systemName: "circle.hexagongrid.fill")
                        .foregroundStyle(.indigo)
                }
                ToolbarItem(placement: .topBarTrailing) {
                    Button { Task { await model.refresh() } } label: {
                        Image(systemName: "arrow.clockwise")
                    }
                    .disabled(model.isWorking || !model.client.isPaired)
                }
            }
            .overlay(alignment: .bottom) {
                if let message = model.message {
                    Text(message)
                        .font(.footnote.weight(.semibold))
                        .foregroundStyle(.primary)
                        .padding(.horizontal, 16)
                        .padding(.vertical, 11)
                        .deskFlowGlass(cornerRadius: 18)
                        .padding(.horizontal, 18)
                        .padding(.bottom, 12)
                        .transition(.move(edge: .bottom).combined(with: .opacity))
                }
            }
        }
        .tint(.indigo)
    }
}

private struct DeskFlowBackground: View {
    var body: some View {
        LinearGradient(
            colors: [Color(uiColor: .systemGroupedBackground), Color.indigo.opacity(0.07), Color(uiColor: .systemGroupedBackground)],
            startPoint: .topLeading,
            endPoint: .bottomTrailing
        )
        .ignoresSafeArea()
    }
}

private struct DashboardHeader: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        HStack(alignment: .bottom) {
            VStack(alignment: .leading, spacing: 3) {
                Text("Good to see you")
                    .font(.subheadline)
                    .foregroundStyle(.secondary)
                Text(model.deviceName)
                    .font(.system(.title2, design: .rounded, weight: .bold))
            }
            Spacer()
            Image(systemName: "sparkles")
                .font(.title2)
                .foregroundStyle(.indigo, .purple)
                .symbolRenderingMode(.hierarchical)
        }
    }
}

private struct StationHeroCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            HStack {
                HStack(spacing: 9) {
                    Circle()
                        .fill(.green)
                        .frame(width: 10, height: 10)
                        .shadow(color: .green.opacity(0.45), radius: 5)
                    Text("DeskFlow Station")
                        .font(.headline.weight(.bold))
                }
                Spacer()
                Text("READY")
                    .font(.caption2.weight(.bold))
                    .foregroundStyle(.indigo)
                    .padding(.horizontal, 9)
                    .padding(.vertical, 5)
                    .background(.indigo.opacity(0.12), in: Capsule())
            }

            HStack(spacing: 12) {
                StationMetric(icon: "bolt.fill", title: "Focus", value: model.client.focusStatus.isActive ? "Active" : "Idle", tint: .orange)
                Divider().frame(height: 34)
                StationMetric(icon: "note.text", title: "Notes", value: "\(model.client.notes.count)", tint: .indigo)
                Divider().frame(height: 34)
                StationMetric(icon: "calendar", title: "Events", value: "\(model.client.countdowns.count)", tint: .purple)
            }
        }
        .padding(18)
        .deskFlowGlass(cornerRadius: 26)
    }
}

private struct StationMetric: View {
    let icon: String
    let title: String
    let value: String
    let tint: Color

    var body: some View {
        HStack(spacing: 7) {
            Image(systemName: icon)
                .font(.caption.weight(.bold))
                .foregroundStyle(tint)
            VStack(alignment: .leading, spacing: 1) {
                Text(value)
                    .font(.subheadline.weight(.bold))
                Text(title)
                    .font(.caption2)
                    .foregroundStyle(.secondary)
            }
        }
        .frame(maxWidth: .infinity, alignment: .leading)
    }
}

private struct FocusCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        VStack(alignment: .leading, spacing: 15) {
            HStack {
                Label("Focus Mode", systemImage: model.client.focusStatus.isActive ? "lock.fill" : "timer")
                    .font(.headline.weight(.bold))
                Spacer()
                Text(model.client.focusStatus.isActive ? "IN SESSION" : "25 MIN")
                    .font(.caption2.weight(.bold))
                    .foregroundStyle(model.client.focusStatus.isActive ? .orange : .secondary)
            }

            if model.client.focusStatus.isActive {
                HStack(alignment: .firstTextBaseline) {
                    Text(focusTime)
                        .font(.system(size: 42, weight: .bold, design: .rounded))
                        .monospacedDigit()
                    Text("remaining")
                        .font(.subheadline)
                        .foregroundStyle(.secondary)
                }
                Button { Task { await model.requestChallenge() } } label: {
                    Label("Request unlock challenge", systemImage: "key.fill")
                        .frame(maxWidth: .infinity)
                }
                .buttonStyle(.borderedProminent)
                if let challenge = model.challenge {
                    VStack(alignment: .leading, spacing: 10) {
                        Text(challenge.question)
                            .font(.subheadline.weight(.semibold))
                        HStack {
                            TextField("Answer", text: $model.challengeAnswer)
                                .keyboardType(.numberPad)
                                .textFieldStyle(.roundedBorder)
                            Button("Verify") { Task { await model.verifyChallenge() } }
                                .buttonStyle(.bordered)
                        }
                    }
                    .padding(12)
                    .background(.orange.opacity(0.1), in: RoundedRectangle(cornerRadius: 15))
                }
            } else {
                Text("Set a calm 25-minute session and keep your attention on one thing.")
                    .font(.subheadline)
                    .foregroundStyle(.secondary)
                Button { Task { await model.startFocus() } } label: {
                    Label("Start deep work", systemImage: "play.fill")
                        .frame(maxWidth: .infinity)
                }
                .buttonStyle(.borderedProminent)
            }
        }
        .padding(18)
        .deskFlowGlass(cornerRadius: 26)
    }

    private var focusTime: String {
        let seconds = max(model.client.focusStatus.remainingSeconds ?? 0, 0)
        return String(format: "%02d:%02d", seconds / 60, seconds % 60)
    }
}

private struct NotesCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        VStack(alignment: .leading, spacing: 13) {
            CardHeading(title: "Notes", icon: "note.text", count: model.client.notes.count)
            HStack(alignment: .bottom, spacing: 9) {
                TextField("Capture a thought", text: $model.noteDraft, axis: .vertical)
                    .lineLimit(1...3)
                    .textFieldStyle(.roundedBorder)
                Button { Task { await model.addNote() } } label: {
                    Image(systemName: "plus")
                        .font(.headline.weight(.bold))
                        .frame(width: 38, height: 38)
                }
                .buttonStyle(.borderedProminent)
                .disabled(model.noteDraft.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
            }
            if model.client.notes.isEmpty {
                EmptyCardLine(text: "Your desk is clear. Add a note when something matters.", icon: "tray")
            } else {
                ForEach(model.client.notes) { note in
                    HStack(alignment: .top, spacing: 10) {
                        Image(systemName: note.pinned == true || note.isPinned == true ? "pin.fill" : "circle.fill")
                            .font(.caption2)
                            .foregroundStyle(note.pinned == true || note.isPinned == true ? .orange : .indigo)
                            .padding(.top, 4)
                        Text(note.displayText)
                            .font(.subheadline)
                            .frame(maxWidth: .infinity, alignment: .leading)
                        Button(role: .destructive) { Task { await model.deleteNote(note) } } label: {
                            Image(systemName: "trash")
                                .font(.caption)
                        }
                        .buttonStyle(.plain)
                    }
                    if note.id != model.client.notes.last?.id { Divider() }
                }
            }
        }
        .padding(18)
        .deskFlowGlass(cornerRadius: 26)
    }
}

private struct CountdownsCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        VStack(alignment: .leading, spacing: 13) {
            CardHeading(title: "Countdowns", icon: "calendar", count: model.client.countdowns.count)
            VStack(spacing: 9) {
                TextField("Event name", text: $model.countdownName)
                    .textFieldStyle(.roundedBorder)
                HStack(spacing: 9) {
                    TextField("YYYY-MM-DD", text: $model.countdownDate)
                        .textInputAutocapitalization(.never)
                        .textFieldStyle(.roundedBorder)
                    Button { Task { await model.addCountdown() } } label: {
                        Image(systemName: "plus")
                            .font(.headline.weight(.bold))
                            .frame(width: 38, height: 38)
                    }
                    .buttonStyle(.borderedProminent)
                    .disabled(model.countdownName.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty || model.countdownDate.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
                }
            }
            if model.client.countdowns.isEmpty {
                EmptyCardLine(text: "Keep an important date in view.", icon: "calendar.badge.plus")
            } else {
                ForEach(model.client.countdowns) { countdown in
                    HStack {
                        Image(systemName: "calendar.badge.clock")
                            .foregroundStyle(.purple)
                        VStack(alignment: .leading, spacing: 2) {
                            Text(countdown.displayName)
                                .font(.subheadline.weight(.semibold))
                            Text(countdown.targetDate ?? "No date")
                                .font(.caption)
                                .foregroundStyle(.secondary)
                        }
                        Spacer()
                        if let days = countdown.daysLeft {
                            Text("\(days)d")
                                .font(.headline.weight(.bold))
                                .foregroundStyle(.purple)
                        }
                    }
                }
            }
        }
        .padding(18)
        .deskFlowGlass(cornerRadius: 26)
    }
}

private struct PairingCard: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        VStack(alignment: .leading, spacing: 18) {
            Image(systemName: "link.badge.plus")
                .font(.system(size: 34, weight: .bold))
                .foregroundStyle(.indigo, .purple)
            VStack(alignment: .leading, spacing: 5) {
                Text("Connect your desk")
                    .font(.system(.title2, design: .rounded, weight: .bold))
                Text("Pair this iPhone with DeskFlow to control Focus Mode, notes, and countdowns from one calm dashboard.")
                    .font(.subheadline)
                    .foregroundStyle(.secondary)
            }
            TextField("Device name", text: $model.deviceName)
                .textFieldStyle(.roundedBorder)
            TextField("6-character pairing code", text: $model.pairingCode)
                .textInputAutocapitalization(.characters)
                .autocorrectionDisabled()
                .textFieldStyle(.roundedBorder)
            Button { Task { await model.pair() } } label: {
                Label("Pair device", systemImage: "arrow.right.circle.fill")
                    .frame(maxWidth: .infinity)
            }
            .buttonStyle(.borderedProminent)
            .disabled(model.isWorking || model.pairingCode.count < 6)
            Text("Your device token is protected in Keychain.")
                .font(.caption)
                .foregroundStyle(.tertiary)
        }
        .padding(22)
        .deskFlowGlass(cornerRadius: 28)
        .padding(.top, 24)
    }
}

private struct CardHeading: View {
    let title: String
    let icon: String
    let count: Int

    var body: some View {
        HStack {
            Label(title, systemImage: icon)
                .font(.headline.weight(.bold))
            Spacer()
            Text("\(count)")
                .font(.caption.weight(.bold))
                .foregroundStyle(.secondary)
                .frame(minWidth: 25, minHeight: 25)
                .background(.secondary.opacity(0.12), in: Circle())
        }
    }
}

private struct EmptyCardLine: View {
    let text: String
    let icon: String

    var body: some View {
        Label(text, systemImage: icon)
            .font(.subheadline)
            .foregroundStyle(.secondary)
            .padding(.vertical, 4)
    }
}

private extension View {
    @ViewBuilder
    func deskFlowGlass(cornerRadius: CGFloat) -> some View {
        if #available(iOS 26.0, *) {
            self.glassEffect(.regular, in: .rect(cornerRadius: cornerRadius))
        } else {
            self
                .background(.ultraThinMaterial, in: RoundedRectangle(cornerRadius: cornerRadius, style: .continuous))
                .overlay {
                    RoundedRectangle(cornerRadius: cornerRadius, style: .continuous)
                        .stroke(.white.opacity(0.26), lineWidth: 0.8)
                }
                .shadow(color: .indigo.opacity(0.08), radius: 16, y: 7)
        }
    }
}
