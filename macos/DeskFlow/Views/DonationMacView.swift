import SwiftUI
import AppKit
import UniformTypeIdentifiers
import UserNotifications

public enum MacDonationSessionStore {
    private static let clientIdKey = "deskflow.mac.donation.clientId"
    private static let sessionTokenKey = "deskflow.mac.donation.sessionToken"
    private static let cachedSessionKey = "deskflow.mac.donation.cachedSession"
    private static let notifiedIdsKey = "deskflow.mac.donation.notifiedIds"
    private static let lastConfirmationKey = "deskflow.mac.donation.lastConfirmationId"

    public static var isRunningInsideAppBundle: Bool {
        Bundle.main.bundleURL.pathExtension == "app"
    }

    public static var sessionToken: String? {
        UserDefaults.standard.string(forKey: sessionTokenKey)
    }

    public static var lastConfirmationId: String? {
        UserDefaults.standard.string(forKey: lastConfirmationKey)
    }

    public static func getOrCreateClientId() -> String {
        if let existing = UserDefaults.standard.string(forKey: clientIdKey), !existing.isEmpty {
            return existing
        }
        let created = "macos_" + UUID().uuidString.replacingOccurrences(of: "-", with: "").prefix(20)
        UserDefaults.standard.set(String(created), forKey: clientIdKey)
        return String(created)
    }

    public static func saveSession(_ response: DonationResponseDto) {
        if let token = response.sessionToken, !token.isEmpty {
            UserDefaults.standard.set(token, forKey: sessionTokenKey)
        }
        if let encoded = try? JSONEncoder().encode(response) {
            UserDefaults.standard.set(encoded, forKey: cachedSessionKey)
        }
    }

    public static func loadCachedSession() -> DonationResponseDto? {
        guard let data = UserDefaults.standard.data(forKey: cachedSessionKey) else { return nil }
        return try? JSONDecoder().decode(DonationResponseDto.self, from: data)
    }

    private static var qrCacheURL: URL? {
        guard let appSupport = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask).first else {
            return nil
        }
        let dir = appSupport.appendingPathComponent("DeskFlow", isDirectory: true)
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        return dir.appendingPathComponent("donation_qr_cache.png")
    }

    public static func saveQrPngData(_ data: Data) {
        guard let url = qrCacheURL else { return }
        try? data.write(to: url, options: .atomic)
    }

    public static func loadCachedQrPngData() -> Data? {
        guard let url = qrCacheURL else { return nil }
        return try? Data(contentsOf: url)
    }

    public static func hasNotified(_ confirmationId: String) -> Bool {
        let ids = UserDefaults.standard.stringArray(forKey: notifiedIdsKey) ?? []
        return ids.contains(confirmationId)
    }

    public static func markNotified(_ confirmationId: String) {
        let prev = (UserDefaults.standard.stringArray(forKey: notifiedIdsKey) ?? []).filter { $0 != confirmationId }
        UserDefaults.standard.set(Array(([confirmationId] + prev).prefix(100)), forKey: notifiedIdsKey)
        UserDefaults.standard.set(confirmationId, forKey: lastConfirmationKey)
    }

    public static func formatVndGrouped(_ value: Int) -> String {
        let f = NumberFormatter()
        f.numberStyle = .decimal
        f.locale = Locale(identifier: "vi_VN")
        f.maximumFractionDigits = 0
        return f.string(from: NSNumber(value: max(0, value))) ?? "\(value)"
    }

    public static func requestNotificationPermissionIfBundled() {
        guard isRunningInsideAppBundle else { return }
        UNUserNotificationCenter.current().requestAuthorization(options: [.alert, .sound, .badge]) { _, _ in }
    }

    public static func postNativeNotification(confirmationId: String, title: String, body: String) async {
        guard isRunningInsideAppBundle else { return }
        let center = UNUserNotificationCenter.current()
        let settings = await center.notificationSettings()
        guard settings.authorizationStatus == .authorized || settings.authorizationStatus == .provisional else { return }
        let content = UNMutableNotificationContent()
        content.title = title
        content.body = body
        content.sound = .default
        let req = UNNotificationRequest(
            identifier: "io.vn.thetechdude.deskflow.mac.donation.\(confirmationId)",
            content: content,
            trigger: nil
        )
        try? await center.add(req)
    }
}

