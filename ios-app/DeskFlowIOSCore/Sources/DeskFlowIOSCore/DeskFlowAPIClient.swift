import Foundation
import Combine

public enum DeskFlowAPIError: Error, Equatable, Sendable {
    case invalidURL
    case unauthorized
    case insufficientScope
    case server(status: Int, code: String, message: String, retryAfter: Int?)
    case keychainFailure
    case invalidResponse
    case validation(String)
}

private let deskFlowDefaultBaseURL = URL(string: "https://df.api.thetechdude.io.vn")!
private let deskFlowClientVersion = "4.0.18"

@MainActor
public final class DeskFlowAPIClient: ObservableObject {
    public static let defaultBaseURL = deskFlowDefaultBaseURL

    private let session: URLSession
    private let tokenStore: TokenStore
    private let metadataStore: SessionMetadataStore
    private let jsonEncoder = JSONEncoder()
    private let jsonDecoder = JSONDecoder()

    public let baseURL: URL
    public private(set) var deviceId: String?
    @Published public private(set) var deviceName: String?
    @Published public private(set) var scopes: [String]
    @Published public private(set) var isPaired: Bool
    @Published public private(set) var focusStatus = FocusStatus()
    @Published public private(set) var systemStatus: SystemStatusResponse?
    @Published public private(set) var notes: [DeskFlowNote] = []
    @Published public private(set) var countdowns: [DeskFlowCountdown] = []
    @Published public private(set) var spotifyStatus = SpotifyStatus()
    @Published public private(set) var alarms: [DeskFlowAlarm] = []
    @Published public private(set) var timetable: TimetableResponse?
    @Published public private(set) var devices: [PairedDevice] = []
    @Published public private(set) var settings = StationSettings()

    public init(
        baseURL: URL? = nil,
        session: URLSession = .shared,
        tokenStore: TokenStore = KeychainTokenStore(),
        metadataStore: SessionMetadataStore = KeychainSessionMetadataStore()
    ) {
        self.baseURL = baseURL ?? deskFlowDefaultBaseURL
        self.session = session
        self.tokenStore = tokenStore
        self.metadataStore = metadataStore
        let metadata = metadataStore.read()
        self.deviceId = metadata?.deviceId
        self.deviceName = metadata?.deviceName
        self.scopes = metadata?.scopes ?? []
        self.isPaired = !(tokenStore.read() ?? "").isEmpty
    }

    @discardableResult
    public func pair(code: String, deviceName: String) async throws -> PairResponse {
        let cleanCode = code.trimmingCharacters(in: .whitespacesAndNewlines).uppercased()
        guard cleanCode.count == 8, cleanCode.unicodeScalars.allSatisfy({ CharacterSet.alphanumerics.contains($0) }) else {
            throw DeskFlowAPIError.validation("Pairing code must be exactly 8 alphanumeric characters.")
        }
        let cleanName = deviceName.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanName.isEmpty else {
            throw DeskFlowAPIError.validation("Device name cannot be empty.")
        }
        let response: PairResponse = try await send(
            path: "/api/focus/pair",
            method: "POST",
            body: PairBody(pairingCode: cleanCode, code: cleanCode, deviceName: cleanName, platform: "ios", clientVersion: deskFlowClientVersion),
            authenticated: false
        )
        guard let token = response.deviceToken, !token.isEmpty,
              let id = response.deviceId, !id.isEmpty else {
            throw DeskFlowAPIError.invalidResponse
        }
        do {
            try tokenStore.save(token)
        } catch {
            throw DeskFlowAPIError.keychainFailure
        }
        let metadata = SessionMetadata(deviceId: id, deviceName: response.deviceName ?? cleanName, scopes: response.scopes ?? [], expiresAt: response.expiresAt, pairedAt: response.pairedAt)
        metadataStore.save(metadata)
        deviceId = id
        self.deviceName = metadata.deviceName
        scopes = metadata.scopes
        isPaired = true
        return response
    }

    public func unpair() async throws {
        if tokenStore.read() != nil {
            try await sendEmpty(path: "/api/focus/unpair", method: "POST")
        }
        clearSession()
    }

