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
            XCTAssertEqual(object["client_version"], "4.0.17")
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

    @MainActor
    func testOptionalDonationFlowEndpoints() async throws {
        PairingURLProtocol.handler = { request in
            let path = request.url?.path ?? ""
            // Donations must remain optional and work without requiring a paired Authorization header
            XCTAssertNil(request.value(forHTTPHeaderField: "Authorization"))
            switch (request.httpMethod ?? "", path) {
            case ("POST", "/api/donations"):
                return (201, Data("""
                {
                  "success": true,
                  "donation": {
                    "id": "don_ios_1",
                    "payment_code": "DFD1234ABCD",
                    "amount_vnd": null,
                    "anonymous": false,
                    "status": "pending",
                    "created_at": 1700000000,
                    "expires_at": 1700086400
                  },
                  "payment": {
                    "bank": "MB",
                    "account": "0000000000",
                    "account_holder": "DESKFLOW",
                    "amount_vnd": null,
                    "memo": "DFD1234ABCD",
                    "qr_image_url": "https://df.api.thetechdude.io.vn/api/donations/don_ios_1/payment-qr"
                  }
                }
                """.utf8))
            case ("GET", "/api/donations/don_ios_1"):
                return (200, Data("""
                {
                  "success": true,
                  "donation": {
                    "id": "don_ios_1",
                    "payment_code": "DFD1234ABCD",
                    "amount_vnd": 50000,
                    "anonymous": false,
                    "status": "completed",
                    "created_at": 1700000000,
                    "expires_at": 1700086400,
                    "completed_at": 1700000120
                  },
                  "payment": null
                }
                """.utf8))
            case ("POST", "/api/donations/history"):
                return (200, Data("""
                {
                  "success": true,
                  "donations": [
                    {
                      "id": "don_ios_1",
                      "payment_code": "DFD1234ABCD",
                      "amount_vnd": 50000,
                      "anonymous": false,
                      "status": "completed",
                      "created_at": 1700000000,
                      "expires_at": 1700086400
                    }
                  ]
                }
                """.utf8))
            case ("GET", "/api/donations/statistics"):
                return (200, Data("""
                {
                  "success": true,
                  "statistics": { "completed_count": 3, "completed_amount_vnd": 150000 }
                }
                """.utf8))
            case ("GET", "/api/donations/confirmations"):
                XCTAssertEqual(request.value(forHTTPHeaderField: "X-Donation-Session-Token"), "tok_ios_secret")
                return (200, Data("""
                {
                  "success": true,
                  "confirmations": [
                    {
                      "id": "cnf_ios_1",
                      "donation_id": "don_ios_1",
                      "payment_code": "DFD7K9M2X4P",
                      "amount_vnd": 20000,
                      "confirmed_at": 1700000010,
                      "seq": 1
                    }
                  ],
                  "statistics": { "completed_count": 3, "completed_amount_vnd": 150000 }
                }
                """.utf8))
            case ("GET", "/api/donations/don_ios_1/payment-qr"):
                return (200, Data([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]))
            default:
                XCTFail("Unexpected donation route: \(request.httpMethod ?? "") \(path)")
                return (404, Data())
            }
        }

        defer { PairingURLProtocol.handler = nil }
        let client = DeskFlowAPIClient(
            baseURL: URL(string: "https://df.api.thetechdude.io.vn")!,
            session: makeTestSession(PairingURLProtocol.self),
            tokenStore: InMemoryTokenStore(),
            metadataStore: InMemorySessionMetadataStore()
        )

        let created = try await client.createDonation(amountVnd: nil, donorName: "Tester", message: "Great project", anonymous: false)
        XCTAssertEqual(created.donation.id, "don_ios_1")
        XCTAssertEqual(created.donation.status, "pending")
        XCTAssertNil(created.donation.amountVnd)
        XCTAssertEqual(created.payment?.qrImageUrl, "https://df.api.thetechdude.io.vn/api/donations/don_ios_1/payment-qr")

        let fetched = try await client.getDonation(id: "don_ios_1")
        XCTAssertEqual(fetched.donation.status, "completed")
        XCTAssertEqual(fetched.donation.amountVnd, 50000)

        let history = try await client.getDonationHistory(ids: ["don_ios_1"])
        XCTAssertEqual(history.count, 1)
        XCTAssertEqual(history[0].id, "don_ios_1")

        let stats = try await client.getDonationStatistics()
        XCTAssertEqual(stats.completedCount, 3)
        XCTAssertEqual(stats.completedAmountVnd, 150000)

        let confs = try await client.getDonationConfirmations(sessionToken: "tok_ios_secret")
        XCTAssertEqual(confs.confirmations.count, 1)
        XCTAssertEqual(confs.confirmations[0].amountVnd, 20000)

        let qrBytes = try await client.downloadDonationQR(pathOrURL: "/api/donations/don_ios_1/payment-qr")
        XCTAssertEqual(Array(qrBytes.prefix(4)), [0x89, 0x50, 0x4E, 0x47])
    }

    @MainActor
    func testAudioPlaybackAndStationOnlineDecoding() async throws {
        PairingURLProtocol.handler = { request in
            let path = request.url?.path ?? ""
            switch (request.httpMethod, path) {
            case ("GET", "/api/app/control/status"):
                return (200, Data("""
                {
                  "success": true,
                  "data": {
                    "station": {
                      "online": true,
                      "connected": true,
                      "battery_pct": 0,
                      "display_battery_pct": 100,
                      "virtual_battery": true,
                      "voltage": 0.21,
                      "wifi_rssi": -54,
                      "current_view": "main",
                      "external_speaker": true,
                      "buzzer_enabled": true,
                      "audio_muted": false,
                      "audio_source": "system_tone"
                    }
                  }
                }
                """.utf8))
            case ("GET", "/api/app/control/melody/presets"):
                return (200, Data("""
                {
                  "success": true,
                  "presets": [
                    { "id": "ode_to_joy", "title": "Ode to Joy", "artist": "Ludwig van Beethoven", "note_count": 15 }
                  ]
                }
                """.utf8))
            case ("POST", "/api/app/control/melody/play"),
                 ("POST", "/api/app/control/melody/stop"),
                 ("POST", "/api/app/control/alarm/buzz"),
                 ("POST", "/api/app/control/alarm/emergency-stop"):
                return (200, Data(#"{"success":true}"#.utf8))
            default:
                XCTFail("Unexpected audio route: \(request.httpMethod ?? "") \(path)")
                return (404, Data())
            }
        }

        defer { PairingURLProtocol.handler = nil }
        let tokenStore = InMemoryTokenStore()
        try tokenStore.save("test-token")
        let client = DeskFlowAPIClient(
            baseURL: URL(string: "https://df.api.thetechdude.io.vn")!,
            session: makeTestSession(PairingURLProtocol.self),
            tokenStore: tokenStore,
            metadataStore: InMemorySessionMetadataStore()
        )

        let status = try await client.fetchSystemStatus()
        XCTAssertEqual(status.data?.station?.online, true)
        XCTAssertEqual(status.data?.station?.displayBatteryPct, 100)
        XCTAssertEqual(status.data?.station?.externalSpeaker, true)

        let presets = try await client.fetchMelodyPresets()
        XCTAssertEqual(presets.first?.id, "ode_to_joy")

        try await client.playMelodyPreset(id: "ode_to_joy")
        try await client.stopMelody()
        try await client.triggerBuzz(durationMs: 250)
        try await client.emergencyStopAlarm()
    }

    func testSettingsTabIncludesSupportDeskFlowSection() throws {
        let appFile = URL(fileURLWithPath: #filePath)
            .deletingLastPathComponent()
            .deletingLastPathComponent()
            .deletingLastPathComponent()
            .deletingLastPathComponent()
            .appendingPathComponent("DeskFlowIOS/DeskFlowIOSApp.swift")
        let source = try String(contentsOf: appFile, encoding: .utf8)
        XCTAssertTrue(source.contains("Ủng hộ DeskFlow"))
        XCTAssertTrue(source.contains("Support DeskFlow"))
        XCTAssertTrue(source.contains("settings_donate_section"))
        XCTAssertTrue(source.contains("DonationSupportView()"))
        XCTAssertTrue(source.contains("Completely optional"))
        XCTAssertTrue(source.contains("Hoàn toàn tự nguyện"))
        XCTAssertTrue(source.contains("Tải mã QR"))
        XCTAssertTrue(source.contains("Download QR"))
        XCTAssertTrue(source.contains("UIImageWriteToSavedPhotosAlbum"))
        XCTAssertTrue(source.contains("ShareLink"))
        XCTAssertTrue(source.contains("donation_qr_cache.png"))
        XCTAssertTrue(source.contains("checkDonationConfirmations"))
        XCTAssertTrue(source.contains("postDonationConfirmed"))
        XCTAssertTrue(source.contains("CFBundleShortVersionString"))
        XCTAssertFalse(source.contains("Section(\"DeskFlow iOS v4.0.2\")"))
        XCTAssertFalse(source.contains("Create Support Request"))
        XCTAssertFalse(source.contains("Donor name (optional)"))
        XCTAssertTrue(source.contains("isLoadingSupport"))
        XCTAssertTrue(source.contains("supportError"))
        XCTAssertTrue(source.contains("isLoadingSummary"))
        XCTAssertTrue(source.contains("summaryError"))
        XCTAssertTrue(source.contains("Retry QR"))
        XCTAssertFalse(source.contains("102888932897"))
        XCTAssertFalse(source.contains("SEVQR"))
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
