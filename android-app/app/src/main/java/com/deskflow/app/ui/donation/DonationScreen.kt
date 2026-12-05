package com.deskflow.app.ui.donation

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.content.Context
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.unit.dp
import com.deskflow.app.data.model.DonationDto
import com.deskflow.app.data.model.DonationPaymentDto
import com.deskflow.app.data.repository.ApiResult
import com.deskflow.app.data.repository.FocusRepository
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.net.URL
import java.text.NumberFormat
import java.util.Locale

private const val DONATION_HISTORY_PREFS = "donation_history"
private const val DONATION_HISTORY_KEY = "ids"

@Composable
fun DonationScreen(repository: FocusRepository, onBack: () -> Unit) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val clipboard = LocalClipboardManager.current
    var received by remember { mutableStateOf<Long?>(null) }
    var donorName by remember { mutableStateOf("") }
    var message by remember { mutableStateOf("") }
    var anonymous by remember { mutableStateOf(false) }
    var donation by remember { mutableStateOf<DonationDto?>(null) }
    var payment by remember { mutableStateOf<DonationPaymentDto?>(null) }
    var history by remember { mutableStateOf<List<DonationDto>>(emptyList()) }
    var stats by remember { mutableStateOf("") }
    var error by remember { mutableStateOf<String?>(null) }
    var busy by remember { mutableStateOf(false) }
    var qrBitmap by remember { mutableStateOf<Bitmap?>(null) }
    val format = remember { NumberFormat.getCurrencyInstance(Locale("vi", "VN")) }

    fun loadSummary() = scope.launch {
        when (val result = repository.getDonationHistory(historyIds(context))) {
            is ApiResult.Success -> history = result.data.donations
            is ApiResult.Error -> Unit
        }
        when (val result = repository.getDonationStatistics()) {
            is ApiResult.Success -> stats = "${format.format(result.data.statistics.completedAmountVnd)} • ${result.data.statistics.completedCount}"
            is ApiResult.Error -> Unit
        }
    }

    LaunchedEffect(Unit) { loadSummary() }
    LaunchedEffect(donation?.id, donation?.status) {
        while (donation?.status == "pending") {
            delay(3_000)
            val id = donation?.id ?: break
            when (val result = repository.getDonation(id)) {
                is ApiResult.Success -> {
                    val updated = result.data.donation
                    if (updated.id == id && updated.status == "completed") received = updated.amountVnd?.takeIf { it > 0 }
                    donation = updated
                    payment = result.data.payment
                    error = null
                }
                is ApiResult.Error -> error = result.message
            }
            if (donation?.status == "pending" && System.currentTimeMillis() / 1000 >= (donation?.expiresAt ?: 0)) {
                payment = null
                error = "Đã hết thời gian chờ xác nhận."
                break
            }
        }
        if (donation?.status != "pending") loadSummary()
    }
    LaunchedEffect(received) {
        if (received != null) {
            delay(5_000)
            received = null
        }
    }
    LaunchedEffect(payment?.qrImageUrl) {
        qrBitmap = payment?.qrImageUrl?.let { url -> withContext(Dispatchers.IO) { runCatching { URL(url).openStream().use(BitmapFactory::decodeStream) }.getOrNull() } }
    }

    LazyColumn(modifier = Modifier.fillMaxSize().padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
        item { Text("Ủng hộ DeskFlow", style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold) }
        item { Text("Thanh toán chỉ được xác nhận sau khi máy chủ DeskFlow xác minh giao dịch.", style = MaterialTheme.typography.bodyMedium) }
        error?.let { message -> item { Text(message, color = MaterialTheme.colorScheme.error) } }
        received?.let { amount -> item {
            Text("Đã nhận ${format.format(amount)}. Cảm ơn bạn đã ủng hộ DeskFlow!")
            TextButton(onClick = { received = null }) { Text("Đóng") }
        } }
        if (donation == null || donation?.status != "pending" || payment == null) {
            item { OutlinedTextField(donorName, { donorName = it }, enabled = !anonymous, label = { Text("Tên người ủng hộ (không bắt buộc)") }, modifier = Modifier.fillMaxWidth()) }
            item { OutlinedTextField(message, { message = it }, label = { Text("Lời nhắn (không bắt buộc)") }, modifier = Modifier.fillMaxWidth()) }
            item { Row(verticalAlignment = Alignment.CenterVertically) { Checkbox(anonymous, { anonymous = it }); Text("Ủng hộ ẩn danh") } }
            item { Button(onClick = {
                busy = true; error = null
                scope.launch {
                    when (val result = repository.createDonation(null, donorName.takeIf { it.isNotBlank() }, message.takeIf { it.isNotBlank() }, anonymous)) {
                        is ApiResult.Success -> { donation = result.data.donation; payment = result.data.payment; saveHistoryId(context, result.data.donation.id); loadSummary() }
                        is ApiResult.Error -> error = result.message
                    }
                    busy = false
                }
            }, enabled = !busy, modifier = Modifier.fillMaxWidth()) { Text(if (busy) "Đang tạo..." else "Tạo yêu cầu ủng hộ") } }
        }
        if (donation != null) {
            item { Text("Trạng thái: ${donation!!.status}", fontWeight = FontWeight.SemiBold) }
            donation?.amountVnd?.let { amount -> item { Text(format.format(amount)) } }
            if (payment != null) {
                item { qrBitmap?.let { Image(it.asImageBitmap(), "Mã thanh toán ngân hàng", modifier = Modifier.size(220.dp)) } ?: CircularProgressIndicator() }
                item { Text("Ngân hàng: ${payment!!.bank}\nTài khoản: ${payment!!.account}\nNội dung: ${payment!!.memo}\nChuyển số tiền tùy ý và giữ nguyên nội dung.") }
                payment?.accountHolder?.let { holder -> item { Text(holder) } }
                item { TextButton(onClick = { payment?.memo?.let { clipboard.setText(AnnotatedString(it)) } }) { Text("Sao chép nội dung") } }
            } else if (donation!!.status == "pending") item { Text("Máy chủ chưa cấu hình thông tin thanh toán. Vui lòng thử lại sau.", color = MaterialTheme.colorScheme.error) }
        }
        item { HorizontalDivider() }
        item { Text("Tổng ủng hộ đã xác nhận: ${stats.ifBlank { "Đang tải..." }}", fontWeight = FontWeight.Medium) }
        item { Text("Lịch sử trên thiết bị này", style = MaterialTheme.typography.titleMedium) }
        items(history, key = { it.id }) { item -> ListItem(headlineContent = { Text(item.amountVnd?.let { format.format(it) } ?: "—") }, supportingContent = { Text(item.status) }) }
        item { TextButton(onClick = onBack) { Text("Quay lại") } }
    }
}

private fun historyIds(context: Context): List<String> = context.getSharedPreferences(DONATION_HISTORY_PREFS, Context.MODE_PRIVATE).getStringSet(DONATION_HISTORY_KEY, emptySet())!!.toList()
private fun saveHistoryId(context: Context, id: String) { val ids = (historyIds(context) + id).distinct().takeLast(50).toSet(); context.getSharedPreferences(DONATION_HISTORY_PREFS, Context.MODE_PRIVATE).edit().putStringSet(DONATION_HISTORY_KEY, ids).apply() }
