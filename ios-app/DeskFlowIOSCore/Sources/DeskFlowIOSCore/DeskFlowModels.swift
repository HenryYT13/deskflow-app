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
    public let online: Bool?
    public let connected: Bool?
    public let batteryPct: Int?
    public let displayBatteryPct: Int?
    public let virtualBattery: Bool?
    public let voltage: Double?
    public let wifiRssi: Int?
    public let currentView: String?
    public let weather: String?
    public let mathActive: Bool?
    public let externalSpeaker: Bool?
    public let buzzerEnabled: Bool?
    public let audioMuted: Bool?
    public let audioSource: String?

    enum CodingKeys: String, CodingKey {
        case online
        case connected
        case batteryPct = "battery_pct"
        case displayBatteryPct = "display_battery_pct"
        case virtualBattery = "virtual_battery"
        case voltage
        case wifiRssi = "wifi_rssi"
        case currentView = "current_view"
        case weather
        case mathActive = "math_active"
        case externalSpeaker = "external_speaker"
        case buzzerEnabled = "buzzer_enabled"
        case audioMuted = "audio_muted"
        case audioSource = "audio_source"
    }
}

public struct DeskFlowMelodyPreset: Codable, Equatable, Identifiable, Sendable {
    public let id: String
    public let title: String
    public let artist: String?
    public let noteCount: Int?

    enum CodingKeys: String, CodingKey {
        case id, title, artist
        case noteCount = "note_count"
    }
}

public struct MelodyPresetsResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let presets: [DeskFlowMelodyPreset]?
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

public struct SpotifyStatus: Codable, Equatable, Sendable {
    public let isPlaying: Bool?
    public let track: String?
    public let artist: String?
    public let album: String?
    public let progressPct: Int?
    public let volume: Int?
    public let deviceName: String?
    public let coverUrl: String?
    public let lyricCurr: String?
    public let lyricNext: String?

    public init(
        isPlaying: Bool? = nil,
        track: String? = nil,
        artist: String? = nil,
        album: String? = nil,
        progressPct: Int? = nil,
        volume: Int? = nil,
        deviceName: String? = nil,
        coverUrl: String? = nil,
        lyricCurr: String? = nil,
        lyricNext: String? = nil
    ) {
        self.isPlaying = isPlaying
        self.track = track
        self.artist = artist
        self.album = album
        self.progressPct = progressPct
        self.volume = volume
        self.deviceName = deviceName
        self.coverUrl = coverUrl
        self.lyricCurr = lyricCurr
        self.lyricNext = lyricNext
    }

    enum CodingKeys: String, CodingKey {
        case isPlaying = "is_playing"
        case track, artist, album, volume
        case progressPct = "progress_pct"
        case deviceName = "device_name"
        case coverUrl = "cover_url"
        case lyricCurr = "lyric_curr"
        case lyricNext = "lyric_next"
    }
}

public struct DeskFlowAlarm: Codable, Identifiable, Equatable, Sendable {
    public let id: String
    public let time: String
    public let label: String?
    public let enabled: Bool?
    public let mathChallenge: Bool?

    public init(id: String, time: String, label: String? = nil, enabled: Bool? = true, mathChallenge: Bool? = false) {
        self.id = id
        self.time = time
        self.label = label
        self.enabled = enabled
        self.mathChallenge = mathChallenge
    }

    enum CodingKeys: String, CodingKey {
        case id, time, label, enabled
        case mathChallenge = "math_challenge"
    }
}

struct AlarmsEnvelope: Codable {
    let alarms: [DeskFlowAlarm]?
    let data: [DeskFlowAlarm]?
    var allAlarms: [DeskFlowAlarm] { alarms ?? data ?? [] }
}

public struct TimetableDay: Codable, Equatable, Sendable {
    public let dayName: String?
    public let morning: String?
    public let afternoon: String?
    public let uniform: String?

    enum CodingKeys: String, CodingKey {
        case dayName = "day_name"
        case morning, afternoon, uniform
    }
}

public struct TimetableResponse: Codable, Equatable, Sendable {
    public let today: TimetableDay?
    public let tomorrow: TimetableDay?
    public let liveLabel: String?
    public let liveSubject: String?

    enum CodingKeys: String, CodingKey {
        case today, tomorrow
        case liveLabel = "live_label"
        case liveSubject = "live_subject"
    }
}

