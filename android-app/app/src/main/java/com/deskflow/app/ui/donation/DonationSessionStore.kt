package com.deskflow.app.ui.donation

import android.content.ContentValues
import android.content.Context
import android.os.Build
import android.os.Environment
import android.provider.MediaStore
import com.deskflow.app.R
import com.deskflow.app.data.model.DonationDto
import com.deskflow.app.data.model.DonationPaymentDto
import com.deskflow.app.data.model.DonationResponse
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json
import java.io.File
import java.text.NumberFormat
import java.util.Locale
import java.util.UUID

object DonationSessionStore {
    private const val PREFS_NAME = "deskflow_donation_session_v2"
    private const val KEY_CLIENT_ID = "client_id"
    private const val KEY_SESSION_TOKEN = "session_token"
    private const val KEY_CACHED_RESPONSE = "cached_response_json"
    private const val KEY_NOTIFIED_IDS = "notified_confirmation_ids"
    private const val KEY_LAST_CONF_ID = "last_confirmation_id"
    private const val KEY_HISTORY_IDS = "history_ids"
    private const val QR_CACHE_FILENAME = "donation_qr_cache.png"

    private val json = Json { ignoreUnknownKeys = true }

    private fun prefs(context: Context) =
        context.applicationContext.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)

    fun getOrCreateClientId(context: Context): String {
        val p = prefs(context)
        val existing = p.getString(KEY_CLIENT_ID, null)
        if (!existing.isNullOrBlank()) return existing
        val created = "android_${UUID.randomUUID().toString().replace("-", "").take(20)}"
        p.edit().putString(KEY_CLIENT_ID, created).apply()
        return created
    }

    fun getSessionToken(context: Context): String? =
        prefs(context).getString(KEY_SESSION_TOKEN, null)?.takeIf { it.isNotBlank() }

    fun saveSession(context: Context, response: DonationResponse) {
        val p = prefs(context)
        val token = response.sessionToken?.takeIf { it.isNotBlank() } ?: getSessionToken(context)
        val normalized = response.copy(sessionToken = token)
        val editor = p.edit()
        if (!token.isNullOrBlank()) editor.putString(KEY_SESSION_TOKEN, token)
        runCatching { json.encodeToString(normalized) }.getOrNull()?.let {
            editor.putString(KEY_CACHED_RESPONSE, it)
        }
        val history = (getHistoryIds(context) + response.donation.id).distinct().takeLast(50).toSet()
        editor.putStringSet(KEY_HISTORY_IDS, history)
        editor.apply()
    }

    fun loadCachedSession(context: Context): DonationResponse? {
        val raw = prefs(context).getString(KEY_CACHED_RESPONSE, null) ?: return null
        return runCatching { json.decodeFromString<DonationResponse>(raw) }.getOrNull()
    }

    fun getHistoryIds(context: Context): List<String> =
        prefs(context).getStringSet(KEY_HISTORY_IDS, emptySet())?.toList().orEmpty()

    fun saveQrPngBytes(context: Context, bytes: ByteArray) {
        runCatching {
            File(context.applicationContext.filesDir, QR_CACHE_FILENAME).writeBytes(bytes)
        }
    }

    fun loadCachedQrPngBytes(context: Context): ByteArray? = runCatching {
        val f = File(context.applicationContext.filesDir, QR_CACHE_FILENAME)
        if (f.exists() && f.length() > 0) f.readBytes() else null
    }.getOrNull()

    fun hasNotified(context: Context, confirmationId: String): Boolean {
        val set = prefs(context).getStringSet(KEY_NOTIFIED_IDS, emptySet()) ?: emptySet()
        return set.contains(confirmationId)
    }

    fun markNotified(context: Context, confirmationId: String) {
        val p = prefs(context)
        val updated = (p.getStringSet(KEY_NOTIFIED_IDS, emptySet()) ?: emptySet())
            .toMutableList()
            .apply {
                remove(confirmationId)
                add(confirmationId)
            }
            .takeLast(100)
            .toSet()
        p.edit()
            .putStringSet(KEY_NOTIFIED_IDS, updated)
            .putString(KEY_LAST_CONF_ID, confirmationId)
            .apply()
    }

    fun getLastConfirmationId(context: Context): String? =
        prefs(context).getString(KEY_LAST_CONF_ID, null)?.takeIf { it.isNotBlank() }

    fun formatVndNumber(amountVnd: Long): String {
        val nf = NumberFormat.getNumberInstance(Locale("vi", "VN"))
        nf.maximumFractionDigits = 0
        return nf.format(amountVnd.coerceAtLeast(0L))
    }

    fun formatConfirmationNotification(context: Context, amountVnd: Long): Pair<String, String> {
        val formatted = formatVndNumber(amountVnd)
        val title = context.getString(R.string.donation_notif_title)
        val body = context.getString(R.string.donation_notif_body, formatted)
        return title to body
    }

    fun saveQrPngToGallery(context: Context, pngBytes: ByteArray, filename: String): Result<String> = runCatching {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            val resolver = context.contentResolver
            val values = ContentValues().apply {
                put(MediaStore.Images.Media.DISPLAY_NAME, filename)
                put(MediaStore.Images.Media.MIME_TYPE, "image/png")
                put(MediaStore.Images.Media.RELATIVE_PATH, "${Environment.DIRECTORY_PICTURES}/DeskFlow")
                put(MediaStore.Images.Media.IS_PENDING, 1)
            }
            val uri = resolver.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, values)
                ?: error("MediaStore insert failed")
            resolver.openOutputStream(uri)?.use { out ->
                out.write(pngBytes)
                out.flush()
            } ?: error("MediaStore output stream unavailable")
            values.clear()
            values.put(MediaStore.Images.Media.IS_PENDING, 0)
            resolver.update(uri, values, null, null)
            "${Environment.DIRECTORY_PICTURES}/DeskFlow/$filename"
        } else {
            val dir = File(
                Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_PICTURES),
                "DeskFlow"
            )
            if (!dir.exists()) dir.mkdirs()
            val outFile = File(dir, filename)
            outFile.writeBytes(pngBytes)
            outFile.absolutePath
        }
    }
}
