import SwiftUI
import AppKit

struct DonationMacView: View {
    @ObservedObject var client: DeskFlowApiClient
    @State private var received: Int?
    @State private var name = ""
    @State private var message = ""
    @State private var anonymous = false
    @State private var donation: DonationResponseDto?
    @State private var error = ""
    @State private var busy = false

    private var formatter: NumberFormatter { let f = NumberFormatter(); f.numberStyle = .currency; f.currencyCode = "VND"; f.locale = Locale(identifier: "vi_VN"); return f }

    var body: some View {
        let isVi = client.appLanguage == "vi"
        VStack(alignment: .leading, spacing: 16) {
            Text(isVi ? "Ủng hộ DeskFlow" : "Support DeskFlow").font(.title.bold())
            Text(isVi ? "Giao dịch chỉ hoàn tất khi DeskFlow Backend xác minh." : "A payment completes only after DeskFlow Backend verifies it.").foregroundStyle(.secondary)
            LiquidGlassCard(nil, icon: "heart.fill", iconColor: .pink) {
                VStack(alignment: .leading, spacing: 12) {
                    if let donation {
                        Text("\(isVi ? "Trạng thái" : "Status"): \(donation.donation.status)").font(.headline)
                        if let amount = donation.donation.amountVnd {
                            Text(formatter.string(from: NSNumber(value: amount)) ?? "")
                        }
                        if let payment = donation.payment {
                            AsyncImage(url: URL(string: payment.qrImageUrl)) { image in image.resizable().interpolation(.none).scaledToFit() } placeholder: { ProgressView() }
                                .frame(width: 220, height: 220)
                            Text("\(isVi ? "Ngân hàng" : "Bank"): \(payment.bank)\n\(isVi ? "Tài khoản" : "Account"): \(payment.account)\n\(isVi ? "Nội dung" : "Memo"): \(payment.memo)")
                            if let holder = payment.accountHolder { Text(holder) }
                            Button(isVi ? "Sao chép nội dung" : "Copy memo") {
                                NSPasteboard.general.clearContents()
                                NSPasteboard.general.setString(payment.memo, forType: .string)
                            }
                            Text(isVi ? "Chuyển số tiền tùy ý và giữ nguyên nội dung." : "Transfer any amount and keep the memo unchanged.")
                        }
                    }
                    if let received {
                        let amount = formatter.string(from: NSNumber(value: received)) ?? String(received)
                        Text(isVi ? "Đã nhận \(amount). Cảm ơn bạn đã ủng hộ DeskFlow!" : "Received \(amount). Thank you for supporting DeskFlow!")
                        Button(isVi ? "Đóng" : "Dismiss") { self.received = nil }
                    }
                    if donation?.donation.status != "pending" || donation?.payment == nil {
                        TextField(isVi ? "Tên (không bắt buộc)" : "Name (optional)", text: $name).textFieldStyle(.roundedBorder).disabled(anonymous)
                        TextField(isVi ? "Lời nhắn (không bắt buộc)" : "Message (optional)", text: $message).textFieldStyle(.roundedBorder)
                        Toggle(isVi ? "Ẩn danh" : "Anonymous", isOn: $anonymous)
                        Button(busy ? (isVi ? "Đang tạo..." : "Creating...") : (isVi ? "Tạo yêu cầu ủng hộ" : "Create donation request")) {
                            busy = true
                            received = nil
                            error = ""
                            Task {
                                donation = await client.createDonation(amountVnd: nil, donorName: name, message: message, anonymous: anonymous)
                                if donation == nil { error = isVi ? "Không thể kết nối backend" : "Backend request failed" }
                                busy = false
                            }
                        }.disabled(busy)
                    }
                    if !error.isEmpty { Text(error).foregroundStyle(.red) }
                }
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
    }
}