public struct PairedDevice: Codable, Identifiable, Equatable, Sendable {
    public let id: String
    public let deviceName: String?
    public let platform: String?
    public let scopes: [String]?

    enum CodingKeys: String, CodingKey {
        case id = "device_id"
        case deviceName = "device_name"
        case platform, scopes
    }
}

struct DevicesEnvelope: Codable {
    let devices: [PairedDevice]?
    let data: [PairedDevice]?
    var allDevices: [PairedDevice] { devices ?? data ?? [] }
}

public struct DeskFlowAudioDispatchResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let cmdId: String?
    public let playbackState: String?
    public let stationOnline: Bool?
    public let externalSpeaker: Bool?
    public let audioOutputMode: String?
    public let buzzerEnabled: Bool?
    public let audioMuted: Bool?
    public let acked: Bool?
    public let ackOk: Bool?
    public let ackDetail: String?
    public let error: String?

    enum CodingKeys: String, CodingKey {
        case success
        case cmdId = "cmd_id"
        case playbackState = "playback_state"
        case stationOnline = "station_online"
        case externalSpeaker = "external_speaker"
        case audioOutputMode = "audio_output_mode"
        case buzzerEnabled = "buzzer_enabled"
        case audioMuted = "audio_muted"
        case acked
        case ackOk = "ack_ok"
        case ackDetail = "ack_detail"
        case error
    }
}

public struct DeskFlowAudioStatusResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let stationOnline: Bool?
    public let externalSpeaker: Bool?
    public let audioOutputMode: String?
    public let buzzerEnabled: Bool?
    public let audioMuted: Bool?
    public let audioSource: String?
    public let melodyPlaying: Bool?
    public let morsePlaying: Bool?
    public let alarmActive: Bool?
    public let playbackState: String?
    public let lastError: String?

    enum CodingKeys: String, CodingKey {
        case success
        case stationOnline = "station_online"
        case externalSpeaker = "external_speaker"
        case audioOutputMode = "audio_output_mode"
        case buzzerEnabled = "buzzer_enabled"
        case audioMuted = "audio_muted"
        case audioSource = "audio_source"
        case melodyPlaying = "melody_playing"
        case morsePlaying = "morse_playing"
        case alarmActive = "alarm_active"
        case playbackState = "playback_state"
        case lastError = "last_error"
    }
}

public struct StationSettings: Codable, Equatable, Sendable {
    public var darkmodeMode: String?
    public var darkmodeStart: String?
    public var darkmodeEnd: String?
    public var ledBrightness: Int?
    public var buzzerEnabled: Bool?
    public var clockStyle: String?

    public init(
        darkmodeMode: String? = nil,
        darkmodeStart: String? = nil,
        darkmodeEnd: String? = nil,
        ledBrightness: Int? = nil,
        buzzerEnabled: Bool? = nil,
        clockStyle: String? = nil
    ) {
        self.darkmodeMode = darkmodeMode
        self.darkmodeStart = darkmodeStart
        self.darkmodeEnd = darkmodeEnd
        self.ledBrightness = ledBrightness
        self.buzzerEnabled = buzzerEnabled
        self.clockStyle = clockStyle
    }

    enum CodingKeys: String, CodingKey {
        case darkmodeMode = "darkmode_mode"
        case darkmodeStart = "darkmode_start"
        case darkmodeEnd = "darkmode_end"
        case ledBrightness = "led_brightness"
        case buzzerEnabled = "buzzer_enabled"
        case clockStyle = "clock_style"
    }
}

struct SettingsEnvelope: Codable {
    let settings: StationSettings?
    let data: StationSettings?
    var resolved: StationSettings { settings ?? data ?? StationSettings() }
}

/// Hardware-independent local Focus session state so iOS Focus sessions
/// work smoothly even when the physical ESP32 station or backend is offline.
public struct StandaloneFocusSession: Equatable, Sendable {
    public var isActive: Bool
    public var totalSeconds: Int
    public var remainingSeconds: Int
    public var reason: String
    public var startedAt: Date?

    public init(isActive: Bool = false, totalSeconds: Int = 0, remainingSeconds: Int = 0, reason: String = "Deep Work", startedAt: Date? = nil) {
        self.isActive = isActive
        self.totalSeconds = totalSeconds
        self.remainingSeconds = remainingSeconds
        self.reason = reason
        self.startedAt = startedAt
    }