    public func fetchFocusStatus() async throws -> FocusStatus {
        let status: FocusStatus = try await send(path: "/api/focus/status")
        focusStatus = status
        return status
    }

    public func fetchSystemStatus() async throws -> SystemStatusResponse {
        let status: SystemStatusResponse = try await send(path: "/api/app/control/status")
        systemStatus = status
        return status
    }

    public func startFocus(durationMinutes: Int, reason: String) async throws -> FocusStatus {
        guard (1...300).contains(durationMinutes) else {
            throw DeskFlowAPIError.validation("Focus duration must be between 1 and 300 minutes.")
        }
        let status: FocusStatus = try await send(
            path: "/api/focus/enable",
            method: "POST",
            body: FocusStartBody(durationMinutes: durationMinutes, breakMinutes: 5, sessionType: "focus", reason: reason),
            authenticated: true
        )
        focusStatus = status
        return status
    }

    public func requestChallenge(forceNew: Bool = true) async throws -> FocusChallenge {
        try await send(
            path: "/api/focus/challenge",
            method: "POST",
            body: ChallengeBody(language: "en", forceNew: forceNew)
        )
    }

    public func verifyChallenge(challengeId: String, answer: Int) async throws -> VerifyChallengeResponse {
        let result: VerifyChallengeResponse = try await send(
            path: "/api/focus/verify",
            method: "POST",
            body: VerifyBody(challengeId: challengeId, answer: answer, language: "en")
        )
        if result.correct {
            focusStatus = FocusStatus(enabled: false, focusActive: false, remainingSeconds: 0)
        }
        return result
    }

    public func fetchNotes() async throws -> [DeskFlowNote] {
        let envelope: NotesEnvelope = try await send(path: "/api/app/control/notes")
        notes = envelope.allNotes
        return notes
    }

    public func createNote(text: String, color: String = "#FDE047") async throws -> [DeskFlowNote] {
        let cleanText = text.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanText.isEmpty else { throw DeskFlowAPIError.validation("Note content cannot be empty.") }
        let envelope: NotesEnvelope = try await send(
            path: "/api/app/control/notes",
            method: "POST",
            body: NoteBody(text: cleanText, content: cleanText, color: color)
        )
        notes = envelope.allNotes
        return notes
    }

    public func deleteNote(id: String) async throws -> [DeskFlowNote] {
        let cleanId = id.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanId.isEmpty else { throw DeskFlowAPIError.validation("Note ID cannot be empty.") }
        let envelope: NotesEnvelope = try await send(path: "/api/app/control/notes/\(encode(cleanId))", method: "DELETE")
        notes = envelope.allNotes
        return notes
    }

    public func fetchCountdowns() async throws -> [DeskFlowCountdown] {
        let envelope: CountdownsEnvelope = try await send(path: "/api/app/control/countdowns")
        countdowns = envelope.allCountdowns
        return countdowns
    }

    public func createCountdown(name: String, targetDate: String) async throws -> [DeskFlowCountdown] {
        let cleanName = name.trimmingCharacters(in: .whitespacesAndNewlines)
        let cleanDate = targetDate.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanName.isEmpty, !cleanDate.isEmpty else {
            throw DeskFlowAPIError.validation("Countdown name and target date are required.")
        }
        let envelope: CountdownsEnvelope = try await send(
            path: "/api/app/control/countdowns",
            method: "POST",
            body: CountdownBody(name: cleanName, title: cleanName, targetDate: cleanDate)
        )
        countdowns = envelope.allCountdowns
        return countdowns
    }

    public func deleteCountdown(id: String) async throws -> [DeskFlowCountdown] {
        let cleanId = id.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanId.isEmpty else { throw DeskFlowAPIError.validation("Countdown ID cannot be empty.") }
        let envelope: CountdownsEnvelope = try await send(path: "/api/app/control/countdowns/\(encode(cleanId))", method: "DELETE")
        countdowns = envelope.allCountdowns
        return countdowns
    }

    // MARK: - Spotify Remote Control