public struct DonationMacView: View {
    @ObservedObject var client: DeskFlowApiClient
    @State private var received: Int?
    @State private var donation: DonationResponseDto? = MacDonationSessionStore.loadCachedSession()
    @State private var qrPngData: Data? = MacDonationSessionStore.loadCachedQrPngData()
    @State private var offlineCached = false
    @State private var stats: DonationStatisticsDto?
    @State private var isLoadingStats = true
    @State private var statsError = ""
    @State private var qrLoadFailed = false
    @State private var copiedFeedback = false
    @State private var saveFeedback = ""
    @State private var error = ""
    @State private var busy = false

    public init(client: DeskFlowApiClient) {
        self.client = client
    }

    private func formatVnd(_ value: Int) -> String {
        "\(MacDonationSessionStore.formatVndGrouped(value)) ₫"
    }

    private func loadStatistics(silent: Bool = false) async {
        let isVi = client.appLanguage != "en"
        if !silent {
            isLoadingStats = true
            statsError = ""
        }
        if let fetched = await client.getDonationStatistics() {
            stats = fetched
            statsError = ""
        } else if !silent {
            statsError = isVi
                ? "Không thể tải thống kê ủng hộ từ máy chủ."
                : "Unable to load support summary from backend."
        }
        if !silent { isLoadingStats = false }
    }

    private func fetchQrBytes(for response: DonationResponseDto) async {
        guard let payment = response.payment else { return }
        qrLoadFailed = false
        if let data = await client.downloadDonationQrBytes(pathOrUrl: payment.qrImageUrl) {
            qrPngData = data
            MacDonationSessionStore.saveQrPngData(data)
            qrLoadFailed = false
        } else if qrPngData == nil {
            qrLoadFailed = true
        }
    }

    private func ensureSession(refresh: Bool = false) async {
        guard !busy else { return }
        let isVi = client.appLanguage != "en"
        busy = true
        error = ""
        if let res = await client.createDonation(
            clientId: MacDonationSessionStore.getOrCreateClientId(),
            reuseActive: !refresh,
            refresh: refresh,
            sessionToken: MacDonationSessionStore.sessionToken
        ) {
            donation = res
            offlineCached = false
            await fetchQrBytes(for: res)
            await loadStatistics(silent: true)
        } else if let cached = MacDonationSessionStore.loadCachedSession(), !refresh {
            donation = cached
            if let cachedPng = MacDonationSessionStore.loadCachedQrPngData() {
                qrPngData = cachedPng
            }
            offlineCached = true
        } else {
            error = isVi ? "Không thể kết nối backend để tải mã VietQR." : "Backend request failed while loading VietQR."
        }
        busy = false
    }

    private func downloadQrPng() {
        let isVi = client.appLanguage != "en"
        guard let pngData = qrPngData else { return }
        let panel = NSSavePanel()
        panel.allowedContentTypes = [.png]
        panel.canCreateDirectories = true
        panel.nameFieldStringValue = "deskflow-vietqr-\(donation?.donation.paymentCode ?? "support").png"
        panel.title = isVi ? "Lưu mã VietQR PNG" : "Save VietQR PNG"
        if panel.runModal() == .OK, let destUrl = panel.url {
            do {
                try pngData.write(to: destUrl, options: .atomic)
                saveFeedback = isVi ? "Đã lưu: \(destUrl.lastPathComponent)" : "Saved: \(destUrl.lastPathComponent)"
            } catch {
                saveFeedback = isVi ? "Không thể lưu tệp PNG." : "Could not write PNG file."
            }
        }
    }

