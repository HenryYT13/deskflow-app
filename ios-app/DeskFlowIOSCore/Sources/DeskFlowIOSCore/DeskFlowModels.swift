import Foundation

public struct DeskFlowNote: Codable, Identifiable, Equatable, Sendable {
    public let id: String
    public let content: String?
    public let text: String?
    public let color: String?
    public let pinned: Bool?
    public let isPinned: Bool?

    public init(id: String, content: String? = nil, text: String? = nil, color: String? = nil, pinned: Bool? = nil, isPinned: Bool? = nil) {
        self.id = id
        self.content = content
        self.text = text
        self.color = color
        self.pinned = pinned
        self.isPinned = isPinned
    }

    enum CodingKeys: String, CodingKey {
        case id, content, text, color, pinned
        case isPinned = "is_pinned"
    }

    public var displayText: String {
        if let content, !content.isEmpty { return content }
        return text ?? ""
    }
}

public struct DeskFlowCountdown: Codable, Identifiable, Equatable, Sendable {
    public let id: String
    public let name: String?
    public let title: String?
    public let targetDate: String?
    public let daysLeft: Int?

    public init(id: String, name: String? = nil, title: String? = nil, targetDate: String? = nil, daysLeft: Int? = nil) {
        self.id = id
        self.name = name
        self.title = title
        self.targetDate = targetDate
        self.daysLeft = daysLeft
    }

    enum CodingKeys: String, CodingKey {
        case id, name, title
        case targetDate = "target_date"
        case daysLeft = "days_left"
    }

    public var displayName: String {
        if let name, !name.isEmpty { return name }
        return title ?? "Event"
    }
}

public struct FocusStatus: Codable, Equatable, Sendable {
    public let enabled: Bool?
    public let focusActive: Bool?
    public let remainingSeconds: Int?

    public init(enabled: Bool? = nil, focusActive: Bool? = nil, remainingSeconds: Int? = nil) {
        self.enabled = enabled
        self.focusActive = focusActive
        self.remainingSeconds = remainingSeconds
    }

    enum CodingKeys: String, CodingKey {
        case enabled
        case focusActive = "focus_active"
        case remainingSeconds = "remaining_seconds"
    }

    public var isActive: Bool { focusActive ?? enabled ?? false }
}

public struct FocusChallenge: Codable, Equatable, Sendable {
    public let challengeId: String
    public let question: String

    enum CodingKeys: String, CodingKey {
        case challengeId = "challenge_id"
        case question
    }
}

public struct VerifyChallengeResponse: Codable, Equatable, Sendable {
    public let correct: Bool
    public let newChallenge: FocusChallenge?

    enum CodingKeys: String, CodingKey {
        case correct
        case newChallenge = "new_challenge"
    }
}

public struct PairResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let deviceToken: String?
    public let deviceId: String?
    public let deviceName: String?
    public let scopes: [String]?
    public let expiresAt: String?
    public let pairedAt: String?

    enum CodingKeys: String, CodingKey {
        case success
        case deviceToken = "device_token"
        case deviceId = "device_id"
        case deviceName = "device_name"
        case scopes
        case expiresAt = "expires_at"
        case pairedAt = "paired_at"
    }
}

public struct SessionMetadata: Codable, Equatable, Sendable {
    public let deviceId: String
    public let deviceName: String?
    public let scopes: [String]
    public let expiresAt: String?
    public let pairedAt: String?

    public init(deviceId: String, deviceName: String? = nil, scopes: [String] = [], expiresAt: String? = nil, pairedAt: String? = nil) {
        self.deviceId = deviceId
        self.deviceName = deviceName
        self.scopes = scopes
        self.expiresAt = expiresAt
        self.pairedAt = pairedAt
    }
}

public struct StationStatus: Codable, Equatable, Sendable {
    public let batteryPct: Int?
    public let voltage: Double?
    public let wifiRssi: Int?
    public let currentView: String?
    public let weather: String?
    public let mathActive: Bool?

    enum CodingKeys: String, CodingKey {
        case batteryPct = "battery_pct"
        case voltage
        case wifiRssi = "wifi_rssi"
        case currentView = "current_view"
        case weather
        case mathActive = "math_active"
    }
}

public struct SystemStatusResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let data: SystemStatusData?

    public init(success: Bool? = nil, data: SystemStatusData? = nil) {
        self.success = success
        self.data = data
    }
}

public struct SystemStatusData: Codable, Equatable, Sendable {
    public let station: StationStatus?
}


struct NotesEnvelope: Codable {
    let notes: [DeskFlowNote]?
    let data: [DeskFlowNote]?

    var allNotes: [DeskFlowNote] { notes ?? data ?? [] }
}

struct CountdownsEnvelope: Codable {
    let countdowns: [DeskFlowCountdown]?
    let data: [DeskFlowCountdown]?

    var allCountdowns: [DeskFlowCountdown] { countdowns ?? data ?? [] }
}
