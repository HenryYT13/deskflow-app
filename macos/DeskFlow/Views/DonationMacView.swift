import SwiftUI

struct DonationMacView: View {
    @ObservedObject var client: DeskFlowApiClient
    @State private var amount = "50000"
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
                        Text("\(isVi ? "Số tiền" : "Amount"): \(formatter.string(from: NSNumber(value: donation.donation.amountVnd)) ?? "")")
                        if let payment = donation.payment {
                            AsyncImage(url: URL(string: payment.qrImageUrl)) { image in image.resizable().interpolation(.none).scaledToFit() } placeholder: { ProgressView() }
                                .frame(width: 220, height: 220)
                            Text("\(isVi ? "Ngân hàng" : "Bank"): \(payment.bank)\n\(isVi ? "Tài khoản" : "Account"): \(payment.account)\n\(isVi ? "Nội dung" : "Memo"): \(payment.memo)")
                            Text(isVi ? "Chuyển đúng số tiền và không thay đổi nội dung. Trang tự làm mới từ backend." : "Transfer the exact amount without changing the memo. This view refreshes from the backend.").foregroundStyle(.orange)
                        }
                        Button(isVi ? "Làm mới trạng thái" : "Refresh status") { Task { donation = await client.getDonation(id: donation.donation.id) } }
                    } else {
                        HStack { ForEach([20000, 50000, 100000], id: \.self) { value in Button(formatter.string(from: NSNumber(value: value)) ?? "") { amount = String(value) } } }
                        TextField(isVi ? "Số tiền VND" : "Amount VND", text: $amount).textFieldStyle(.roundedBorder)
                        TextField(isVi ? "Tên (không bắt buộc)" : "Name (optional)", text: $name).textFieldStyle(.roundedBorder).disabled(anonymous)
                        TextField(isVi ? "Lời nhắn (không bắt buộc)" : "Message (optional)", text: $message).textFieldStyle(.roundedBorder)
                        Toggle(isVi ? "Ẩn danh" : "Anonymous", isOn: $anonymous)
                        if !error.isEmpty { Text(error).foregroundStyle(.red) }
                        Button(busy ? (isVi ? "Đang tạo..." : "Creating...") : (isVi ? "Tạo yêu cầu ủng hộ" : "Create donation request")) {
                            guard let value = Int(amount), value >= 1000 else { error = isVi ? "Tối thiểu 1.000 VND" : "Minimum is 1,000 VND"; return }
                            busy = true; Task { donation = await client.createDonation(amountVnd: value, donorName: name, message: message, anonymous: anonymous); if donation == nil { error = isVi ? "Không thể kết nối backend" : "Backend request failed" }; busy = false }
                        }.disabled(busy)
                    }
                }
            }
        }
    }
}