    public func fetchSpotifyStatus() async throws -> SpotifyStatus {
        let status: SpotifyStatus = try await send(path: "/api/app/spotify/status")
        spotifyStatus = status
        return status
    }

    public func spotifyPlayback(command: String, deviceId: String? = nil) async throws {
        let cleanCmd = command.trimmingCharacters(in: .whitespacesAndNewlines).lowercased()
        guard ["play", "pause", "toggle", "next", "previous"].contains(cleanCmd) else {
            throw DeskFlowAPIError.validation("Unsupported Spotify playback command.")
        }
        try await sendBodyIgnoringResponse(
            path: "/api/app/spotify/playback",
            method: "POST",
            body: SpotifyPlaybackBody(command: cleanCmd, deviceId: deviceId)
        )
    }

    public func setSpotifyVolume(_ volume: Int) async throws {
        let clamped = max(0, min(volume, 100))
        try await sendBodyIgnoringResponse(
            path: "/api/app/spotify/volume",
            method: "POST",
            body: SpotifyVolumeBody(volume: clamped)
        )
    }

    // MARK: - Station Display, LED, Clock, Morse & Alarms

    public func switchDisplayView(_ view: String) async throws {
        let cleanView = view.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanView.isEmpty else { throw DeskFlowAPIError.validation("Display view cannot be empty.") }
        do {
            try await sendBodyIgnoringResponse(path: "/api/app/control/display/view", method: "POST", body: ViewBody(view: cleanView))
        } catch let DeskFlowAPIError.server(status, _, _, _) where status == 404 || status == 405 {
            try await sendBodyIgnoringResponse(path: "/api/app/control/display/switch-view", method: "POST", body: ViewBody(view: cleanView))
        }
    }

    public func setClockStyle(_ style: String) async throws {
        let cleanStyle = style.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanStyle.isEmpty else { throw DeskFlowAPIError.validation("Clock style cannot be empty.") }
        try await sendBodyIgnoringResponse(path: "/api/app/control/clock-style", method: "POST", body: ClockStyleBody(style: cleanStyle))
    }

    public func setLampPower(on: Bool) async throws {
        try await sendBodyIgnoringResponse(path: "/api/app/control/led", method: "POST", body: LedActionBody(action: on ? "on" : "off"))
    }

    public func setLampColor(_ hex: String) async throws {
        try await sendBodyIgnoringResponse(path: "/api/app/control/lamp/color", method: "POST", body: LampColorBody(color: hex))
    }

    public func setLampBrightness(_ percent: Int) async throws {
        let clamped = max(0, min(percent, 100))
        try await sendBodyIgnoringResponse(path: "/api/app/control/lamp/dim", method: "POST", body: LampDimBody(led: clamped))
    }

    private func validateAudioDispatchResponse(_ data: Data) throws {
        guard !data.isEmpty,
              let parsed = try? JSONDecoder().decode(DeskFlowAudioDispatchResponse.self, from: data) else {
            return
        }
        if parsed.playbackState == "failed" || parsed.ackOk == false || parsed.stationOnline == false {
            let reason = parsed.error ?? parsed.ackDetail ?? (parsed.stationOnline == false ? "station_offline" : "playback_failed")
            throw DeskFlowAPIError.server(status: 200, code: reason, message: reason, retryAfter: nil)
        }
    }

    private func sendAudioCommand<B: Encodable>(path: String, body: B) async throws {
        let request = try makeRequest(path: path, method: "POST", body: body, authenticated: true)
        let data = try await perform(request)
        try validateAudioDispatchResponse(data)
    }

    private func sendAudioEmpty(path: String) async throws {
        let request = try makeRequest(path: path, method: "POST", body: Optional<String>.none, authenticated: true)
        let data = try await perform(request)
        try validateAudioDispatchResponse(data)
    }

    public func fetchAudioStatus() async throws -> DeskFlowAudioStatusResponse {
        try await send(path: "/api/app/control/audio/status")
    }

