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
private let deskFlowClientVersion = "4.0.1"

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
        request.setValue("DeskFlow-iOS-SwiftUI/4.0.1", forHTTPHeaderField: "User-Agent")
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
