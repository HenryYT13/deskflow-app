import Foundation
import Security

public protocol SessionMetadataStore: Sendable {
    func read() -> SessionMetadata?
    func save(_ metadata: SessionMetadata)
    func remove()
}

public final class KeychainSessionMetadataStore: SessionMetadataStore, @unchecked Sendable {
    private let service: String
    private let account: String

    public init(service: String = "io.vn.thetechdude.deskflow", account: String = "session-metadata") {
        self.service = service
        self.account = account
    }

    public func read() -> SessionMetadata? {
        var query = baseQuery
        query[kSecReturnData as String] = true
        query[kSecMatchLimit as String] = kSecMatchLimitOne
        var item: CFTypeRef?
        guard SecItemCopyMatching(query as CFDictionary, &item) == errSecSuccess,
              let data = item as? Data else { return nil }
        return try? JSONDecoder().decode(SessionMetadata.self, from: data)
    }

    public func save(_ metadata: SessionMetadata) {
        guard let data = try? JSONEncoder().encode(metadata) else { return }
        let status = SecItemUpdate(baseQuery as CFDictionary, [kSecValueData as String: data] as CFDictionary)
        if status == errSecItemNotFound {
            var query = baseQuery
            query[kSecValueData as String] = data
            _ = SecItemAdd(query as CFDictionary, nil)
        }
    }

    public func remove() {
        SecItemDelete(baseQuery as CFDictionary)
    }

    private var baseQuery: [String: Any] {
        [
            kSecClass as String: kSecClassGenericPassword,
            kSecAttrService as String: service,
            kSecAttrAccount as String: account
        ]
    }
}

public final class InMemorySessionMetadataStore: SessionMetadataStore, @unchecked Sendable {
    private var metadata: SessionMetadata?

    public init(metadata: SessionMetadata? = nil) { self.metadata = metadata }
    public func read() -> SessionMetadata? { metadata }
    public func save(_ metadata: SessionMetadata) { self.metadata = metadata }
    public func remove() { metadata = nil }
}