    public mutating func start(durationMinutes: Int, reason: String = "Deep Work", now: Date = Date()) {
        let clamped = max(1, min(durationMinutes, 300))
        self.isActive = true
        self.totalSeconds = clamped * 60
        self.remainingSeconds = clamped * 60
        self.reason = reason.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty ? "Deep Work" : reason
        self.startedAt = now
    }

    public mutating func tick() {
        guard isActive else { return }
        if remainingSeconds > 1 {
            remainingSeconds -= 1
        } else {
            remainingSeconds = 0
            isActive = false
        }
    }

    public mutating func stop() {
        isActive = false
        remainingSeconds = 0
        startedAt = nil
    }
}

// MARK: - Optional Donations (Server-Authoritative SePay / VietQR)

public struct DonationRecord: Codable, Identifiable, Equatable, Sendable {
    public let id: String
    public let paymentCode: String
    public let amountVnd: Int?
    public let anonymous: Bool
    public let status: String
    public let createdAt: Int
    public let expiresAt: Int
    public let completedAt: Int?
    public let confirmationCount: Int?
    public let totalConfirmedVnd: Int?
    public let lastConfirmedAmountVnd: Int?
    public let lastConfirmationId: String?

    public init(
        id: String,
        paymentCode: String,
        amountVnd: Int? = nil,
        anonymous: Bool = false,
        status: String,
        createdAt: Int,
        expiresAt: Int,
        completedAt: Int? = nil,
        confirmationCount: Int? = nil,
        totalConfirmedVnd: Int? = nil,
        lastConfirmedAmountVnd: Int? = nil,
        lastConfirmationId: String? = nil
    ) {
        self.id = id
        self.paymentCode = paymentCode
        self.amountVnd = amountVnd
        self.anonymous = anonymous
        self.status = status
        self.createdAt = createdAt
        self.expiresAt = expiresAt
        self.completedAt = completedAt
        self.confirmationCount = confirmationCount
        self.totalConfirmedVnd = totalConfirmedVnd
        self.lastConfirmedAmountVnd = lastConfirmedAmountVnd
        self.lastConfirmationId = lastConfirmationId
    }

    enum CodingKeys: String, CodingKey {
        case id, anonymous, status
        case paymentCode = "payment_code"
        case amountVnd = "amount_vnd"
        case createdAt = "created_at"
        case expiresAt = "expires_at"
        case completedAt = "completed_at"
        case confirmationCount = "confirmation_count"
        case totalConfirmedVnd = "total_confirmed_vnd"
        case lastConfirmedAmountVnd = "last_confirmed_amount_vnd"
        case lastConfirmationId = "last_confirmation_id"
    }
}

public struct DonationPayment: Codable, Equatable, Sendable {
    public let bank: String
    public let account: String
    public let accountHolder: String?
    public let amountVnd: Int?
    public let memo: String
    public let qrImageUrl: String
    public let qrDownloadUrl: String?

    public init(
        bank: String,
        account: String,
        accountHolder: String? = nil,
        amountVnd: Int? = nil,
        memo: String,
        qrImageUrl: String,
        qrDownloadUrl: String? = nil
    ) {
        self.bank = bank
        self.account = account
        self.accountHolder = accountHolder
        self.amountVnd = amountVnd
        self.memo = memo
        self.qrImageUrl = qrImageUrl
        self.qrDownloadUrl = qrDownloadUrl
    }

    enum CodingKeys: String, CodingKey {
        case bank, account, memo
        case accountHolder = "account_holder"
        case amountVnd = "amount_vnd"
        case qrImageUrl = "qr_image_url"
        case qrDownloadUrl = "qr_download_url"
    }
}

public struct DonationResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let donation: DonationRecord
    public let payment: DonationPayment?
    public let sessionToken: String?

    enum CodingKeys: String, CodingKey {
        case success, donation, payment
        case sessionToken = "session_token"
    }
}

public struct DonationConfirmation: Codable, Identifiable, Equatable, Sendable {
    public let id: String
    public let donationId: String
    public let paymentCode: String
    public let amountVnd: Int
    public let confirmedAt: Int
    public let seq: Int?
    public let gatewayTransactionId: String?