    public func sendMorse(pattern: String, unitMs: Int = 80, freq: Int = 1000) async throws {
        let clean = pattern.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !clean.isEmpty else { throw DeskFlowAPIError.validation("Morse pattern cannot be empty.") }
        try await sendAudioCommand(
            path: "/api/app/control/morse/play",
            body: MorsePlayBody(pattern: clean, unitMs: max(30, min(unitMs, 400)), freq: max(400, min(freq, 5000)))
        )
    }

    public func stopMorse() async throws {
        try await sendAudioEmpty(path: "/api/app/control/morse/stop")
    }

    public func triggerBuzz(durationMs: Int = 250) async throws {
        let clamped = max(50, min(durationMs, 5000))
        try await sendAudioCommand(
            path: "/api/app/control/alarm/buzz",
            body: ["duration": clamped]
        )
    }

    public func triggerTestAlarm() async throws {
        try await sendAudioEmpty(path: "/api/app/control/alarm/test")
    }

    public func fetchMelodyPresets() async throws -> [DeskFlowMelodyPreset] {
        let resp: MelodyPresetsResponse = try await send(path: "/api/app/control/melody/presets")
        return resp.presets ?? []
    }

    public func playMelodyPreset(id: String) async throws {
        let clean = id.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !clean.isEmpty else { throw DeskFlowAPIError.validation("Melody preset ID is required.") }
        try await sendAudioCommand(
            path: "/api/app/control/melody/play",
            body: ["preset_id": clean]
        )
    }

    public func stopMelody() async throws {
        try await sendAudioEmpty(path: "/api/app/control/melody/stop")
    }

    public func fetchAlarms() async throws -> [DeskFlowAlarm] {
        let envelope: AlarmsEnvelope = try await send(path: "/api/app/control/alarms")
        alarms = envelope.allAlarms
        return alarms
    }

    public func createAlarm(time: String, label: String, mathChallenge: Bool = false) async throws -> [DeskFlowAlarm] {
        let cleanTime = time.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !cleanTime.isEmpty else { throw DeskFlowAPIError.validation("Alarm time is required (HH:MM).") }
        let envelope: AlarmsEnvelope = try await send(
            path: "/api/app/control/alarms",
            method: "POST",
            body: AlarmCreateBody(time: cleanTime, label: label.trimmingCharacters(in: .whitespacesAndNewlines), mathChallenge: mathChallenge, enabled: true)
        )
        alarms = envelope.allAlarms
        return alarms
    }

    public func toggleAlarm(id: String) async throws -> [DeskFlowAlarm] {
        let envelope: AlarmsEnvelope = try await send(path: "/api/app/control/alarms/\(encode(id))/toggle", method: "POST")
        alarms = envelope.allAlarms
        return alarms
    }

    public func deleteAlarm(id: String) async throws -> [DeskFlowAlarm] {
        let envelope: AlarmsEnvelope = try await send(path: "/api/app/control/alarms/\(encode(id))", method: "DELETE")
        alarms = envelope.allAlarms
        return alarms
    }

    public func emergencyStopAlarm() async throws {
        try await sendEmpty(path: "/api/app/control/alarm/emergency-stop", method: "POST")
    }

    public func fetchTimetableToday() async throws -> TimetableResponse {
        let tt: TimetableResponse = try await send(path: "/api/app/control/timetable/today")
        timetable = tt
        return tt
    }

    public func fetchDevices() async throws -> [PairedDevice] {
        let envelope: DevicesEnvelope = try await send(path: "/api/focus/devices")
        devices = envelope.allDevices
        return devices
    }

    public func fetchSettings() async throws -> StationSettings {
        let envelope: SettingsEnvelope = try await send(path: "/api/app/control/settings")
        settings = envelope.resolved
        return settings
    }

    public func updateSettings(_ updated: StationSettings) async throws {
        try await sendBodyIgnoringResponse(path: "/api/app/control/settings", method: "POST", body: updated)
        settings = updated
    }

    private func sendBodyIgnoringResponse<B: Encodable>(path: String, method: String, body: B) async throws {
        let request = try makeRequest(path: path, method: method, body: body, authenticated: true)
        _ = try await perform(request)
    }

