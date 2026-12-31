import SwiftUI
import AppKit

public struct DonationMacView: View {
    @ObservedObject var client: DeskFlowApiClient
    @State private var received: Int?
    @State private var name = ""
    @State private var message = ""
    @State private var anonymous = false
    @State private var donation: DonationResponseDto?
    @State private var stats: DonationStatisticsDto?
    @State private var isLoadingStats = true
    @State private var statsError = ""
    @State private var qrReloadToken = 0
    @State private var copiedFeedback = false
    @State private var error = ""
    @State private var busy = false

    public init(client: DeskFlowApiClient) {
        self.client = client
    }

    private var formatter: NumberFormatter {
        let f = NumberFormatter()
        f.numberStyle = .currency
        f.currencyCode = "VND"
        f.locale = Locale(identifier: "vi_VN")
        f.maximumFractionDigits = 0
        return f
    }

    private func loadStatistics(silent: Bool = false) async {
        let isVi = client.appLanguage == "vi"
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

    public var body: some View {
        let isVi = client.appLanguage == "vi"
        VStack(alignment: .leading, spacing: 16) {
            Text(isVi ? "Ủng hộ DeskFlow" : "Support DeskFlow").font(.title.bold())
            Text(isVi
                 ? "Hoàn toàn tự nguyện — giao dịch chỉ hoàn tất khi DeskFlow Backend xác minh."
                 : "Completely optional — payments complete only after DeskFlow Backend verifies them.")
                .foregroundStyle(.secondary)

            LiquidGlassCard(isVi ? "Thông tin ủng hộ" : "Support Details", icon: "heart.fill", iconColor: .pink) {
                VStack(alignment: .leading, spacing: 12) {
                    if let donation {
                        Text("\(isVi ? "Trạng thái" : "Status"): \(donation.donation.status)").font(.headline)
                        if let amount = donation.donation.amountVnd {
                            Text(formatter.string(from: NSNumber(value: amount)) ?? "")
                        }
                        if let payment = donation.payment {
                            if let qrUrl = URL(string: payment.qrImageUrl) {
                                AsyncImage(url: qrUrl) { phase in
                                    switch phase {
                                    case .success(let image):
                                        image
                                            .resizable()
                                            .interpolation(.none)
                                            .scaledToFit()
                                            .frame(width: 220, height: 220)
                                            .background(Color.white)
                                            .clipShape(RoundedRectangle(cornerRadius: 10))
                                    case .failure:
                                        VStack(alignment: .leading, spacing: 8) {
                                            Text(isVi
                                                 ? "Không thể tải ảnh QR từ máy chủ — vui lòng dùng thông tin chuyển khoản bên dưới."
                                                 : "Could not load QR image from server — use the transfer details below.")
                                                .font(.caption)
                                                .foregroundStyle(.orange)
                                            Button(isVi ? "Thử tải lại QR" : "Retry QR") {
                                                qrReloadToken += 1
                                            }
                                            .buttonStyle(.bordered)
                                        }
                                    default:
                                        ProgressView()
                                            .frame(width: 220, height: 220)
                                    }
                                }
                                .id("\(payment.qrImageUrl)-\(qrReloadToken)")
                            }
                            Text("\(isVi ? "Ngân hàng" : "Bank"): \(payment.bank)\n\(isVi ? "Tài khoản" : "Account"): \(payment.account)\n\(isVi ? "Nội dung" : "Memo"): \(payment.memo)")
                            if let holder = payment.accountHolder, !holder.isEmpty {
                                Text("\(isVi ? "Chủ tài khoản" : "Account holder"): \(holder)")
                            }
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
                                 ? "Chuyển số tiền tùy ý và giữ nguyên nội dung."
                                 : "Transfer any amount and keep the memo unchanged.")
                                .font(.caption)
                                .foregroundStyle(.secondary)
                        } else if donation.donation.status == "pending" {
                            Text(isVi
                                 ? "Thông tin thanh toán chưa được cấu hình trên máy chủ. Vui lòng thử lại sau."
                                 : "Payment information is not configured on the server. Please retry later.")
                                .font(.callout)
                                .foregroundStyle(.orange)
                        }
                    }

                    if let received {
                        let amount = formatter.string(from: NSNumber(value: received)) ?? String(received)
                        HStack {
                            Text(isVi
                                 ? "Đã nhận \(amount). Cảm ơn bạn đã ủng hộ DeskFlow!"
                                 : "Received \(amount). Thank you for supporting DeskFlow!")
                                .foregroundStyle(.green)
                            Button(isVi ? "Đóng" : "Dismiss") { self.received = nil }
                        }
                    }

                    if donation?.donation.status != "pending" || donation?.payment == nil {
                        TextField(isVi ? "Tên (không bắt buộc)" : "Name (optional)", text: $name)
                            .textFieldStyle(.roundedBorder)
                            .disabled(anonymous)
                        TextField(isVi ? "Lời nhắn (không bắt buộc)" : "Message (optional)", text: $message)
                            .textFieldStyle(.roundedBorder)
                        Toggle(isVi ? "Ẩn danh" : "Anonymous", isOn: $anonymous)
                        Button(busy
                               ? (isVi ? "Đang tạo..." : "Creating...")
                               : (isVi ? "Tạo mã QR ủng hộ" : "Create support QR")) {
                            busy = true
                            received = nil
                            error = ""
                            copiedFeedback = false
                            Task {
                                donation = await client.createDonation(
                                    amountVnd: nil,
                                    donorName: name,
                                    message: message,
                                    anonymous: anonymous
                                )
                                if donation == nil {
                                    error = isVi ? "Không thể kết nối backend" : "Backend request failed"
                                }
                                busy = false
                            }
                        }
                        .buttonStyle(.borderedProminent)
                        .tint(.pink)
                        .disabled(busy)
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
                        let total = formatter.string(from: NSNumber(value: stats.completedAmountVnd)) ?? "\(stats.completedAmountVnd) VND"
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
        .task {
            await loadStatistics(silent: false)
            while !Task.isCancelled {
                try? await Task.sleep(nanoseconds: 15_000_000_000)
                guard !Task.isCancelled else { break }
                await loadStatistics(silent: true)
            }
        }
        .task(id: donation?.donation.id) {
            guard let session = donation?.donation, session.status == "pending" else { return }
            repeat {
                try? await Task.sleep(nanoseconds: 3_000_000_000)
                guard !Task.isCancelled else { return }
                let update = await client.getDonation(id: session.id)
                guard !Task.isCancelled, donation?.donation.id == session.id else { return }
                if let update, update.donation.id == session.id {
                    error = ""
                    donation = update
                    if update.donation.status == "completed" {
                        received = update.donation.amountVnd.flatMap { $0 > 0 ? $0 : nil }
                        await loadStatistics()
                    }
                    if update.donation.status != "pending" { return }
                } else {
                    error = isVi ? "Mất kết nối. Đang thử lại…" : "Connection lost. Retrying…"
                }
            } while Date().timeIntervalSince1970 < Double(session.expiresAt)
            donation = nil
            error = isVi ? "Đã hết thời gian chờ xác nhận." : "Confirmation timed out."
        }
        .task(id: received) {
            guard received != nil else { return }
            try? await Task.sleep(nanoseconds: 5_000_000_000)
            if !Task.isCancelled { received = nil }
        }
        .task(id: copiedFeedback) {
            guard copiedFeedback else { return }
            try? await Task.sleep(nanoseconds: 2_500_000_000)
            if !Task.isCancelled { copiedFeedback = false }
        }
    }
}
