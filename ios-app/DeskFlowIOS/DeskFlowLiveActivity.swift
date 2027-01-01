import Foundation
import UserNotifications
#if canImport(ActivityKit)
import ActivityKit
#endif

@MainActor
final class DeskFlowNotificationManager: ObservableObject {
    static let shared = DeskFlowNotificationManager()
    @Published var authorizationStatus: UNAuthorizationStatus = .notDetermined

    private let focusCompleteId = "io.vn.thetechdude.deskflow.focus.complete"

    func refreshStatus() async {
        let settings = await UNUserNotificationCenter.current().notificationSettings()
        authorizationStatus = settings.authorizationStatus
    }

    @discardableResult
    func requestPermission() async -> Bool {
        do {
            let granted = try await UNUserNotificationCenter.current().requestAuthorization(options: [.alert, .sound, .badge])
            await refreshStatus()
            return granted
        } catch {
            return false
        }
    }

    func scheduleFocusComplete(inSeconds seconds: Int, reason: String) async {
        guard seconds >= 5 else { return }
        await refreshStatus()
        guard authorizationStatus == .authorized || authorizationStatus == .provisional else { return }
        cancelFocusNotifications()

        let content = UNMutableNotificationContent()
        content.title = "DeskFlow Focus Complete"
        content.body = "Finished \"\(reason)\". Great work!"
        content.sound = .default

        let trigger = UNTimeIntervalNotificationTrigger(timeInterval: TimeInterval(seconds), repeats: false)
        let request = UNNotificationRequest(identifier: focusCompleteId, content: content, trigger: trigger)
        try? await UNUserNotificationCenter.current().add(request)
    }

    func cancelFocusNotifications() {
        UNUserNotificationCenter.current().removePendingNotificationRequests(withIdentifiers: [focusCompleteId])
    }

    func postDonationConfirmed(confirmationId: String, title: String, body: String) async {
        await refreshStatus()
        guard authorizationStatus == .authorized || authorizationStatus == .provisional else { return }
        let content = UNMutableNotificationContent()
        content.title = title
        content.body = body
        content.sound = .default

        let request = UNNotificationRequest(
            identifier: "io.vn.thetechdude.deskflow.donation.\(confirmationId)",
            content: content,
            trigger: nil
        )
        try? await UNUserNotificationCenter.current().add(request)
    }
}

#if canImport(ActivityKit)
@available(iOS 16.1, *)
public struct DeskFlowFocusAttributes: ActivityAttributes {
    public struct ContentState: Codable, Hashable {
        public var endTime: Date
        public var remainingSeconds: Int
        public var isStandalone: Bool
    }

    public var reason: String
}

@available(iOS 16.1, *)
@MainActor
final class DeskFlowLiveActivityManager {
    static let shared = DeskFlowLiveActivityManager()
    private var currentActivity: Activity<DeskFlowFocusAttributes>?

    func startOrUpdate(reason: String, remainingSeconds: Int, isStandalone: Bool) {
        guard ActivityAuthorizationInfo().areActivitiesEnabled, remainingSeconds > 0 else { return }
        let state = DeskFlowFocusAttributes.ContentState(
            endTime: Date().addingTimeInterval(TimeInterval(remainingSeconds)),
            remainingSeconds: remainingSeconds,
            isStandalone: isStandalone
        )
        if let activity = currentActivity {
            Task {
                await activity.update(using: state)
            }
            return
        }
        let attrs = DeskFlowFocusAttributes(reason: reason)
        currentActivity = try? Activity<DeskFlowFocusAttributes>.request(
            attributes: attrs,
            contentState: state,
            pushType: nil
        )
    }

    func endAll() {
        guard let activity = currentActivity else { return }
        currentActivity = nil
        Task {
            await activity.end(dismissalPolicy: .immediate)
        }
    }
}
#endif