    private func sendEmpty(path: String, method: String) async throws {
        let request = try makeRequest(path: path, method: method, body: Optional<String>.none, authenticated: true)
        _ = try await perform(request)
    }

    private func send<T: Decodable>(path: String, method: String = "GET", authenticated: Bool = true) async throws -> T {
        let request = try makeRequest(path: path, method: method, body: Optional<String>.none, authenticated: authenticated)
        let data = try await perform(request)
        return try decode(data)
    }

    private func send<T: Decodable, B: Encodable>(path: String, method: String = "GET", body: B, authenticated: Bool = true) async throws -> T {
        let request = try makeRequest(path: path, method: method, body: body, authenticated: authenticated)
        let data = try await perform(request)
        return try decode(data)
    }

    // MARK: - Optional Donations (Server-Authoritative)

    public func resolveAPIURL(_ pathOrURL: String) -> URL? {
        if pathOrURL.hasPrefix("http://") || pathOrURL.hasPrefix("https://") {
            return URL(string: pathOrURL)
        }
        let clean = pathOrURL.hasPrefix("/") ? pathOrURL : "/\(pathOrURL)"
        let base = baseURL.absoluteString.trimmingCharacters(in: CharacterSet(charactersIn: "/"))
        return URL(string: base + clean)
    }

    public func createDonation(
        amountVnd: Int? = nil,
        donorName: String? = nil,
        message: String? = nil,
        anonymous: Bool = false,
        clientId: String? = nil,
        platform: String = "ios",
        reuseActive: Bool = true,
        refresh: Bool = false,
        sessionToken: String? = nil
    ) async throws -> DonationResponse {
        let trimmedName = donorName?.trimmingCharacters(in: .whitespacesAndNewlines)
        let trimmedMessage = message?.trimmingCharacters(in: .whitespacesAndNewlines)
        let body = DonationCreateBody(
            amountVnd: amountVnd,
            donorName: (anonymous || trimmedName?.isEmpty == true) ? nil : trimmedName,
            message: trimmedMessage?.isEmpty == true ? nil : trimmedMessage,
            anonymous: anonymous,
            clientId: clientId,
            platform: platform,
            reuseActive: reuseActive,
            refresh: refresh,
            sessionToken: sessionToken
        )
        let request = try makeRequest(path: "/api/donations", method: "POST", body: body, authenticated: false)
        let data = try await perform(request)
        return try decode(data)
    }

    public func getDonation(id: String) async throws -> DonationResponse {
        let request = try makeRequest(path: "/api/donations/\(encode(id))", method: "GET", body: Optional<String>.none, authenticated: false)
        let data = try await perform(request)
        return try decode(data)
    }

    public func getDonationConfirmations(
        sessionToken: String,
        afterConfirmationId: String? = nil
    ) async throws -> DonationConfirmationsResponse {
        var path = "/api/donations/confirmations"
        if let after = afterConfirmationId, !after.isEmpty {
            path += "?after_confirmation_id=\(encode(after))"
        }
        var request = try makeRequest(path: path, method: "GET", body: Optional<String>.none, authenticated: false)
        request.setValue(sessionToken, forHTTPHeaderField: "X-Donation-Session-Token")
        let data = try await perform(request)
        return try decode(data)
    }

    public func downloadDonationQR(pathOrURL: String) async throws -> Data {
        guard let url = resolveAPIURL(pathOrURL) else {
            throw DeskFlowAPIError.invalidResponse
        }
        var request = URLRequest(url: url)
        request.httpMethod = "GET"
        request.timeoutInterval = 15
        let (data, response) = try await session.data(for: request)
        guard let http = response as? HTTPURLResponse, (200...299).contains(http.statusCode), !data.isEmpty else {
            throw DeskFlowAPIError.invalidResponse
        }
        return data
    }

    public func getDonationHistory(ids: [String]) async throws -> [DonationRecord] {
        let request = try makeRequest(path: "/api/donations/history", method: "POST", body: DonationHistoryBody(donationIds: ids), authenticated: false)
        let data = try await perform(request)
        let resp: DonationHistoryResponse = try decode(data)
        return resp.donations
    }

