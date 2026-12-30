import Foundation
import Combine

public enum DeskFlowAPIError: Error, Equatable, Sendable {
    case invalidURL
    case unauthorized
    case insufficientScope
    case http(status: Int, message: String)
    case invalidResponse
    case validation(String)
}

private let deskFlowDefaultBaseURL = URL(string: "https://df.api.thetechdude.io.vn")!

@MainActor
public final class DeskFlowAPIClient: ObservableObject {
    public static let defaultBaseURL = deskFlowDefaultBaseURL

    private let session: URLSession
    private let tokenStore: TokenStore
    private let jsonEncoder = JSONEncoder()
    private let jsonDecoder = JSONDecoder()

    public let baseURL: URL
    public private(set) var deviceId: String?
    @Published public private(set) var isPaired: Bool
    @Published public private(set) var focusStatus = FocusStatus()
    @Published public private(set) var notes: [DeskFlowNote] = []
    @Published public private(set) var countdowns: [DeskFlowCountdown] = []

    public init(
        baseURL: URL? = nil,
        session: URLSession = .shared,
        tokenStore: TokenStore = KeychainTokenStore()
    ) {
        self.baseURL = baseURL ?? deskFlowDefaultBaseURL
        self.session = session
        self.tokenStore = tokenStore
        self.isPaired = !(tokenStore.read() ?? "").isEmpty
    }

    @discardableResult
    public func pair(code: String, deviceName: String) async throws -> PairResponse {
        let cleanCode = code.trimmingCharacters(in: .whitespacesAndNewlines).uppercased()
        guard cleanCode.count >= 6, cleanCode.allSatisfy({ $0.isLetter || $0.isNumber }) else {
            throw DeskFlowAPIError.validation("Pairing code must be at least 6 alphanumeric characters.")
        }
        let response: PairResponse = try await send(
            path: "/api/focus/pair",
            method: "POST",
            body: PairBody(pairingCode: cleanCode, code: cleanCode, deviceName: deviceName, platform: "ios"),
            authenticated: false
        )
        guard let token = response.deviceToken, !token.isEmpty,
              let id = response.deviceId, !id.isEmpty else {
            throw DeskFlowAPIError.invalidResponse
        }
        try tokenStore.save(token)
        deviceId = id
        isPaired = true
        return response
    }

    public func unpair() async {
        if tokenStore.read() != nil {
            _ = try? await sendEmpty(path: "/api/focus/unpair", method: "POST")
        }
        tokenStore.remove()
        deviceId = nil
        isPaired = false
    }

    public func fetchFocusStatus() async throws -> FocusStatus {
        let status: FocusStatus = try await send(path: "/api/focus/status")
        focusStatus = status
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

    private func makeRequest<B: Encodable>(path: String, method: String, body: B?, authenticated: Bool) throws -> URLRequest {
        let relativePath = path.hasPrefix("/") ? String(path.dropFirst()) : path
        guard let url = URL(string: relativePath, relativeTo: baseURL)?.absoluteURL else {
            throw DeskFlowAPIError.invalidURL
        }
        var request = URLRequest(url: url, timeoutInterval: 15)
        request.httpMethod = method
        request.setValue("application/json", forHTTPHeaderField: "Accept")
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")
        request.setValue("DeskFlow-iOS-SwiftUI/2.4.11", forHTTPHeaderField: "User-Agent")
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
                tokenStore.remove()
                isPaired = false
                throw DeskFlowAPIError.unauthorized
            }
            if http.statusCode == 403, String(data: data, encoding: .utf8)?.contains("insufficient_scope") == true {
                throw DeskFlowAPIError.insufficientScope
            }
            let message = String(data: data, encoding: .utf8) ?? "HTTP \(http.statusCode)"
            throw DeskFlowAPIError.http(status: http.statusCode, message: message)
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
    enum CodingKeys: String, CodingKey { case pairingCode = "pairing_code", code, deviceName = "device_name", platform }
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
