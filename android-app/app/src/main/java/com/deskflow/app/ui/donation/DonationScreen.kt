package com.deskflow.app.ui.donation

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import com.deskflow.app.R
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
    var stats by remember { mutableStateOf<String?>(null) }
    var summaryLoading by remember { mutableStateOf(true) }
    var summaryError by remember { mutableStateOf<String?>(null) }
    var error by remember { mutableStateOf<String?>(null) }
    var copiedFeedback by remember { mutableStateOf(false) }
    var busy by remember { mutableStateOf(false) }
    var qrBitmap by remember { mutableStateOf<Bitmap?>(null) }
    var qrLoading by remember { mutableStateOf(false) }
    var qrLoadFailed by remember { mutableStateOf(false) }
    var qrReloadNonce by remember { mutableIntStateOf(0) }
    val format = remember { NumberFormat.getCurrencyInstance(Locale("vi", "VN")) }

    fun loadSummary() = scope.launch {
        summaryLoading = true
        summaryError = null
        when (val result = repository.getDonationHistory(historyIds(context))) {
            is ApiResult.Success -> history = result.data.donations
            is ApiResult.Error -> Unit
        }
        when (val result = repository.getDonationStatistics()) {
            is ApiResult.Success -> {
                stats = "${format.format(result.data.statistics.completedAmountVnd)} • ${result.data.statistics.completedCount}"
                summaryError = null
            }
            is ApiResult.Error -> {
                summaryError = result.message.ifBlank { context.getString(R.string.donation_summary_error) }
            }
        }
        summaryLoading = false
    }

    LaunchedEffect(Unit) { loadSummary() }
    LaunchedEffect(donation?.id, donation?.status) {
        while (donation?.status == "pending") {
            delay(3_000)
            val id = donation?.id ?: break
            when (val result = repository.getDonation(id)) {
                is ApiResult.Success -> {
                    val updated = result.data.donation
                    if (updated.id == id && updated.status == "completed") {
                        received = updated.amountVnd?.takeIf { it > 0 }
                    }
                    donation = updated
                    payment = result.data.payment
                    error = null
                }
                is ApiResult.Error -> error = result.message
            }
            if (donation?.status == "pending" && System.currentTimeMillis() / 1000 >= (donation?.expiresAt ?: 0)) {
                payment = null
                error = context.getString(R.string.donation_timeout)
                break
            }
        }
        if (donation != null && donation?.status != "pending") loadSummary()
    }
    LaunchedEffect(received) {
        if (received != null) {
            delay(5_000)
            received = null
        }
    }
    LaunchedEffect(copiedFeedback) {
        if (copiedFeedback) {
            delay(2_500)
            copiedFeedback = false
        }
    }
    LaunchedEffect(payment?.qrImageUrl, qrReloadNonce) {
        val url = payment?.qrImageUrl
        if (url.isNullOrBlank()) {
            qrBitmap = null
            qrLoading = false
            qrLoadFailed = false
        } else {
            qrLoading = true
            qrLoadFailed = false
            val decoded = withContext(Dispatchers.IO) {
                runCatching { URL(url).openStream().use(BitmapFactory::decodeStream) }.getOrNull()
            }
            qrBitmap = decoded
            qrLoading = false
            qrLoadFailed = decoded == null
        }
    }

    LazyColumn(
        modifier = Modifier.fillMaxSize().padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        item {
            Text(
                stringResource(R.string.donation_title),
                style = MaterialTheme.typography.headlineSmall,
                fontWeight = FontWeight.Bold
            )
        }
        item {
            Text(
                stringResource(R.string.donation_server_verify_desc),
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
        }
        error?.let { messageText ->
            item { Text(messageText, color = MaterialTheme.colorScheme.error) }
        }
        received?.let { amount ->
            item {
                Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.primaryContainer)) {
                    Column(modifier = Modifier.padding(12.dp)) {
                        Text(stringResource(R.string.donation_thank_you, format.format(amount)))
                        TextButton(onClick = { received = null }) {
                            Text(stringResource(R.string.donation_dismiss))
                        }
                    }
                }
            }
        }
        if (donation == null || donation?.status != "pending" || payment == null) {
            item {
                OutlinedTextField(
                    donorName,
                    { donorName = it },
                    enabled = !anonymous,
                    label = { Text(stringResource(R.string.donation_donor_name_label)) },
                    modifier = Modifier.fillMaxWidth()
                )
            }
            item {
                OutlinedTextField(
                    message,
                    { message = it },
                    label = { Text(stringResource(R.string.donation_message_label)) },
                    modifier = Modifier.fillMaxWidth()
                )
            }
            item {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Checkbox(anonymous, { anonymous = it })
                    Text(stringResource(R.string.donation_anonymous_label))
                }
            }
            item {
                Button(
                    onClick = {
                        busy = true
                        error = null
                        scope.launch {
                            when (
                                val result = repository.createDonation(
                                    null,
                                    donorName.takeIf { it.isNotBlank() },
                                    message.takeIf { it.isNotBlank() },
                                    anonymous
                                )
                            ) {
                                is ApiResult.Success -> {
                                    donation = result.data.donation
                                    payment = result.data.payment
                                    saveHistoryId(context, result.data.donation.id)
                                    loadSummary()
                                }
                                is ApiResult.Error -> error = result.message
                            }
                            busy = false
                        }
                    },
                    enabled = !busy,
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text(
                        stringResource(
                            if (busy) R.string.donation_creating else R.string.donation_create_action
                        )
                    )
                }
            }
        }
        if (donation != null) {
            item {
                Text(
                    "${stringResource(R.string.donation_status_prefix)} ${donation!!.status}",
                    fontWeight = FontWeight.SemiBold
                )
            }
            donation?.amountVnd?.let { amount -> item { Text(format.format(amount)) } }
            if (payment != null) {
                item {
                    when {
                        qrBitmap != null -> Image(
                            qrBitmap!!.asImageBitmap(),
                            contentDescription = stringResource(R.string.donation_qr_content_desc),
                            modifier = Modifier.size(220.dp)
                        )
                        qrLoading -> CircularProgressIndicator()
                        qrLoadFailed -> Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                            Text(
                                stringResource(R.string.donation_qr_load_failed),
                                color = MaterialTheme.colorScheme.error
                            )
                            OutlinedButton(onClick = { qrReloadNonce += 1 }) {
                                Text(stringResource(R.string.donation_retry))
                            }
                        }
                    }
                }
                item {
                    Text(
                        "${stringResource(R.string.donation_bank_label)}: ${payment!!.bank}\n" +
                            "${stringResource(R.string.donation_account_label)}: ${payment!!.account}\n" +
                            "${stringResource(R.string.donation_memo_label)}: ${payment!!.memo}\n" +
                            stringResource(R.string.donation_memo_hint)
                    )
                }
                payment?.accountHolder?.let { holder -> item { Text(holder) } }
                item {
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        TextButton(onClick = {
                            payment?.memo?.let {
                                clipboard.setText(AnnotatedString(it))
                                copiedFeedback = true
                            }
                        }) {
                            Text(stringResource(R.string.donation_copy_memo))
                        }
                        if (copiedFeedback) {
                            Text(
                                stringResource(R.string.donation_copied_memo),
                                style = MaterialTheme.typography.bodySmall,
                                color = MaterialTheme.colorScheme.primary
                            )
                        }
                    }
                }
            } else if (donation!!.status == "pending") {
                item {
                    Text(
                        stringResource(R.string.donation_unconfigured),
                        color = MaterialTheme.colorScheme.error
                    )
                }
            }
        }
        item { HorizontalDivider() }
        item {
            Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Text(
                    "${stringResource(R.string.donation_confirmed_total)}: " +
                        when {
                            summaryLoading -> stringResource(R.string.donation_loading_summary)
                            stats != null -> stats!!
                            else -> "—"
                        },
                    fontWeight = FontWeight.Medium
                )
                if (summaryError != null) {
                    Row(
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        Text(
                            summaryError!!,
                            style = MaterialTheme.typography.bodySmall,
                            color = MaterialTheme.colorScheme.error,
                            modifier = Modifier.weight(1f)
                        )
                        TextButton(onClick = { loadSummary() }) {
                            Text(stringResource(R.string.donation_retry))
                        }
                    }
                }
            }
        }
        item { Text(stringResource(R.string.donation_history_title), style = MaterialTheme.typography.titleMedium) }
        if (history.isEmpty()) {
            item {
                Text(
                    stringResource(R.string.donation_history_empty),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
        } else {
            items(history, key = { it.id }) { item ->
                ListItem(
                    headlineContent = { Text(item.amountVnd?.let { format.format(it) } ?: "—") },
                    supportingContent = { Text(item.status) }
                )
            }
        }
        item { TextButton(onClick = onBack) { Text(stringResource(R.string.donation_back)) } }
    }
}

private fun historyIds(context: Context): List<String> =
    context.getSharedPreferences(DONATION_HISTORY_PREFS, Context.MODE_PRIVATE)
        .getStringSet(DONATION_HISTORY_KEY, emptySet())!!.toList()

private fun saveHistoryId(context: Context, id: String) {
    val ids = (historyIds(context) + id).distinct().takeLast(50).toSet()
    context.getSharedPreferences(DONATION_HISTORY_PREFS, Context.MODE_PRIVATE)
        .edit()
        .putStringSet(DONATION_HISTORY_KEY, ids)
        .apply()
}