    public var body: some View {
        let isVi = client.appLanguage != "en"
        VStack(alignment: .leading, spacing: 16) {
            HStack {
                VStack(alignment: .leading, spacing: 4) {
                    Text(isVi ? "Ủng hộ DeskFlow" : "Support DeskFlow").font(.title.bold())
                    Text(isVi
                         ? "Quét hoặc tải mã VietQR PNG vào ứng dụng ngân hàng và tự nhập số tiền tùy ý. Hoàn toàn tự nguyện."
                         : "Scan or download this VietQR PNG in your banking app and enter any amount. Completely optional.")
                        .foregroundStyle(.secondary)
                }
                Spacer()
                Button {
                    Task { await ensureSession(refresh: true) }
                } label: {
                    Label(isVi ? "Làm mới mã QR" : "Refresh QR", systemImage: "arrow.clockwise")
                }
                .buttonStyle(.bordered)
                .disabled(busy)
            }

            if offlineCached {
                Label(
                    isVi ? "Chế độ ngoại tuyến — đang hiển thị VietQR đã lưu." : "Offline mode — showing cached VietQR.",
                    systemImage: "wifi.slash"
                )
                .font(.caption)
                .foregroundStyle(.orange)
            }

            if let received {
                let amount = MacDonationSessionStore.formatVndGrouped(received)
                HStack(spacing: 10) {
                    Image(systemName: "checkmark.circle.fill").foregroundStyle(.green)
                    VStack(alignment: .leading, spacing: 2) {
                        Text(isVi ? "Cảm ơn bạn đã ủng hộ DeskFlow!" : "Thank you for supporting DeskFlow!")
                            .font(.subheadline.weight(.semibold))
                            .foregroundStyle(.green)
                        Text(isVi
                             ? "DeskFlow đã nhận được khoản ủng hộ \(amount) ₫."
                             : "DeskFlow has received your donation of \(amount) VND.")
                            .font(.caption)
                    }
                    Spacer()
                    Button(isVi ? "Đóng" : "Dismiss") { self.received = nil }
                        .buttonStyle(.bordered)
                }
                .padding(10)
                .background(Color.green.opacity(0.12), in: RoundedRectangle(cornerRadius: 10))
            }

            LiquidGlassCard(isVi ? "Mã VietQR ủng hộ" : "Support VietQR", icon: "heart.fill", iconColor: .pink) {
                VStack(alignment: .leading, spacing: 14) {
                    if busy && donation?.payment == nil {
                        HStack(spacing: 10) {
                            ProgressView().scaleEffect(0.8)
                            Text(isVi ? "Đang tải mã VietQR từ máy chủ…" : "Loading VietQR from server…")
                                .foregroundStyle(.secondary)
                        }
                        .padding(.vertical, 16)
                    } else if let payment = donation?.payment {
                        HStack(alignment: .top, spacing: 20) {
                            VStack(spacing: 10) {
                                if let data = qrPngData, let nsImg = NSImage(data: data) {
                                    Image(nsImage: nsImg)
                                        .resizable()
                                        .interpolation(.none)
                                        .scaledToFit()
                                        .frame(width: 220, height: 220)
                                        .padding(8)
                                        .background(Color.white)
                                        .clipShape(RoundedRectangle(cornerRadius: 12))
                                } else if qrLoadFailed {
                                    VStack(spacing: 8) {
                                        Text(isVi
                                             ? "Không thể tải ảnh QR từ máy chủ."
                                             : "Could not load QR image from server.")
                                            .font(.caption)
                                            .foregroundStyle(.orange)
                                        Button(isVi ? "Thử tải lại QR" : "Retry QR") {
                                            if let d = donation {
                                                Task { await fetchQrBytes(for: d) }
                                            }
                                        }
                                        .buttonStyle(.bordered)
                                    }
                                    .frame(width: 220, height: 220)
                                } else {
                                    ProgressView().frame(width: 220, height: 220)
                                }

                                Button {
                                    downloadQrPng()
                                } label: {
                                    Label(isVi ? "Tải mã QR" : "Download QR", systemImage: "arrow.down.to.line")
                                        .frame(maxWidth: 220)
                                }
                                .buttonStyle(.borderedProminent)
                                .tint(.pink)
                                .disabled(qrPngData == nil)

                                if !saveFeedback.isEmpty {
                                    Text(saveFeedback)
                                        .font(.caption)
                                        .foregroundStyle(.green)
                                }
                            }

                            VStack(alignment: .leading, spacing: 8) {
                                if let code = donation?.donation.paymentCode {
                                    Text(code)
                                        .font(.caption.monospaced())
                                        .padding(.horizontal, 8)
                                        .padding(.vertical, 3)
                                        .background(Color.primary.opacity(0.08), in: Capsule())
                                }
                                Text("\(isVi ? "Ngân hàng" : "Bank"): \(payment.bank)")
                                Text("\(isVi ? "Tài khoản" : "Account"): \(payment.account)")
                                if let holder = payment.accountHolder, !holder.isEmpty {
                                    Text("\(isVi ? "Chủ tài khoản" : "Account holder"): \(holder)")
                                }
                                Text("\(isVi ? "Nội dung" : "Memo"): \(payment.memo)")
                                    .font(.system(.body, design: .monospaced))
                                HStack(spacing: 10) {
                                    Button(isVi ? "Sao chép nội dung" : "Copy memo") {
                                        NSPasteboard.general.clearContents()
                                        NSPasteboard.general.setString(payment.memo, forType: .string)
                                        copiedFeedback = true
                                    }
                                    if copiedFeedback {
                                        Text(isVi ? "Đã sao chép!" : "Copied!")
                                            .font(.caption)
                                            .foregroundStyle(.green)
                                    }
                                }
                                Text(isVi
                                     ? "Nhập số tiền bạn muốn ủng hộ trong ứng dụng ngân hàng và giữ nguyên nội dung chuyển khoản. DeskFlow sẽ tự động thông báo ngay khi SePay xác nhận."
                                     : "Enter any amount in your banking app and keep the memo unchanged. DeskFlow will notify you automatically once SePay confirms.")
                                    .font(.caption)
                                    .foregroundStyle(.secondary)
                                    .fixedSize(horizontal: false, vertical: true)
                            }
                        }
                    } else if donation != nil {
                        Text(isVi
                             ? "Thông tin thanh toán chưa được cấu hình trên máy chủ. Vui lòng thử lại sau."
                             : "Payment information is not configured on the server. Please retry later.")
                            .font(.callout)
                            .foregroundStyle(.orange)
                    }

                    if !error.isEmpty {
                        Text(error).foregroundStyle(.red)
                    }
                }
            }

            LiquidGlassCard(isVi ? "Tổng ủng hộ đã xác nhận" : "Verified Community Support", icon: "checkmark.seal.fill", iconColor: .green) {
                HStack {
                    if isLoadingStats {
                        ProgressView().scaleEffect(0.75)
                        Text(isVi ? "Đang tải thống kê từ máy chủ…" : "Loading verified totals from server…")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    } else if !statsError.isEmpty {
                        Text(statsError)
                            .font(.caption)
                            .foregroundStyle(.orange)
                        Spacer()
                        Button(isVi ? "Thử lại" : "Retry") {
                            Task { await loadStatistics() }
                        }
                        .buttonStyle(.bordered)
                    } else if let stats {
                        let total = formatVnd(stats.completedAmountVnd)
                        Text(isVi
                             ? "\(total) • \(stats.completedCount) giao dịch đã xác nhận"
                             : "\(total) • \(stats.completedCount) confirmed donations")
                            .font(.subheadline.weight(.semibold))
                    } else {
                        Text("—").foregroundStyle(.secondary)
                    }
                }
            }
        }
        .onChange(of: client.latestDonationConfirmation) { newConf in
            if let conf = newConf {
                received = conf.amountVnd
                Task { await loadStatistics(silent: true) }
            }
        }
        .task {
            await ensureSession(refresh: false)
            await loadStatistics(silent: false)
            while !Task.isCancelled {
                try? await Task.sleep(nanoseconds: 15_000_000_000)
                guard !Task.isCancelled else { break }
                await loadStatistics(silent: true)
            }
        }
        .task(id: copiedFeedback) {
            guard copiedFeedback else { return }
            try? await Task.sleep(nanoseconds: 2_500_000_000)
            if !Task.isCancelled { copiedFeedback = false }
        }
    }
}
