import Foundation
import XCTest
@testable import DeskFlowIOSCore

final class DeskFlowIOSCoreTests: XCTestCase {
    func testModelsAcceptServerEmptyCollections() throws {
        let notes = try JSONDecoder().decode(NotesEnvelope.self, from: Data(#"{"notes":[]}"#.utf8))
        let countdowns = try JSONDecoder().decode(CountdownsEnvelope.self, from: Data(#"{"countdowns":[]}"#.utf8))
        XCTAssertEqual(notes.allNotes, [])
        XCTAssertEqual(countdowns.allCountdowns, [])
    }

    func testFocusStatusAcceptsEitherActiveField() throws {
        let enabled = try JSONDecoder().decode(FocusStatus.self, from: Data(#"{"enabled":true}"#.utf8))
        let active = try JSONDecoder().decode(FocusStatus.self, from: Data(#"{"focus_active":true}"#.utf8))
        XCTAssertTrue(enabled.isActive)
        XCTAssertTrue(active.isActive)
    }

    @MainActor
    func testPairingRejectsMalformedAndWrongLengthCodesBeforeNetwork() async {
        let client = DeskFlowAPIClient(tokenStore: InMemoryTokenStore(), metadataStore: InMemorySessionMetadataStore())
        for code in ["bad!", "ABC1234", "ABC12345X"] {
            do {
                _ = try await client.pair(code: code, deviceName: "Test")
                XCTFail("Expected validation error for \(code)")
            } catch let error as DeskFlowAPIError {
                XCTAssertEqual(error, .validation("Pairing code must be exactly 8 alphanumeric characters."))
            } catch {
                XCTFail("Unexpected error: \(error)")
            }
        }
    }

    @MainActor
    func testPairingSendsCanonicalPayloadAndPersistsSession() async throws {
        PairingURLProtocol.handler = { request in
            XCTAssertEqual(request.httpMethod, "POST")
            XCTAssertEqual(request.url?.path, "/api/focus/pair")
            XCTAssertNil(request.value(forHTTPHeaderField: "Authorization"))
            let body = try XCTUnwrap(requestBodyData(request))
            let object = try XCTUnwrap(JSONSerialization.jsonObject(with: body) as? [String: String])
            XCTAssertEqual(object["pairing_code"], "ABCD1234")
            XCTAssertEqual(object["device_name"], "Test iPhone")
            XCTAssertEqual(object["platform"], "ios")
            XCTAssertEqual(object["client_version"], "4.0.1")
            XCTAssertEqual(object["code"], "ABCD1234")
            return (200, Data(#"{"success":true,"device_token":"token-123","device_id":"device-123","device_name":"Test iPhone","scopes":["focus","control"],"expires_at":"2030-01-01T00:00:00Z","paired_at":"2026-12-31T00:00:00Z"}"#.utf8))
        }
        defer { PairingURLProtocol.handler = nil }

        let store = InMemoryTokenStore()
        let metadata = InMemorySessionMetadataStore()
        let client = DeskFlowAPIClient(
            baseURL: URL(string: "https://example.test")!,
            session: makeTestSession(PairingURLProtocol.self),
            tokenStore: store,
            metadataStore: metadata
        )
        let response = try await client.pair(code: "abcd1234", deviceName: " Test iPhone ")

        XCTAssertEqual(response.deviceId, "device-123")
        XCTAssertEqual(store.read(), "token-123")
        XCTAssertEqual(metadata.read(), SessionMetadata(deviceId: "device-123", deviceName: "Test iPhone", scopes: ["focus", "control"], expiresAt: "2030-01-01T00:00:00Z", pairedAt: "2026-12-31T00:00:00Z"))
        XCTAssertTrue(client.isPaired)
        XCTAssertEqual(client.deviceId, "device-123")
    }

    @MainActor
    func testStructuredPairingErrorIsSafeAndActionable() async {
        PairingURLProtocol.handler = { _ in
            (403, Data(#"{"error":{"code":"pair_code_invalid"}}"#.utf8))
        }
        defer { PairingURLProtocol.handler = nil }
        let client = DeskFlowAPIClient(
            baseURL: URL(string: "https://example.test")!,
            session: makeTestSession(PairingURLProtocol.self),
            tokenStore: InMemoryTokenStore(),
            metadataStore: InMemorySessionMetadataStore()
        )

        do {
            _ = try await client.pair(code: "ABCD1234", deviceName: "Test")
            XCTFail("Expected server error")
        } catch let error as DeskFlowAPIError {
            XCTAssertEqual(error, .server(status: 403, code: "pair_code_invalid", message: "The pairing code is invalid, expired, or already used.", retryAfter: nil))
        } catch {
            XCTFail("Unexpected error: \(error)")
        }
    }

    @MainActor
    func testUnauthorizedClearsTokenAndSessionMetadata() async {
        let store = InMemoryTokenStore(token: "old-token")
        let metadata = InMemorySessionMetadataStore(metadata: SessionMetadata(deviceId: "device-1", deviceName: "Phone"))
        let client = DeskFlowAPIClient(
            session: makeTestSession(UnauthorizedURLProtocol.self),
            tokenStore: store,
            metadataStore: metadata
        )

        do {
            _ = try await client.fetchNotes()
            XCTFail("Expected unauthorized error")
        } catch let error as DeskFlowAPIError {
            XCTAssertEqual(error, .unauthorized)
        } catch {
            XCTFail("Unexpected error: \(error)")
        }
        XCTAssertNil(store.read())
        XCTAssertNil(metadata.read())
        XCTAssertFalse(client.isPaired)
        XCTAssertNil(client.deviceId)
    }

    @MainActor
    func testSpotifyAndDisplayViewFallbackContracts() async throws {
        var paths: [String] = []
        PairingURLProtocol.handler = { request in
            let path = request.url?.path ?? ""
            paths.append(path)
            if path == "/api/app/spotify/status" {
                return (200, Data(#"{"is_playing":true,"track":"As It Was","artist":"Harry Styles","progress_pct":42,"volume":80}"#.utf8))
            }
            if path == "/api/app/control/display/view" {
                return (404, Data(#"{"error":"not_found"}"#.utf8))
            }
            return (200, Data(#"{"success":true}"#.utf8))
        }
        defer { PairingURLProtocol.handler = nil }

        let client = DeskFlowAPIClient(
            baseURL: URL(string: "https://example.test")!,
            session: makeTestSession(PairingURLProtocol.self),
            tokenStore: InMemoryTokenStore(token: "tok-ok"),
            metadataStore: InMemorySessionMetadataStore(metadata: SessionMetadata(deviceId: "d1"))
        )

        let sp = try await client.fetchSpotifyStatus()
        XCTAssertEqual(sp.track, "As It Was")
        XCTAssertEqual(sp.isPlaying, true)

        try await client.spotifyPlayback(command: "next")
        try await client.switchDisplayView("vinyl")
        try await client.setClockStyle("digital_neon")

        XCTAssertTrue(paths.contains("/api/app/control/display/view"))
        XCTAssertTrue(paths.contains("/api/app/control/display/switch-view"))
        XCTAssertTrue(paths.contains("/api/app/control/clock-style"))
    }

    func testStandaloneFocusSessionRunsWithoutHardware() {
        var session = StandaloneFocusSession()
        session.start(durationMinutes: 1, reason: "Exam Prep")
        XCTAssertTrue(session.isActive)
        XCTAssertEqual(session.remainingSeconds, 60)
        for _ in 0..<59 { session.tick() }
        XCTAssertTrue(session.isActive)
        XCTAssertEqual(session.remainingSeconds, 1)
        session.tick()
        XCTAssertFalse(session.isActive)
        XCTAssertEqual(session.remainingSeconds, 0)
    }
}

private func requestBodyData(_ request: URLRequest) -> Data? {
    if let body = request.httpBody { return body }
    guard let stream = request.httpBodyStream else { return nil }
    stream.open()
    defer { stream.close() }
    var data = Data()
    let bufferSize = 4096
    let buffer = UnsafeMutablePointer<UInt8>.allocate(capacity: bufferSize)
    defer { buffer.deallocate() }
    while stream.hasBytesAvailable {
        let count = stream.read(buffer, maxLength: bufferSize)
        if count <= 0 { break }
        data.append(buffer, count: count)
    }
    return data
}

private func makeTestSession(_ protocolClass: URLProtocol.Type) -> URLSession {
    let configuration = URLSessionConfiguration.ephemeral
    configuration.protocolClasses = [protocolClass]
    return URLSession(configuration: configuration)
}

private final class PairingURLProtocol: URLProtocol {
    static var handler: ((URLRequest) throws -> (Int, Data))?

    override class func canInit(with request: URLRequest) -> Bool { true }
    override class func canonicalRequest(for request: URLRequest) -> URLRequest { request }

    override func startLoading() {
        do {
            let (status, data) = try Self.handler?(request) ?? (500, Data())
            let response = HTTPURLResponse(url: request.url!, statusCode: status, httpVersion: nil, headerFields: ["Content-Type": "application/json"])!
            client?.urlProtocol(self, didReceive: response, cacheStoragePolicy: .notAllowed)
            client?.urlProtocol(self, didLoad: data)
            client?.urlProtocolDidFinishLoading(self)
        } catch {
            client?.urlProtocol(self, didFailWithError: error)
        }
    }

    override func stopLoading() {}
}

private final class UnauthorizedURLProtocol: URLProtocol {
    override class func canInit(with request: URLRequest) -> Bool { true }
    override class func canonicalRequest(for request: URLRequest) -> URLRequest { request }

    override func startLoading() {
        let response = HTTPURLResponse(url: request.url!, statusCode: 401, httpVersion: nil, headerFields: ["Content-Type": "application/json"])!
        client?.urlProtocol(self, didReceive: response, cacheStoragePolicy: .notAllowed)
        client?.urlProtocol(self, didLoad: Data(#"{"error":"unauthorized"}"#.utf8))
        client?.urlProtocolDidFinishLoading(self)
    }

    override func stopLoading() {}
}
