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
    func testPairingRejectsMalformedCodeBeforeNetwork() async {
        let client = DeskFlowAPIClient(tokenStore: InMemoryTokenStore())
        do {
            _ = try await client.pair(code: "bad!", deviceName: "Test")
            XCTFail("Expected validation error")
        } catch let error as DeskFlowAPIError {
            XCTAssertEqual(error, .validation("Pairing code must be at least 6 alphanumeric characters."))
        } catch {
            XCTFail("Unexpected error: \(error)")
        }
    }

    @MainActor
    func testUnauthorizedClearsToken() async {
        let store = InMemoryTokenStore(token: "old-token")
        let configuration = URLSessionConfiguration.ephemeral
        configuration.protocolClasses = [UnauthorizedURLProtocol.self]
        let session = URLSession(configuration: configuration)
        let client = DeskFlowAPIClient(session: session, tokenStore: store)

        do {
            _ = try await client.fetchNotes()
            XCTFail("Expected unauthorized error")
        } catch let error as DeskFlowAPIError {
            XCTAssertEqual(error, .unauthorized)
        } catch {
            XCTFail("Unexpected error: \(error)")
        }
        XCTAssertNil(store.read())
        XCTAssertFalse(client.isPaired)
    }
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
