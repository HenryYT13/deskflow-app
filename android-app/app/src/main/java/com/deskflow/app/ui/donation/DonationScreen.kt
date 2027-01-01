package com.deskflow.app.ui.donation

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Download
import androidx.compose.material.icons.filled.Refresh
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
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

@Composable
fun DonationScreen(repository: FocusRepository, onBack: () -> Unit) {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val clipboard = LocalClipboardManager.current

    val initialCache = remember { DonationSessionStore.loadCachedSession(context) }
    val initialBytes = remember { DonationSessionStore.loadCachedQrPngBytes(context) }

    var received by remember { mutableStateOf<Long?>(null) }
    var donation by remember { mutableStateOf<DonationDto?>(initialCache?.donation) }
    var payment by remember { mutableStateOf<DonationPaymentDto?>(initialCache?.payment) }
    var offlineCached by remember { mutableStateOf(false) }
    var history by remember { mutableStateOf<List<DonationDto>>(emptyList()) }
    var stats by remember { mutableStateOf<String?>(null) }
    var summaryLoading by remember { mutableStateOf(true) }
    var summaryError by remember { mutableStateOf<String?>(null) }
    var error by remember { mutableStateOf<String?>(null) }
    var copiedFeedback by remember { mutableStateOf(false) }
    var saveFeedback by remember { mutableStateOf<String?>(null) }
    var busy by remember { mutableStateOf(false) }
    var qrBytes by remember { mutableStateOf<ByteArray?>(initialBytes) }
    var qrBitmap by remember {
        mutableStateOf<Bitmap?>(
            initialBytes?.let { runCatching { BitmapFactory.decodeByteArray(it, 0, it.size) }.getOrNull() }
        )
    }
    var qrLoading by remember { mutableStateOf(false) }
    var qrLoadFailed by remember { mutableStateOf(false) }
    var qrReloadNonce by remember { mutableIntStateOf(0) }

    fun formatVnd(amount: Long): String = "${DonationSessionStore.formatVndNumber(amount)} ₫"

    fun loadSummary(silent: Boolean = false) = scope.launch {
        if (!silent) {
            summaryLoading = true
            summaryError = null
        }
        when (val result = repository.getDonationHistory(DonationSessionStore.getHistoryIds(context))) {
            is ApiResult.Success -> history = result.data.donations
            is ApiResult.Error -> Unit
        }
        when (val result = repository.getDonationStatistics()) {
            is ApiResult.Success -> {
                stats = "${formatVnd(result.data.statistics.completedAmountVnd.toLong())} • ${result.data.statistics.completedCount}"
                summaryError = null
            }
            is ApiResult.Error -> {
                if (!silent) {
                    summaryError = result.message.ifBlank { context.getString(R.string.donation_summary_error) }
                }
            }
        }
        if (!silent) summaryLoading = false
    }

    fun ensureSession(refresh: Boolean = false) = scope.launch {
        if (busy) return@launch
        busy = true
        error = null
        val clientId = DonationSessionStore.getOrCreateClientId(context)
        val existingToken = DonationSessionStore.getSessionToken(context)
        when (
            val result = repository.createDonation(
                clientId = clientId,
                reuseActive = !refresh,
                refresh = refresh,
                sessionToken = existingToken
            )
        ) {
            is ApiResult.Success -> {
                DonationSessionStore.saveSession(context, result.data)
                donation = result.data.donation
                payment = result.data.payment
                offlineCached = false
                loadSummary(silent = true)
            }
            is ApiResult.Error -> {
                val cached = DonationSessionStore.loadCachedSession(context)
                if (cached?.payment != null && !refresh) {
                    donation = cached.donation
                    payment = cached.payment
                    offlineCached = true
                } else {
                    error = result.message
                }
            }
        }
        busy = false
    }

    LaunchedEffect(Unit) {
        ensureSession(refresh = false)
        loadSummary(silent = false)
        while (true) {
            delay(15_000)
            loadSummary(silent = true)
        }
    }

    LaunchedEffect(repository) {
        repository.donationConfirmations.collect { conf ->
            received = conf.amountVnd
            loadSummary(silent = true)
        }
    }

    LaunchedEffect(received) {
        if (received != null) {
            delay(8_000)
            received = null
        }
    }
    LaunchedEffect(copiedFeedback) {
        if (copiedFeedback) {
            delay(2_500)
            copiedFeedback = false
        }
    }
    LaunchedEffect(saveFeedback) {
        if (saveFeedback != null) {
            delay(3_500)
            saveFeedback = null
        }
    }

    LaunchedEffect(payment?.qrImageUrl, qrReloadNonce) {
        val url = payment?.qrImageUrl
        if (url.isNullOrBlank()) {
            qrLoading = false
            qrLoadFailed = false
        } else {
            qrLoading = qrBitmap == null
            qrLoadFailed = false
            val downloaded = withContext(Dispatchers.IO) {
                repository.downloadDonationQrBytes(url)
            }
            if (downloaded != null) {
                val decoded = withContext(Dispatchers.IO) {
                    runCatching { BitmapFactory.decodeByteArray(downloaded, 0, downloaded.size) }.getOrNull()
                }
                if (decoded != null) {
                    qrBytes = downloaded
                    qrBitmap = decoded
                    DonationSessionStore.saveQrPngBytes(context, downloaded)
                    qrLoadFailed = false
                } else {
                    qrLoadFailed = qrBitmap == null
                }
            } else {
                qrLoadFailed = qrBitmap == null
            }
            qrLoading = false
        }
    }

    LazyColumn(
        modifier = Modifier.fillMaxSize().padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        item {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    stringResource(R.string.donation_title),
                    style = MaterialTheme.typography.headlineSmall,
                    fontWeight = FontWeight.Bold
                )
                OutlinedButton(
                    onClick = { ensureSession(refresh = true) },
                    enabled = !busy
                ) {
                    Icon(Icons.Default.Refresh, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(Modifier.width(6.dp))
                    Text(stringResource(R.string.donation_refresh_qr))
                }
            }
        }
        item {
            Text(
                stringResource(R.string.donation_server_verify_desc),
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
        }
        if (offlineCached) {
            item {
                Text(
                    stringResource(R.string.donation_offline_cache),
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.tertiary
                )
            }
        }
        error?.let { messageText ->
            item { Text(messageText, color = MaterialTheme.colorScheme.error) }
        }
        received?.let { amount ->
            item {
                val (notifTitle, notifBody) = DonationSessionStore.formatConfirmationNotification(context, amount)
                Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.primaryContainer)) {
                    Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        Text(notifTitle, fontWeight = FontWeight.Bold)
                        Text(notifBody)
                        TextButton(onClick = { received = null }) {
                            Text(stringResource(R.string.donation_dismiss))
                        }
                    }
                }
            }
        }

        if (busy && payment == null) {
            item {
                Box(modifier = Modifier.fillMaxWidth().padding(24.dp), contentAlignment = Alignment.Center) {
                    CircularProgressIndicator()
                }
            }
        } else if (payment != null) {
            item {
                Column(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalAlignment = Alignment.CenterHorizontally,
                    verticalArrangement = Arrangement.spacedBy(10.dp)
                ) {
                    when {
                        qrBitmap != null -> Image(
                            qrBitmap!!.asImageBitmap(),
                            contentDescription = stringResource(R.string.donation_qr_content_desc),
                            modifier = Modifier
                                .size(250.dp)
                                .clip(RoundedCornerShape(14.dp))
                                .background(Color.White)
                                .padding(8.dp)
                        )
                        qrLoading -> CircularProgressIndicator()
                        qrLoadFailed -> Column(
                            horizontalAlignment = Alignment.CenterHorizontally,
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            Text(
                                stringResource(R.string.donation_qr_load_failed),
                                color = MaterialTheme.colorScheme.error
                            )
                            OutlinedButton(onClick = { qrReloadNonce += 1 }) {
                                Text(stringResource(R.string.donation_retry))
                            }
                        }
                    }

                    Button(
                        onClick = {
                            scope.launch {
                                val bytes = qrBytes ?: withContext(Dispatchers.IO) {
                                    val src = payment?.qrDownloadUrl ?: payment?.qrImageUrl ?: return@withContext null
                                    repository.downloadDonationQrBytes(src)
                                }
                                if (bytes == null) {
                                    saveFeedback = context.getString(R.string.donation_qr_save_failed)
                                    return@launch
                                }
                                val filename = "deskflow-vietqr-${donation?.paymentCode ?: "support"}.png"
                                val saved = withContext(Dispatchers.IO) {
                                    DonationSessionStore.saveQrPngToGallery(context, bytes, filename)
                                }
                                saveFeedback = if (saved.isSuccess) {
                                    context.getString(R.string.donation_qr_saved, filename)
                                } else {
                                    context.getString(R.string.donation_qr_save_failed)
                                }
                            }
                        },
                        enabled = qrBitmap != null || qrBytes != null,
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Icon(Icons.Default.Download, contentDescription = null, modifier = Modifier.size(18.dp))
                        Spacer(Modifier.width(8.dp))
                        Text(stringResource(R.string.donation_download_qr))
                    }

                    saveFeedback?.let { msg ->
                        Text(
                            msg,
                            style = MaterialTheme.typography.bodySmall,
                            color = MaterialTheme.colorScheme.primary
                        )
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
        } else if (donation != null) {
            item {
                Text(
                    stringResource(R.string.donation_unconfigured),
                    color = MaterialTheme.colorScheme.error
                )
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
                        TextButton(onClick = { loadSummary(silent = false) }) {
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
                val shownAmount = when {
                    item.totalConfirmedVnd > 0 -> formatVnd(item.totalConfirmedVnd)
                    item.amountVnd != null -> formatVnd(item.amountVnd)
                    else -> "—"
                }
                ListItem(
                    headlineContent = { Text("${item.paymentCode} • $shownAmount") },
                    supportingContent = { Text(item.status) }
                )
            }
        }
        item { TextButton(onClick = onBack) { Text(stringResource(R.string.donation_back)) } }
    }
}