    public func getDonationStatistics() async throws -> DonationStatistics {
        let request = try makeRequest(path: "/api/donations/statistics", method: "GET", body: Optional<String>.none, authenticated: false)
        let data = try await perform(request)
        let resp: DonationStatisticsResponse = try decode(data)
        return resp.statistics
    }

    public func getOtaStatus() async throws -> OtaStatus {
        let request = try makeRequest(path: "/api/app/control/ota/status", method: "GET", body: Optional<String>.none, authenticated: true)
        let data = try await perform(request)
        let resp: OtaStatusResponse = try decode(data)
        guard let status = resp.data else { throw DeskFlowAPIError.invalidResponse }
        return status
    }

    public func checkOtaUpdate(autoPull: Bool = true, autoFlash: Bool = false, force: Bool = false, variant: String? = nil) async throws -> OtaCheckUpdateResponse {
        let body = OtaCheckUpdateRequest(autoPull: autoPull, autoFlash: autoFlash, force: force, variant: variant)
        let request = try makeRequest(path: "/api/app/control/ota/check-update", method: "POST", body: body, authenticated: true)
        let data = try await perform(request)
        return try decode(data)
    }

    public func flashOta(variant: String? = nil) async throws -> OtaFlashResponse {
        let request = try makeRequest(path: "/api/app/control/ota/flash", method: "POST", body: OtaFlashRequest(variant: variant), authenticated: true)
        let data = try await perform(request)
        return try decode(data)
    }

    private func decode<T: Decodable>(_ data: Data) throws -> T {
        do { return try jsonDecoder.decode(T.self, from: data) }
        catch { throw DeskFlowAPIError.invalidResponse }
    }

    private func clearSession() {
        tokenStore.remove()
        metadataStore.remove()
        deviceId = nil
        deviceName = nil
        scopes = []
        isPaired = false
        focusStatus = FocusStatus()
        systemStatus = nil
        notes = []
        countdowns = []
        spotifyStatus = SpotifyStatus()
        alarms = []
        timetable = nil
        devices = []
        settings = StationSettings()
    }

    private func parseError(status: Int, data: Data) -> DeskFlowAPIError {
        let fallback = "DeskFlow request failed (HTTP \(status))."
        guard let object = try? JSONSerialization.jsonObject(with: data) as? [String: Any] else {
            return .server(status: status, code: "http_\(status)", message: fallback, retryAfter: nil)
        }
        var code = "http_\(status)"
        var message: String?
        var retryAfter: Int?
        if let error = object["error"] as? [String: Any] {
            code = error["code"] as? String ?? code
            message = error["message"] as? String
            retryAfter = error["retry_after"] as? Int
        } else if let error = object["error"] as? String {
            code = error
        }
        message = message ?? object["message"] as? String ?? object["detail"] as? String
        let knownMessages: [String: String] = [
            "pair_code_invalid": "The pairing code is invalid, expired, or already used.",
            "invalid_request": "The pairing request was rejected. Check the code and try again.",
            "rate_limited": "Too many pairing attempts. Try again later.",
            "cooldown": "Pairing is temporarily locked. Try again later.",
            "token_invalid": "The device session expired. Pair this device again."
        ]
        return .server(status: status, code: code, message: message ?? knownMessages[code] ?? fallback, retryAfter: retryAfter)
    }

    private func makeRequest<B: Encodable>(path: String, method: String, body: B?, authenticated: Bool) throws -> URLRequest {
        let relativePath = path.hasPrefix("/") ? String(path.dropFirst()) : path
        guard let url = URL(string: relativePath, relativeTo: baseURL)?.absoluteURL else {
            throw DeskFlowAPIError.invalidURL
        }
        var request = URLRequest(url: url, timeoutInterval: 15)
        request.httpMethod = method
        request.setValue("application/json", forHTTPHeaderField: "Accept")
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")
        request.setValue("DeskFlow-iOS-SwiftUI/4.0.18", forHTTPHeaderField: "User-Agent")
        if authenticated, let token = tokenStore.read(), !token.isEmpty {
            request.setValue("Bearer \(token)", forHTTPHeaderField: "Authorization")
        }
        if let body { request.httpBody = try jsonEncoder.encode(body) }
        return request
    }

