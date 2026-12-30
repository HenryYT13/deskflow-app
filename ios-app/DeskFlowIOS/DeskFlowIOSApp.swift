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
            List {
                if !model.client.isPaired {
                    PairingSection()
                } else {
                    FocusSection()
                    NotesSection()
                    CountdownsSection()
                }
            }
            .navigationTitle("DeskFlow")
            .toolbar {
                ToolbarItem(placement: .topBarTrailing) {
                    Button { Task { await model.refresh() } } label: {
                        Image(systemName: "arrow.clockwise")
                    }
                    .disabled(model.isWorking)
                }
            }
            .overlay {
                if let message = model.message {
                    VStack {
                        Spacer()
                        Text(message)
                            .font(.footnote.weight(.medium))
                            .foregroundStyle(.white)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 10)
                            .background(.black.opacity(0.82), in: Capsule())
                            .padding(.bottom, 18)
                    }
                    .transition(.move(edge: .bottom).combined(with: .opacity))
                }
            }
        }
    }
}

private struct PairingSection: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        Section {
            TextField("Device name", text: $model.deviceName)
            TextField("6-character pairing code", text: $model.pairingCode)
                .textInputAutocapitalization(.characters)
                .autocorrectionDisabled()
            Button("Pair device") { Task { await model.pair() } }
                .disabled(model.isWorking || model.pairingCode.count < 6)
        } header: {
            Label("Connect DeskFlow", systemImage: "link.badge.plus")
        } footer: {
            Text("Pairing uses the DeskFlow backend. No token is stored in UserDefaults.")
        }
    }
}

private struct FocusSection: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        Section {
            Label(model.client.focusStatus.isActive ? "Focus Mode active" : "Focus Mode inactive", systemImage: model.client.focusStatus.isActive ? "lock.fill" : "lock.open")
            if model.client.focusStatus.isActive {
                Button("Request unlock challenge") { Task { await model.requestChallenge() } }
                if let challenge = model.challenge {
                    Text(challenge.question).font(.headline)
                    TextField("Integer answer", text: $model.challengeAnswer)
                        .keyboardType(.numberPad)
                    Button("Verify answer") { Task { await model.verifyChallenge() } }
                }
            } else {
                Button("Start 25-minute Focus") { Task { await model.startFocus() } }
            }
        } header: {
            Label("Focus", systemImage: "timer")
        }
    }
}

private struct NotesSection: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        Section {
            TextField("Write a note", text: $model.noteDraft, axis: .vertical)
            Button("Add note") { Task { await model.addNote() } }
                .disabled(model.noteDraft.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
            ForEach(model.client.notes) { note in
                HStack {
                    Text(note.displayText)
                    Spacer()
                    Button(role: .destructive) {
                        Task { _ = try? await model.client.deleteNote(id: note.id) }
                    } label: { Image(systemName: "trash") }
                }
            }
        } header: {
            Label("Notes", systemImage: "note.text")
        }
    }
}

private struct CountdownsSection: View {
    @EnvironmentObject private var model: DeskFlowIOSAppModel

    var body: some View {
        Section {
            TextField("Event name", text: $model.countdownName)
            TextField("Target date (YYYY-MM-DD)", text: $model.countdownDate)
                .textInputAutocapitalization(.never)
            Button("Add countdown") { Task { await model.addCountdown() } }
                .disabled(model.countdownName.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty || model.countdownDate.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
            ForEach(model.client.countdowns) { countdown in
                VStack(alignment: .leading) {
                    Text(countdown.displayName).font(.headline)
                    Text(countdown.targetDate ?? "")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
            }
        } header: {
            Label("Countdowns", systemImage: "calendar")
        }
    }
}
