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
    public let deviceToken: String?
    public let deviceId: String?
    public let deviceName: String?

    enum CodingKeys: String, CodingKey {
        case deviceToken = "device_token"
        case deviceId = "device_id"
        case deviceName = "device_name"
    }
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