    private func perform(_ request: URLRequest) async throws -> Data {
        let (data, response) = try await session.data(for: request)
        guard let http = response as? HTTPURLResponse else { throw DeskFlowAPIError.invalidResponse }
        guard (200..<300).contains(http.statusCode) else {
            if http.statusCode == 401 {
                clearSession()
                throw DeskFlowAPIError.unauthorized
            }
            let parsed = parseError(status: http.statusCode, data: data)
            if http.statusCode == 403, case .server(_, let code, _, _) = parsed, code == "insufficient_scope" {
                throw DeskFlowAPIError.insufficientScope
            }
            throw parsed
        }
        return data
    }

    private func encode(_ value: String) -> String {
        value.addingPercentEncoding(withAllowedCharacters: .urlPathAllowed) ?? value
    }
}

private struct PairBody: Encodable {
    let pairingCode: String
    let code: String
    let deviceName: String
    let platform: String
    let clientVersion: String
    enum CodingKeys: String, CodingKey {
        case pairingCode = "pairing_code"
        case code
        case deviceName = "device_name"
        case platform
        case clientVersion = "client_version"
    }
}

private struct FocusStartBody: Encodable {
    let durationMinutes: Int
    let breakMinutes: Int
    let sessionType: String
    let reason: String
    enum CodingKeys: String, CodingKey { case durationMinutes = "duration_minutes", breakMinutes = "break_minutes", sessionType = "session_type", reason }
}

private struct ChallengeBody: Encodable {
    let language: String
    let forceNew: Bool
    enum CodingKeys: String, CodingKey { case language, forceNew = "force_new" }
}

private struct VerifyBody: Encodable {
    let challengeId: String
    let answer: Int
    let language: String
    enum CodingKeys: String, CodingKey { case challengeId = "challenge_id", answer, language }
}

private struct NoteBody: Encodable { let text: String; let content: String; let color: String }
private struct CountdownBody: Encodable {
    let name: String
    let title: String
    let targetDate: String
    enum CodingKeys: String, CodingKey { case name, title, targetDate = "target_date" }
}
private struct SpotifyPlaybackBody: Encodable {
    let command: String
    let deviceId: String?
    enum CodingKeys: String, CodingKey { case command; case deviceId = "device_id" }
}
private struct SpotifyVolumeBody: Encodable { let volume: Int }
private struct ViewBody: Encodable { let view: String }
private struct ClockStyleBody: Encodable { let style: String }
private struct LedActionBody: Encodable { let action: String }
private struct LampColorBody: Encodable { let color: String }
private struct LampDimBody: Encodable { let led: Int }
private struct MorsePlayBody: Encodable {
    let pattern: String
    let unitMs: Int
    let freq: Int
    enum CodingKeys: String, CodingKey { case pattern; case unitMs = "unit_ms"; case freq }
}
private struct AlarmCreateBody: Encodable {
    let time: String
    let label: String
    let mathChallenge: Bool
    let enabled: Bool
    enum CodingKeys: String, CodingKey { case time, label, enabled; case mathChallenge = "math_challenge" }
}
private struct DonationCreateBody: Encodable {
    let amountVnd: Int?
    let donorName: String?
    let message: String?
    let anonymous: Bool
    let clientId: String?
    let platform: String?
    let reuseActive: Bool
    let refresh: Bool
    let sessionToken: String?
    enum CodingKeys: String, CodingKey {
        case amountVnd = "amount_vnd"
        case donorName = "donor_name"
        case message, anonymous, platform, refresh
        case clientId = "client_id"
        case reuseActive = "reuse_active"
        case sessionToken = "session_token"
    }
}
private struct DonationHistoryBody: Encodable {
    let donationIds: [String]
    enum CodingKeys: String, CodingKey { case donationIds = "donation_ids" }
}