    enum CodingKeys: String, CodingKey {
        case id, seq
        case donationId = "donation_id"
        case paymentCode = "payment_code"
        case amountVnd = "amount_vnd"
        case confirmedAt = "confirmed_at"
        case gatewayTransactionId = "gateway_transaction_id"
    }
}

public struct DonationConfirmationsResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let confirmations: [DonationConfirmation]
    public let statistics: DonationStatistics?
}

public struct DonationHistoryResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let donations: [DonationRecord]
}

public struct DonationStatistics: Codable, Equatable, Sendable {
    public let completedCount: Int
    public let completedAmountVnd: Int

    enum CodingKeys: String, CodingKey {
        case completedCount = "completed_count"
        case completedAmountVnd = "completed_amount_vnd"
    }
}

public struct DonationStatisticsResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let statistics: DonationStatistics
}

public struct OtaDetectedHardware: Codable, Equatable, Sendable {
    public let firmwareVariant: String
    public let targetMcu: String
    public let partitionLayout: String?

    enum CodingKeys: String, CodingKey {
        case firmwareVariant = "firmware_variant"
        case targetMcu = "target_mcu"
        case partitionLayout = "partition_layout"
    }
}

public struct OtaStatus: Codable, Equatable, Sendable {
    public let hasFirmware: Bool?
    public let version: String?
    public let latestVersion: String?
    public let updateAvailable: Bool?
    public let releaseNotes: String?
    public let releaseUrl: String?
    public let firmwareVariant: String?
    public let hasSignedManifest: Bool?
    public let cachedBinaryCompatible: Bool?
    public let compatibilityError: String?
    public let sizeBytes: Int?
    public let stationFwVersion: String?
    public let stationOnline: Bool?
    public let stationProgress: String?
    public let stationProgressStage: String?
    public let stationProgressPercent: Int?
    public let stationProgressDetail: String?
    public let detectedHardware: OtaDetectedHardware?

    enum CodingKeys: String, CodingKey {
        case version
        case hasFirmware = "has_firmware"
        case latestVersion = "latest_version"
        case updateAvailable = "update_available"
        case releaseNotes = "release_notes"
        case releaseUrl = "release_url"
        case firmwareVariant = "firmware_variant"
        case hasSignedManifest = "has_signed_manifest"
        case cachedBinaryCompatible = "cached_binary_compatible"
        case compatibilityError = "compatibility_error"
        case sizeBytes = "size_bytes"
        case stationFwVersion = "station_fw_version"
        case stationOnline = "station_online"
        case stationProgress = "station_progress"
        case stationProgressStage = "station_progress_stage"
        case stationProgressPercent = "station_progress_percent"
        case stationProgressDetail = "station_progress_detail"
        case detectedHardware = "detected_hardware"
    }
}

public struct OtaStatusResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let data: OtaStatus?
}

public struct OtaCheckUpdateRequest: Codable, Equatable, Sendable {
    public let autoPull: Bool
    public let autoFlash: Bool
    public let force: Bool
    public let variant: String?

    public init(autoPull: Bool = true, autoFlash: Bool = false, force: Bool = false, variant: String? = nil) {
        self.autoPull = autoPull
        self.autoFlash = autoFlash
        self.force = force
        self.variant = variant
    }

    enum CodingKeys: String, CodingKey {
        case force, variant
        case autoPull = "auto_pull"
        case autoFlash = "auto_flash"
    }
}

public struct OtaCheckUpdateResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let latestVersion: String?
    public let currentEspVersion: String?
    public let tagName: String?
    public let firmwareVariant: String?
    public let releaseNotes: String?
    public let updateAvailable: Bool?
    public let pulled: Bool?
    public let flashed: Bool?

    enum CodingKeys: String, CodingKey {
        case success, pulled, flashed
        case latestVersion = "latest_version"
        case currentEspVersion = "current_esp_version"
        case tagName = "tag_name"
        case firmwareVariant = "firmware_variant"
        case releaseNotes = "release_notes"
        case updateAvailable = "update_available"
    }
}

public struct OtaFlashRequest: Codable, Equatable, Sendable {
    public let variant: String?
    public init(variant: String? = nil) { self.variant = variant }
}

public struct OtaFlashResponse: Codable, Equatable, Sendable {
    public let success: Bool?
    public let version: String?
    public let firmwareVariant: String?
    enum CodingKeys: String, CodingKey {
        case success, version
        case firmwareVariant = "firmware_variant"
    }
}
