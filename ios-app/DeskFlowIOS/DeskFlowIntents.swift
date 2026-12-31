import Foundation
import AppIntents

@available(iOS 16.0, *)
struct StartDeskFlowFocusIntent: AppIntent {
    static var title: LocalizedStringResource = "Start DeskFlow Focus"
    static var description = IntentDescription("Starts a DeskFlow Focus Mode session on your paired account.")

    @Parameter(title: "Minutes", default: 25)
    var minutes: Int

    @Parameter(title: "Reason", default: "Deep Work")
    var reason: String

    @MainActor
    func perform() async throws -> some IntentResult & ProvidesDialog {
        let client = DeskFlowAPIClient()
        guard client.isPaired else {
            return .result(dialog: "Open DeskFlow and pair your iPhone before starting a synced Focus session.")
        }
        let duration = max(1, min(minutes, 180))
        _ = try await client.startFocus(durationMinutes: duration, reason: reason)
        await DeskFlowNotificationManager.shared.scheduleFocusComplete(inSeconds: duration * 60, reason: reason)
        return .result(dialog: "DeskFlow Focus started for \(duration) minutes.")
    }
}

@available(iOS 16.0, *)
struct CheckDeskFlowFocusIntent: AppIntent {
    static var title: LocalizedStringResource = "Check DeskFlow Focus Status"
    static var description = IntentDescription("Checks whether a DeskFlow Focus session is currently active.")

    @MainActor
    func perform() async throws -> some IntentResult & ProvidesDialog {
        let client = DeskFlowAPIClient()
        guard client.isPaired else {
            return .result(dialog: "DeskFlow is not paired yet.")
        }
        let status = try await client.fetchFocusStatus()
        if status.isActive {
            let mins = max(1, (status.remainingSeconds ?? 0) / 60)
            return .result(dialog: "DeskFlow Focus is active with about \(mins) minutes remaining.")
        }
        return .result(dialog: "DeskFlow Focus is currently inactive.")
    }
}

@available(iOS 16.0, *)
struct ToggleDeskFlowLampIntent: AppIntent {
    static var title: LocalizedStringResource = "Toggle DeskFlow Station Lamp"
    static var description = IntentDescription("Turns the DeskFlow WS2812B LED ring on or off.")

    @Parameter(title: "Turn On", default: true)
    var turnOn: Bool

    @MainActor
    func perform() async throws -> some IntentResult & ProvidesDialog {
        let client = DeskFlowAPIClient()
        guard client.isPaired else {
            return .result(dialog: "Pair DeskFlow first to control the station lamp.")
        }
        try await client.setLampPower(on: turnOn)
        return .result(dialog: turnOn ? "DeskFlow lamp turned on." : "DeskFlow lamp turned off.")
    }
}

@available(iOS 16.0, *)
struct SwitchDeskFlowViewIntent: AppIntent {
    static var title: LocalizedStringResource = "Switch DeskFlow Display View"
    static var description = IntentDescription("Switches the DeskFlow ESP32 display to vinyl, clock, weather, lyrics, or main.")

    @Parameter(title: "View", default: "vinyl")
    var view: String

    @MainActor
    func perform() async throws -> some IntentResult & ProvidesDialog {
        let client = DeskFlowAPIClient()
        guard client.isPaired else {
            return .result(dialog: "Pair DeskFlow first to switch station views.")
        }
        try await client.switchDisplayView(view)
        return .result(dialog: "Switched DeskFlow display to \(view).")
    }
}

@available(iOS 16.0, *)
struct DeskFlowAppShortcuts: AppShortcutsProvider {
    static var appShortcuts: [AppShortcut] {
        AppShortcut(
            intent: StartDeskFlowFocusIntent(),
            phrases: [
                "Start focus in \(.applicationName)",
                "Begin \(.applicationName) focus session"
            ],
            shortTitle: "Start Focus",
            systemImageName: "timer"
        )
        AppShortcut(
            intent: CheckDeskFlowFocusIntent(),
            phrases: [
                "Check focus status in \(.applicationName)"
            ],
            shortTitle: "Focus Status",
            systemImageName: "checkmark.shield"
        )
        AppShortcut(
            intent: ToggleDeskFlowLampIntent(),
            phrases: [
                "Toggle lamp in \(.applicationName)"
            ],
            shortTitle: "Station Lamp",
            systemImageName: "lightbulb"
        )
        AppShortcut(
            intent: SwitchDeskFlowViewIntent(),
            phrases: [
                "Switch display in \(.applicationName)"
            ],
            shortTitle: "Switch View",
            systemImageName: "display"
        )
    }
}
