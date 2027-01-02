using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Text;
using System.Text.Json;
using System.Threading.Tasks;
using System.Runtime.InteropServices;
using DeskFlow.Models;

namespace DeskFlow.Services;

public sealed class DeskFlowApiClient
{
    private readonly HttpClient _http;
    public WindowsAppSettings Settings { get; }
    public List<NoteItemDto> Notes { get; private set; } = new();
    public List<CountdownItemDto> Countdowns { get; private set; } = new();
    public List<WeatherIntervalDto> WeatherIntervals { get; private set; } = new();
    private readonly HashSet<string> _inFlightNoteDeletes = new();

    public static readonly IReadOnlyDictionary<string, string> ErrorCodeMessages =
        new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase)
        {
            ["pair_code_invalid"] = "Invalid, expired, or already-used pairing code. Generate a new code in Discord (/pair).",
            ["invalid_request"] = "Invalid request format or endpoint rejected by backend.",
            ["rate_limited"] = "Too many attempts. Please wait a minute before trying again.",
            ["insufficient_scope"] = "This device was paired without 'control' permission, so notes/alarms cannot be changed. Re-pair using a full-access code from Discord (/pair).",
            ["unauthorized"] = "Authentication required or device token expired. Please pair your device.",
            ["token_invalid"] = "Device token is invalid or revoked. Please pair your device again.",
            ["token_expired"] = "Device token expired. Please re-pair your device.",
            ["internal_error"] = "DeskFlow server encountered an internal error."
        };

    private static readonly JsonSerializerOptions JsonOpts = new()
    {
        PropertyNameCaseInsensitive = true
    };

    public DeskFlowApiClient(WindowsAppSettings? settings = null, HttpClient? httpClient = null)
    {
        Settings = settings ?? WindowsAppSettings.Load();
        _http = httpClient ?? new HttpClient { Timeout = TimeSpan.FromSeconds(10) };
    }

    private static void LogDiagnostic(string message)
    {
        Console.Error.WriteLine($"[{DateTime.UtcNow:O}] [DeskFlow.Windows] {message}");
    }

    private static (string ErrorCode, string ErrorMessage) ExtractErrorInfo(string body, int statusCode)
    {
        string errorCode = $"http_{statusCode}";
        string errorMessage = $"HTTP {statusCode}";

        if (string.IsNullOrWhiteSpace(body))
            return (errorCode, errorMessage);

        try
        {
            using var doc = JsonDocument.Parse(body);
            var root = doc.RootElement;
            if (root.ValueKind == JsonValueKind.Object)
            {
                if (root.TryGetProperty("error", out var errProp))
                {
                    if (errProp.ValueKind == JsonValueKind.Object)
                    {
                        if (errProp.TryGetProperty("code", out var codeEl) && codeEl.ValueKind == JsonValueKind.String)
                            errorCode = codeEl.GetString() ?? errorCode;
                        if (errProp.TryGetProperty("message", out var msgEl) && msgEl.ValueKind == JsonValueKind.String)
                        {
                            var m = msgEl.GetString();
                            if (!string.IsNullOrWhiteSpace(m))
                                return (errorCode, m!);
                        }
                    }
                    else if (errProp.ValueKind == JsonValueKind.String)
                    {
                        var errStr = errProp.GetString();
                        if (!string.IsNullOrWhiteSpace(errStr))
                        {
                            errorCode = errStr!;
                            errorMessage = errStr!;
                        }
                    }
                }

                if (root.TryGetProperty("message", out var rootMsg) && rootMsg.ValueKind == JsonValueKind.String)
                {
                    var m = rootMsg.GetString();
                    if (!string.IsNullOrWhiteSpace(m))
                        return (errorCode, m!);
                }

                if (ErrorCodeMessages.TryGetValue(errorCode, out var mapped))
                    return (errorCode, mapped);
            }
        }
        catch (JsonException)
        {
            // Ignore non-JSON error payloads
        }

        return (errorCode, errorMessage);
    }

    private static async Task<string> FailMessageAsync(HttpResponseMessage resp)
    {
        var body = await resp.Content.ReadAsStringAsync();
        var (code, msg) = ExtractErrorInfo(body, (int)resp.StatusCode);
        if (code == "insufficient_scope" && ErrorCodeMessages.TryGetValue(code, out var m)) return m;
        return msg;
    }

    private HttpRequestMessage CreateRequest(
        HttpMethod method,
        string path,
        object? payload = null,
        bool authenticated = true)
    {
        string baseUrl = Settings.ApiUrl.TrimEnd('/');
        string fullUrl = $"{baseUrl}{path}";
        var req = new HttpRequestMessage(method, fullUrl);
        req.Headers.Accept.Add(new MediaTypeWithQualityHeaderValue("application/json"));
        req.Headers.UserAgent.ParseAdd("DeskFlow-Windows-WinUI3/4.0.16");

        bool hasAuth = authenticated && !string.IsNullOrWhiteSpace(Settings.DeviceToken);
        if (hasAuth)
        {
            req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", Settings.DeviceToken);
        }

        if (payload != null)
        {
            string json = JsonSerializer.Serialize(payload);
            req.Content = new StringContent(json, Encoding.UTF8, "application/json");
        }

        LogDiagnostic($"[HTTP] -> {method.Method} {fullUrl} (auth={(hasAuth ? "bearer" : "none")})");
        return req;
    }

    public async Task<(bool Ok, string Message)> CheckHealthAsync()
    {
        var sw = Stopwatch.StartNew();
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/health", authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            sw.Stop();
            LogDiagnostic($"[HTTP] <- GET /api/app/health status={(int)resp.StatusCode} latency={sw.ElapsedMilliseconds}ms");
            return (resp.IsSuccessStatusCode, $"HTTP {(int)resp.StatusCode} ({sw.ElapsedMilliseconds} ms)");
        }
        catch (Exception ex)
        {
            sw.Stop();
            LogDiagnostic($"[HTTP] !! GET /api/app/health failed after {sw.ElapsedMilliseconds}ms: {ex.Message}");
            return (false, $"Offline ({ex.Message})");
        }
    }

    // Donation calls are backend-only. This client neither contacts providers nor
    // derives payment state from UI actions or QR display.
    public string ResolveApiUrl(string pathOrUrl)
    {
        if (string.IsNullOrWhiteSpace(pathOrUrl)) return string.Empty;
        if (pathOrUrl.StartsWith("http://", StringComparison.OrdinalIgnoreCase) ||
            pathOrUrl.StartsWith("https://", StringComparison.OrdinalIgnoreCase))
            return pathOrUrl;
        var baseUrl = (Settings.ApiUrl ?? "https://df.api.thetechdude.io.vn").TrimEnd('/');
        var cleanPath = pathOrUrl.StartsWith('/') ? pathOrUrl : "/" + pathOrUrl;
        return baseUrl + cleanPath;
    }

    public Task<(bool Ok, DonationResponseDto? Data, string Message)> CreateDonationAsync(string? donorName, string? message, bool anonymous)
        => CreateOrReuseDonationAsync(clientId: null, reuseActive: false, refresh: true, sessionToken: null, donorName: donorName, message: message, anonymous: anonymous);

    public async Task<(bool Ok, DonationResponseDto? Data, string Message)> CreateOrReuseDonationAsync(
        string? clientId,
        bool reuseActive = true,
        bool refresh = false,
        string? sessionToken = null,
        string? donorName = null,
        string? message = null,
        bool anonymous = false)
    {
        try
        {
            var payload = new Dictionary<string, object?>
            {
                ["platform"] = "windows",
                ["reuse_active"] = reuseActive,
                ["refresh"] = refresh,
                ["anonymous"] = anonymous,
            };
            if (!string.IsNullOrWhiteSpace(clientId)) payload["client_id"] = clientId;
            if (!string.IsNullOrWhiteSpace(sessionToken)) payload["session_token"] = sessionToken;
            if (!string.IsNullOrWhiteSpace(donorName)) payload["donor_name"] = donorName;
            if (!string.IsNullOrWhiteSpace(message)) payload["message"] = message;
            using var req = CreateRequest(HttpMethod.Post, "/api/donations", payload, authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, ExtractErrorInfo(body, (int)resp.StatusCode).ErrorMessage);
            return (true, JsonSerializer.Deserialize<DonationResponseDto>(body, JsonOpts), string.Empty);
        }
        catch (Exception ex) { return (false, null, ex.Message); }
    }

    public async Task<(bool Ok, DonationConfirmationsResponseDto? Data, string Message)> GetDonationConfirmationsAsync(
        string sessionToken,
        string? afterConfirmationId = null)
    {
        try
        {
            var path = "/api/donations/confirmations";
            if (!string.IsNullOrWhiteSpace(afterConfirmationId))
                path += $"?after_confirmation_id={Uri.EscapeDataString(afterConfirmationId)}";
            using var req = CreateRequest(HttpMethod.Get, path, authenticated: false);
            req.Headers.TryAddWithoutValidation("X-Donation-Session-Token", sessionToken);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, ExtractErrorInfo(body, (int)resp.StatusCode).ErrorMessage);
            return (true, JsonSerializer.Deserialize<DonationConfirmationsResponseDto>(body, JsonOpts), string.Empty);
        }
        catch (Exception ex) { return (false, null, ex.Message); }
    }

    public async Task<byte[]?> DownloadDonationQrBytesAsync(string pathOrUrl)
    {
        try
        {
            var url = ResolveApiUrl(pathOrUrl);
            if (string.IsNullOrWhiteSpace(url)) return null;
            using var resp = await _http.GetAsync(url).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return null;
            var bytes = await resp.Content.ReadAsByteArrayAsync().ConfigureAwait(false);
            return bytes.Length > 0 ? bytes : null;
        }
        catch { return null; }
    }

    private static string DonationCacheDir
        => System.IO.Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DeskFlow");

    private static string DonationCacheJsonPath
        => System.IO.Path.Combine(DonationCacheDir, "donation_session.json");

    private static string DonationQrCachePath
        => System.IO.Path.Combine(DonationCacheDir, "donation_qr_cache.png");

    public static DonationLocalCacheDto LoadDonationCache()
    {
        try
        {
            if (System.IO.File.Exists(DonationCacheJsonPath))
            {
                var raw = System.IO.File.ReadAllText(DonationCacheJsonPath);
                var parsed = JsonSerializer.Deserialize<DonationLocalCacheDto>(raw, JsonOpts);
                if (parsed != null)
                {
                    if (string.IsNullOrWhiteSpace(parsed.ClientId))
                        parsed.ClientId = "win_" + Guid.NewGuid().ToString("N")[..20];
                    return parsed;
                }
            }
        }
        catch {}
        var created = new DonationLocalCacheDto { ClientId = "win_" + Guid.NewGuid().ToString("N")[..20] };
        SaveDonationCache(created);
        return created;
    }

    public static void SaveDonationCache(DonationLocalCacheDto cache)
    {
        try
        {
            System.IO.Directory.CreateDirectory(DonationCacheDir);
            System.IO.File.WriteAllText(DonationCacheJsonPath, JsonSerializer.Serialize(cache, JsonOpts));
        }
        catch {}
    }

    public static void SaveCachedDonationQrPng(byte[] bytes)
    {
        try
        {
            System.IO.Directory.CreateDirectory(DonationCacheDir);
            System.IO.File.WriteAllBytes(DonationQrCachePath, bytes);
        }
        catch {}
    }

    public static byte[]? LoadCachedDonationQrPng()
    {
        try
        {
            if (System.IO.File.Exists(DonationQrCachePath))
            {
                var bytes = System.IO.File.ReadAllBytes(DonationQrCachePath);
                return bytes.Length > 0 ? bytes : null;
            }
        }
        catch {}
        return null;
    }

    public async Task<(bool Ok, DonationResponseDto? Data, string Message)> GetDonationAsync(string donationId)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, $"/api/donations/{Uri.EscapeDataString(donationId)}", authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, ExtractErrorInfo(body, (int)resp.StatusCode).ErrorMessage);
            return (true, JsonSerializer.Deserialize<DonationResponseDto>(body, JsonOpts), string.Empty);
        }
        catch (Exception ex) { return (false, null, ex.Message); }
    }

    public async Task<(bool Ok, DonationStatisticsDto? Data, string Message)> GetDonationStatisticsAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/donations/statistics", authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, ExtractErrorInfo(body, (int)resp.StatusCode).ErrorMessage);
            var parsed = JsonSerializer.Deserialize<DonationStatisticsResponseDto>(body, JsonOpts);
            return (parsed?.Statistics != null, parsed?.Statistics, parsed?.Statistics == null ? "Invalid statistics payload." : string.Empty);
        }
        catch (Exception ex) { return (false, null, ex.Message); }
    }

    public async Task<(bool Ok, string Message)> PairDeviceAsync(string code)
    {
        var clean = (code ?? string.Empty).Trim().Replace(" ", "").Replace("-", "").ToUpperInvariant();
        LogDiagnostic($"[Pairing] Validating pairing code (length={clean.Length})");

        if (string.IsNullOrEmpty(clean))
        {
            LogDiagnostic("[Pairing] Validation failed: empty pairing code.");
            return (false, "Pairing code cannot be empty.");
        }

        if (clean.Length < 6 || !clean.All(char.IsLetterOrDigit))
        {
            LogDiagnostic($"[Pairing] Validation failed: invalid format (length={clean.Length}).");
            return (false, "Pairing code must be at least 6 alphanumeric characters.");
        }

        var sw = Stopwatch.StartNew();
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/focus/pair",
                new
                {
                    pairing_code = clean,
                    code = clean,
                    device_name = Settings.DeviceName,
                    platform = "windows",
                    client_version = "4.0.16"
                },
                authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            sw.Stop();
            var body = await resp.Content.ReadAsStringAsync();
            LogDiagnostic($"[HTTP] <- POST /api/focus/pair status={(int)resp.StatusCode} latency={sw.ElapsedMilliseconds}ms");

            if (!resp.IsSuccessStatusCode)
            {
                var (errCode, errMsg) = ExtractErrorInfo(body, (int)resp.StatusCode);
                LogDiagnostic($"[Pairing] Failed HTTP {(int)resp.StatusCode} code={errCode} msg={errMsg}");
                return (false, errMsg);
            }

            using var doc = JsonDocument.Parse(body);
            if (doc.RootElement.ValueKind == JsonValueKind.Object &&
                doc.RootElement.TryGetProperty("device_token", out var tokEl) &&
                doc.RootElement.TryGetProperty("device_id", out var idEl) &&
                tokEl.ValueKind == JsonValueKind.String &&
                idEl.ValueKind == JsonValueKind.String)
            {
                var token = (tokEl.GetString() ?? string.Empty).Trim();
                var deviceId = (idEl.GetString() ?? string.Empty).Trim();
                if (!string.IsNullOrEmpty(token) && !string.IsNullOrEmpty(deviceId))
                {
                    Settings.DeviceToken = token;
                    Settings.DeviceId = deviceId;
                    Settings.Save();
                    LogDiagnostic($"[Pairing] Successfully paired device_id={deviceId}");
                    return (true, $"Paired device ({deviceId}).");
                }
            }

            LogDiagnostic("[Pairing] Malformed 200 response: missing device_token or device_id.");
            return (false, "Invalid pairing response: missing device_token or device_id.");
        }
        catch (JsonException)
        {
            LogDiagnostic("[Pairing] Malformed JSON in pairing response.");
            return (false, "Invalid pairing response: malformed JSON.");
        }
        catch (Exception ex)
        {
            sw.Stop();
            LogDiagnostic($"[Pairing] Network error after {sw.ElapsedMilliseconds}ms: {ex.Message}");
            return (false, $"Network error: {ex.Message}");
        }
    }

    public async Task<(bool Ok, PairSessionCreateResponse? Data, string Message)> CreatePairSessionAsync(string? deviceName = null, string platform = "windows")
    {
        try
        {
            var name = !string.IsNullOrWhiteSpace(deviceName) ? deviceName.Trim() : Settings.DeviceName;
            using var req = CreateRequest(HttpMethod.Post, "/api/focus/pair/session/create", new { device_name = name, platform = platform }, authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var raw = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
            {
                return (false, null, $"HTTP {(int)resp.StatusCode}");
            }
            var data = JsonSerializer.Deserialize<PairSessionCreateResponse>(raw, JsonOpts);
            return (data != null && data.Success, data, "Session created.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, PairSessionStatusResponse? Data, string Message)> GetPairSessionStatusAsync(string sessionId)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, $"/api/focus/pair/session/{Uri.EscapeDataString(sessionId)}", authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var raw = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
            {
                return (false, null, $"HTTP {(int)resp.StatusCode}");
            }
            var data = JsonSerializer.Deserialize<PairSessionStatusResponse>(raw, JsonOpts);
            if (data != null && data.Status == "approved" && !string.IsNullOrWhiteSpace(data.DeviceToken))
            {
                Settings.DeviceToken = data.DeviceToken;
                if (!string.IsNullOrWhiteSpace(data.DeviceId)) Settings.DeviceId = data.DeviceId;
                if (!string.IsNullOrWhiteSpace(data.DeviceName)) Settings.DeviceName = data.DeviceName;
                Settings.Save();
                LogDiagnostic($"[PairSession] Session approved! Saved token & deviceId={Settings.DeviceId}");
            }
            return (true, data, "Status retrieved.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> UnpairDeviceAsync()
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/focus/unpair",
                new { device_id = Settings.DeviceId ?? string.Empty });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            Settings.DeviceToken = null;
            Settings.DeviceId = null;
            Settings.Save();
            LogDiagnostic($"[Pairing] Device unpaired locally (server status={(int)resp.StatusCode}).");
            return (true, "Device unpaired locally.");
        }
        catch (Exception ex)
        {
            Settings.DeviceToken = null;
            Settings.DeviceId = null;
            Settings.Save();
            return (true, $"Unpaired locally ({ex.Message}).");
        }
    }

    public async Task<(bool Ok, string Message)> FetchNotesAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/notes");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();
            if (!resp.IsSuccessStatusCode)
            {
                if ((int)resp.StatusCode == 401)
                {
                    Settings.DeviceToken = null;
                    Settings.DeviceId = null;
                    Settings.Save();
                }
                var (_, errMsg) = ExtractErrorInfo(body, (int)resp.StatusCode);
                return (false, errMsg);
            }

            var parsed = JsonSerializer.Deserialize<NotesListResponse>(body);
            Notes = parsed?.AllNotes ?? new List<NoteItemDto>();
            return (true, $"Loaded {Notes.Count} notes.");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> CreateNoteAsync(string text, string color = "#FDE047", bool pinToStation = false)
    {
        var clean = (text ?? string.Empty).Trim();
        if (string.IsNullOrEmpty(clean))
            return (false, "Note content cannot be empty.");

        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/notes",
                new { text = clean, content = clean, color, pin_to_station = pinToStation });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();
            if (!resp.IsSuccessStatusCode)
            {
                var (_, errMsg) = ExtractErrorInfo(body, (int)resp.StatusCode);
                return (false, $"Create note failed ({errMsg})");
            }

            var parsed = JsonSerializer.Deserialize<NotesListResponse>(body);
            Notes = parsed?.AllNotes ?? new List<NoteItemDto>();
            return (true, "Sticky note created.");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    /// <summary>
    /// Authoritative note deletion: never mutates <see cref="Notes"/> before HTTP 200 confirmation,
    /// and properly clears <see cref="Notes"/> when the last note is deleted (<c>notes: []</c>).
    /// </summary>
    public async Task<(bool Ok, string Message)> DeleteNoteAsync(string noteId)
    {
        var cleanId = (noteId ?? string.Empty).Trim();
        if (string.IsNullOrEmpty(cleanId))
            return (false, "Note ID cannot be empty.");

        if (!_inFlightNoteDeletes.Add(cleanId))
            return (false, "Deletion already in progress for this note.");

        try
        {
            var encoded = Uri.EscapeDataString(cleanId);
            using var req = CreateRequest(HttpMethod.Delete, $"/api/app/control/notes/{encoded}");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();

            if (!resp.IsSuccessStatusCode)
            {
                if ((int)resp.StatusCode == 401)
                {
                    Settings.DeviceToken = null;
                    Settings.DeviceId = null;
                    Settings.Save();
                }
                var (errCode, errMsg) = ExtractErrorInfo(body, (int)resp.StatusCode);
                if (errCode == "insufficient_scope" && ErrorCodeMessages.TryGetValue(errCode, out var scopeMsg)) errMsg = scopeMsg;
                return (false, $"Delete failed ({errMsg})");
            }

            var parsed = JsonSerializer.Deserialize<NotesListResponse>(body);
            Notes = parsed?.AllNotes ?? new List<NoteItemDto>();
            return (true, "Sticky note deleted.");
        }
        catch (Exception ex)
        {
            return (false, $"Network error: {ex.Message}");
        }
        finally
        {
            _inFlightNoteDeletes.Remove(cleanId);
        }
    }

    public async Task<(bool Ok, string Message)> PinNoteAsync(string noteId)
    {
        var encoded = Uri.EscapeDataString((noteId ?? string.Empty).Trim());
        try
        {
            using var req = CreateRequest(HttpMethod.Post, $"/api/app/control/notes/{encoded}/pin", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (resp.IsSuccessStatusCode)
            {
                await FetchNotesAsync();
                return (true, "Pinned note to ESP32 OLED.");
            }
            return (false, $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> FetchCountdownsAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/countdowns");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();
            if (!resp.IsSuccessStatusCode)
                return (false, $"HTTP {(int)resp.StatusCode}");

            var parsed = JsonSerializer.Deserialize<CountdownsListResponse>(body);
            Countdowns = parsed?.AllCountdowns ?? new List<CountdownItemDto>();
            return (true, $"Loaded {Countdowns.Count} countdowns.");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> CreateCountdownAsync(string name, string targetDate)
    {
        var cleanName = (name ?? string.Empty).Trim();
        var cleanDate = (targetDate ?? string.Empty).Trim();
        if (string.IsNullOrEmpty(cleanName) || string.IsNullOrEmpty(cleanDate))
            return (false, "Countdown name and target date (YYYY-MM-DD) are required.");

        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/countdowns",
                new { name = cleanName, title = cleanName, target_date = cleanDate });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
                return (false, $"HTTP {(int)resp.StatusCode}");

            await FetchCountdownsAsync();
            return (true, $"Created countdown '{cleanName}'.");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> DeleteCountdownAsync(string countdownId)
    {
        var encoded = Uri.EscapeDataString((countdownId ?? string.Empty).Trim());
        try
        {
            using var req = CreateRequest(HttpMethod.Delete, $"/api/app/control/countdowns/{encoded}");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
                return (false, $"HTTP {(int)resp.StatusCode}");

            await FetchCountdownsAsync();
            return (true, "Deleted countdown.");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> FetchWeatherForecastAsync(string? city = null)
    {
        string path = "/api/app/control/weather/forecast";
        if (!string.IsNullOrWhiteSpace(city))
            path += $"?city={Uri.EscapeDataString(city.Trim())}";

        try
        {
            using var req = CreateRequest(HttpMethod.Get, path);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();
            if (!resp.IsSuccessStatusCode)
                return (false, $"HTTP {(int)resp.StatusCode}");

            var parsed = JsonSerializer.Deserialize<WeatherForecastResponse>(body);
            WeatherIntervals = parsed?.AllIntervals ?? new List<WeatherIntervalDto>();
            return (true, $"Loaded {WeatherIntervals.Count} forecast intervals.");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    private async Task<(bool Ok, string Message)> ParseAudioDispatchAsync(HttpResponseMessage resp, string okMessage, bool isStop = false)
    {
        if (!resp.IsSuccessStatusCode)
            return (false, $"HTTP {(int)resp.StatusCode}");

        try
        {
            string body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!string.IsNullOrWhiteSpace(body))
            {
                using var doc = JsonDocument.Parse(body);
                var root = doc.RootElement;
                string state = root.TryGetProperty("playback_state", out var ps) && ps.ValueKind == JsonValueKind.String ? (ps.GetString() ?? "") : "";
                bool ackFalse = root.TryGetProperty("ack_ok", out var ao) && ao.ValueKind == JsonValueKind.False;
                bool offline = root.TryGetProperty("station_online", out var so) && so.ValueKind == JsonValueKind.False;
                bool muted = !isStop && root.TryGetProperty("audio_muted", out var am) && am.ValueKind == JsonValueKind.True;
                if (state == "failed" || ackFalse || offline || muted)
                {
                    string err = root.TryGetProperty("error", out var er) && er.ValueKind == JsonValueKind.String
                        ? (er.GetString() ?? "")
                        : (root.TryGetProperty("ack_detail", out var ad) && ad.ValueKind == JsonValueKind.String ? (ad.GetString() ?? "") : "");
                    if (string.IsNullOrWhiteSpace(err))
                        err = offline ? "station_offline" : (muted ? "audio_muted" : "playback_failed");
                    return (false, Settings.Language == "vi" ? $"Lỗi phát âm thanh: {err}" : $"Audio playback failed: {err}");
                }
            }
        }
        catch
        {
            // Non-JSON or minimal mock body
        }
        return (true, okMessage);
    }

    public async Task<(bool Ok, string State, bool ExternalSpeaker, string Message)> GetAudioStatusAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/audio/status");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
                return (false, "failed", false, $"HTTP {(int)resp.StatusCode}");
            string body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            using var doc = JsonDocument.Parse(body);
            var root = doc.RootElement;
            string state = root.TryGetProperty("playback_state", out var ps) && ps.ValueKind == JsonValueKind.String ? (ps.GetString() ?? "stopped") : "stopped";
            bool extSpk = root.TryGetProperty("external_speaker", out var es) && es.ValueKind == JsonValueKind.True;
            string lastErr = root.TryGetProperty("last_error", out var le) && le.ValueKind == JsonValueKind.String ? (le.GetString() ?? "") : "";
            return (true, state, extSpk, lastErr);
        }
        catch (Exception ex)
        {
            return (false, "failed", false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> PlayMorseAsync(string pattern, int unitMs = 60, int freq = 1000)
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/morse/play",
                new { pattern, unit_ms = unitMs, freq });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? "Đang phát Morse trên trạm ESP32." : "Playing Morse on ESP32 audio.").ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> StopMorseAsync()
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/morse/stop",
                new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? "Đã dừng phát Morse." : "Morse playback stopped.", isStop: true).ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> PlayMelodyPresetAsync(string presetId)
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/melody/play",
                new { preset_id = presetId });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? "Đang phát nhạc trên ESP32." : "Playing melody on ESP32.").ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> PlayMelodyNotesAsync(string title, List<int[]> notes)
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/melody/play",
                new { title, notes });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? $"Đang phát '{title}' trên ESP32." : $"Playing '{title}' on ESP32.").ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> PlayMidiFileAsync(byte[] bytes, string filename)
    {
        try
        {
            string b64 = Convert.ToBase64String(bytes);
            string title = System.IO.Path.GetFileNameWithoutExtension(filename);
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/melody/play",
                new { midi_base64 = b64, filename, title });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? $"Đang phát file MIDI '{filename}' trên ESP32." : $"Playing MIDI '{filename}' on ESP32.").ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> StopMelodyAsync()
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/melody/stop",
                new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? "Đã dừng phát nhạc trên ESP32." : "Stopped melody playback.", isStop: true).ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public static readonly Dictionary<int, string> ClockStyleIdToCode = new()
    {
        [1] = "digital_classic",
        [2] = "digital_minimal",
        [3] = "digital_neon",
        [4] = "analog",
        [5] = "flip",
        [6] = "binary",
        [7] = "word"
    };

    public async Task<(bool Ok, string Message)> SwitchDisplayViewAsync(string view)
    {
        try
        {
            // Canonical route first. The legacy /switch-view route answers 405 on
            // production, and retrying only on 404 surfaced "HTTP 405" to the user.
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/display/view", new { view }, authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode && ((int)resp.StatusCode == 404 || (int)resp.StatusCode == 405))
            {
                using var reqFallback = CreateRequest(HttpMethod.Post, "/api/app/control/display/switch-view", new { view }, authenticated: false);
                using var respFallback = await _http.SendAsync(reqFallback).ConfigureAwait(false);
                return (respFallback.IsSuccessStatusCode, respFallback.IsSuccessStatusCode ? $"Switched display view to '{view}'." : $"HTTP {(int)respFallback.StatusCode}");
            }
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"Switched display view to '{view}'." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> SetClockStyleAsync(string styleCode, string? accentColor = null)
    {
        try
        {
            string code = string.IsNullOrWhiteSpace(styleCode) ? "digital_classic" : styleCode.Trim();
            object payload = !string.IsNullOrWhiteSpace(accentColor)
                ? new { style = code, accent_color = accentColor.Trim() }
                : new { style = code };

            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/clock-style", payload, authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"Clock style '{code}' activated." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public Task<(bool Ok, string Message)> SetClockStyleAsync(int style, string? accentColor = null)
    {
        string code = ClockStyleIdToCode.TryGetValue(style, out var mapped) ? mapped : "digital_classic";
        return SetClockStyleAsync(code, accentColor);
    }

    public async Task<(bool Ok, string Message)> SetClockAccentColorAsync(string accentColor, string? styleCode = null)
    {
        try
        {
            object payload = !string.IsNullOrWhiteSpace(styleCode)
                ? new { accent_color = accentColor.Trim(), style = styleCode.Trim() }
                : new { accent_color = accentColor.Trim() };

            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/clock-style", payload, authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"Clock accent color '{accentColor}' applied." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, DualDayTimetableData? Data, string Message)> GetTimetableTodayAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/timetable/today");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var raw = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
            {
                return (false, null, $"HTTP {(int)resp.StatusCode}");
            }
            var result = JsonSerializer.Deserialize<TimetableTodayResponse>(raw, JsonOpts);
            return (result != null && result.Success, result?.Data, "Loaded timetable.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> TriggerBuzzAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/alarm/buzz", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Triggered ESP32 buzzer." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> SetBrightnessAsync(int led)
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/app/control/lamp/dim",
                new { led = Math.Clamp(led, 0, 100) });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Updated LED brightness." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    /// <summary>
    /// Starts Focus Mode. <c>/api/focus/enable</c> only ever STARTS a session:
    /// stopping is backend-authoritative and must go through the math challenge
    /// (or the session timer). Sending <c>enabled: false</c> used to be ignored
    /// by the backend and created a brand new session instead, which re-locked
    /// the window right after a correct challenge answer.
    /// </summary>
    public async Task<(bool Ok, string Message)> SetFocusModeAsync(bool enabled, int durationMinutes = 25)
    {
        if (!enabled)
        {
            return (false, "Focus Mode can only be ended by solving the unlock challenge or waiting for the timer.");
        }

        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/focus/enable",
                new { duration_minutes = Math.Clamp(durationMinutes, 1, 300), source = "windows_app" });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (resp.IsSuccessStatusCode)
                return (true, "Focus Mode started.");

            string msg = await FailMessageAsync(resp).ConfigureAwait(false);
            return (false, msg);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    /// <summary>Reads the authoritative focus state from the backend.</summary>
    public async Task<(bool Ok, bool Active)> GetFocusStatusAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/focus/status");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
                return (false, false);
            string body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            return (true, FocusLockPolicy.IsFocusActive(body));
        }
        catch (Exception)
        {
            return (false, false);
        }
    }

    /// <summary>Asks the backend for a math challenge to unlock Focus Mode early.</summary>
    public async Task<(bool Ok, string ChallengeId, string Question, string Message)> RequestFocusChallengeAsync(
        bool forceNew = true)
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/focus/challenge",
                new { language = "vi", force_new = forceNew });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            string body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
                return (false, string.Empty, string.Empty, $"HTTP {(int)resp.StatusCode}");

            using var doc = JsonDocument.Parse(body);
            string id = ReadString(doc.RootElement, "challenge_id");
            string question = ReadString(doc.RootElement, "question");
            return (true, id, question, "Math challenge ready.");
        }
        catch (Exception ex)
        {
            return (false, string.Empty, string.Empty, ex.Message);
        }
    }

    /// <summary>Verifies the answer; a correct answer unlocks the session server-side.</summary>
    public async Task<(bool Ok, bool Correct, string NewId, string NewQuestion, string Message)> VerifyFocusChallengeAsync(
        string challengeId, int answer)
    {
        try
        {
            using var req = CreateRequest(
                HttpMethod.Post,
                "/api/focus/verify",
                new { challenge_id = challengeId, answer, language = "vi" });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            string body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode)
                return (false, false, string.Empty, string.Empty, $"HTTP {(int)resp.StatusCode}");

            using var doc = JsonDocument.Parse(body);
            bool correct = doc.RootElement.TryGetProperty("correct", out var c)
                && c.ValueKind == JsonValueKind.True;

            string newId = string.Empty;
            string newQuestion = string.Empty;
            if (doc.RootElement.TryGetProperty("new_challenge", out var next)
                && next.ValueKind == JsonValueKind.Object)
            {
                newId = ReadString(next, "challenge_id");
                newQuestion = ReadString(next, "question");
            }

            return (true, correct, newId, newQuestion,
                correct ? "Correct! Focus Mode unlocked." : "Incorrect answer.");
        }
        catch (Exception ex)
        {
            return (false, false, string.Empty, string.Empty, ex.Message);
        }
    }

    private static string ReadString(JsonElement root, string property)
    {
        if (root.TryGetProperty(property, out var value) && value.ValueKind == JsonValueKind.String)
            return value.GetString() ?? string.Empty;
        return string.Empty;
    }

    public async Task<(bool Ok, string Message)> TriggerBuzzAsync(int durationMs = 250)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/alarm/buzz", new { duration = Math.Clamp(durationMs, 10, 5000) });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? $"Đã phát âm thử trên trạm ({durationMs}ms)." : $"Station test tone played ({durationMs}ms).").ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> EmergencyStopAlarmAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/alarm/emergency-stop", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return await ParseAudioDispatchAsync(resp, Settings.Language == "vi" ? "Đã dừng toàn bộ âm thanh trạm." : "Station audio silenced.", isStop: true).ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> SetLampColorAsync(string hex)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/lamp/color", new { hex = hex.Trim() });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"Lamp color set to {hex}." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> SetLedAsync(string action)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/led", new { action });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"LED {action}." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> TurnLampOffAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/lamp/off", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Lamp turned off." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, List<AlarmItemDto> Alarms, string Message)> GetAlarmsAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/alarms");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();
            if (!resp.IsSuccessStatusCode)
                return (false, new List<AlarmItemDto>(), $"HTTP {(int)resp.StatusCode}");
            var res = JsonSerializer.Deserialize<AlarmsListResponse>(body);
            return (true, res?.Alarms ?? new List<AlarmItemDto>(), "Loaded alarms.");
        }
        catch (Exception ex)
        {
            return (false, new List<AlarmItemDto>(), ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> SaveAlarmAsync(string time, string label, List<int> repeatDays, int buzzerDuration = 250, string? alarmId = null)
    {
        try
        {
            var data = new
            {
                time,
                label,
                repeat_days = repeatDays,
                buzzer_duration = buzzerDuration,
                math_challenge = true
            };
            using var req = CreateRequest(alarmId != null ? HttpMethod.Put : HttpMethod.Post, alarmId != null ? $"/api/app/control/alarms/{Uri.EscapeDataString(alarmId)}" : "/api/app/control/alarms", data);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"Alarm {time} saved." : await FailMessageAsync(resp));
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> DeleteAlarmAsync(string alarmId)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Delete, $"/api/app/control/alarms/{Uri.EscapeDataString(alarmId)}");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Alarm deleted." : await FailMessageAsync(resp));
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> ToggleAlarmAsync(string alarmId, bool? enabled = null)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, $"/api/app/control/alarms/{alarmId}/toggle", enabled.HasValue ? new { enabled = enabled.Value } : new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Alarm toggled." : await FailMessageAsync(resp));
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, List<PairedDeviceItemDto> Devices, string Message)> GetPairedDevicesAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/focus/devices");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var body = await resp.Content.ReadAsStringAsync();
            if (!resp.IsSuccessStatusCode)
                return (false, new List<PairedDeviceItemDto>(), $"HTTP {(int)resp.StatusCode}");
            var res = JsonSerializer.Deserialize<DevicesListResponse>(body);
            return (true, res?.Devices ?? new List<PairedDeviceItemDto>(), "Loaded devices.");
        }
        catch (Exception ex)
        {
            return (false, new List<PairedDeviceItemDto>(), ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> RenameDeviceAsync(string deviceId, string newName)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, $"/api/focus/devices/{deviceId}/rename", new { name = newName });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? $"Device renamed to {newName}." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> UnpairSpecificDeviceAsync(string deviceId)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/focus/unpair", new { device_id = deviceId });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (deviceId == Settings.DeviceId)
            {
                Settings.DeviceToken = null;
                Settings.DeviceId = null;
                Settings.Save();
            }
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Device unlinked." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<string?> GetSelectedDisplayDeviceAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/device/selected");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return null;
            var body = await resp.Content.ReadAsStringAsync();
            using var doc = JsonDocument.Parse(body);
            return doc.RootElement.TryGetProperty("selected_device_id", out var p) ? p.GetString() : null;
        }
        catch
        {
            return null;
        }
    }

    public async Task<(bool Ok, string Message)> SetSelectedDisplayDeviceAsync(string deviceId)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/device/selected", new { device_id = deviceId });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "Selected display device updated." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public sealed record LocalTelemetry(double Cpu, double Ram, int Battery);

    /// <summary>Reads this Windows machine's real CPU/RAM/battery values.</summary>
    public async Task<LocalTelemetry> GetLocalTelemetryAsync()
    {
        try
        {
            double ramPct = 0.0;
            var memory = new MemoryStatusEx { Length = (uint)Marshal.SizeOf<MemoryStatusEx>() };
            if (GlobalMemoryStatusEx(ref memory) && memory.TotalPhysicalMemory > 0)
            {
                ramPct = Math.Clamp(
                    (double)(memory.TotalPhysicalMemory - memory.AvailablePhysicalMemory)
                        / memory.TotalPhysicalMemory * 100.0,
                    0.0,
                    100.0);
            }

            double cpu = ReadCpuPercent();
            int battery = ReadBatteryPercent();

            return new LocalTelemetry(cpu, ramPct, battery);
        }
        catch
        {
            return new LocalTelemetry(0.0, 0.0, 100);
        }
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    private struct MemoryStatusEx
    {
        public uint Length;
        public uint MemoryLoad;
        public ulong TotalPhysicalMemory;
        public ulong AvailablePhysicalMemory;
        public ulong TotalPageFile;
        public ulong AvailablePageFile;
        public ulong TotalVirtualMemory;
        public ulong AvailableVirtualMemory;
        public ulong AvailableExtendedVirtualMemory;
    }

    [DllImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool GlobalMemoryStatusEx(ref MemoryStatusEx status);

    private static ulong _prevIdle, _prevKernel, _prevUser;
    private static bool _hasCpuSample;
    private static readonly object CpuLock = new();

    [StructLayout(LayoutKind.Sequential)]
    private struct FileTime
    {
        public uint Low;
        public uint High;
        public ulong Value => ((ulong)High << 32) | Low;
    }

    [DllImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool GetSystemTimes(out FileTime idle, out FileTime kernel, out FileTime user);

    [StructLayout(LayoutKind.Sequential)]
    private struct SystemPowerStatus
    {
        public byte ACLineStatus;
        public byte BatteryFlag;
        public byte BatteryLifePercent;
        public byte SystemStatusFlag;
        public uint BatteryLifeTime;
        public uint BatteryFullLifeTime;
    }

    [DllImport("kernel32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool GetSystemPowerStatus(out SystemPowerStatus status);

    /// <summary>Real machine-wide CPU usage via GetSystemTimes deltas (0-100).</summary>
    private static double ReadCpuPercent()
    {
        try
        {
            if (!GetSystemTimes(out var idle, out var kernel, out var user)) return 0.0;
            lock (CpuLock)
            {
                ulong i = idle.Value, k = kernel.Value, u = user.Value;
                if (!_hasCpuSample)
                {
                    _prevIdle = i; _prevKernel = k; _prevUser = u;
                    _hasCpuSample = true;
                    return 0.0;
                }
                ulong idleDelta = i - _prevIdle;
                ulong totalDelta = (k - _prevKernel) + (u - _prevUser);
                _prevIdle = i; _prevKernel = k; _prevUser = u;
                if (totalDelta == 0) return 0.0;
                return Math.Clamp(100.0 * (totalDelta - Math.Min(idleDelta, totalDelta)) / totalDelta, 0.0, 100.0);
            }
        }
        catch
        {
            return 0.0;
        }
    }

    /// <summary>Battery percentage, or -1 when the machine has no battery.</summary>
    private static int ReadBatteryPercent()
    {
        try
        {
            if (GetSystemPowerStatus(out var status) && status.BatteryLifePercent != 255)
            {
                return status.BatteryLifePercent;
            }
        }
        catch {}
        // Desktop without a battery: report "unknown" rather than a fake 100%.
        return -1;
    }

    public async Task ReportTelemetryAsync(double cpu, double ram, int battery)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/telemetry", new
            {
                cpu = Math.Clamp(cpu, 0.0, 100.0),
                ram_pct = Math.Clamp(ram, 0.0, 100.0),
                // -1 means "no battery reported"; send 0 so the backend/ESP32
                // never display an impossible negative percentage.
                battery = Math.Clamp(battery < 0 ? 0 : battery, 0, 100),
                device_id = Settings.DeviceId ?? "win_workstation",
                device_name = Settings.DeviceName ?? "Windows PC",
                timestamp = DateTimeOffset.UtcNow.ToUnixTimeSeconds()
            });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
        }
        catch {}
    }

    public async Task<StationStatusData?> GetStationStatusAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/status");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return null;
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            using var doc = JsonDocument.Parse(json);
            if (doc.RootElement.TryGetProperty("data", out var dataEl))
            {
                return JsonSerializer.Deserialize<StationStatusData>(dataEl.GetRawText(), JsonOpts);
            }
        }
        catch {}
        return null;
    }

    public async Task<(bool Ok, string Quote, string Author)> GenerateQuoteAsync(string topic = "học tập và kiên trì", int limit = 75, bool pin = false)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/quote/generate", new { topic = topic, limit = limit, pin = pin });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, "", "");
            var body = await resp.Content.ReadAsStringAsync();
            using var doc = JsonDocument.Parse(body);
            var q = doc.RootElement.TryGetProperty("quote", out var qProp) ? qProp.GetString() ?? "" : "";
            var a = doc.RootElement.TryGetProperty("author", out var aProp) ? aProp.GetString() ?? "Groq AI" : "Groq AI";
            return (true, q, a);
        }
        catch
        {
            return (false, "", "");
        }
    }

    /// <summary>Gets the ESP32 clock/OLED display language ("vi" or "en") from backend.</summary>
    public async Task<string?> GetClockLanguageAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/clock-style", authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return null;
            string body = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            using var doc = JsonDocument.Parse(body);
            var root = doc.RootElement.TryGetProperty("data", out var dataEl) && dataEl.ValueKind == JsonValueKind.Object
                ? dataEl
                : doc.RootElement;
            string lang = ReadString(root, "language").Trim().ToLowerInvariant();
            return (lang == "en" || lang == "vi") ? lang : null;
        }
        catch
        {
            return null;
        }
    }

    /// <summary>Sets the ESP32 clock/OLED display language ("vi" or "en").</summary>
    public async Task<(bool Ok, string Message)> SetClockLanguageAsync(string language)
    {
        try
        {
            string lang = string.Equals(language, "en", StringComparison.OrdinalIgnoreCase) ? "en" : "vi";
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/clock-style",
                new { language = lang }, authenticated: false);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode
                ? (lang == "en" ? "ESP32 display language: English." : "ESP32 display language: Tiếng Việt.")
                : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> SetEsp32ThemeAsync(string mode, string start = "22:00", string end = "06:00")
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/settings", new
            {
                darkmode_mode = mode,
                darkmode_start = start,
                darkmode_end = end
            });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "ESP32 display appearance updated." : $"HTTP {(int)resp.StatusCode}");
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }

    public async Task<SpotifyStatusDto?> GetSpotifyStatusAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/spotify/status");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return null;
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            using var doc = JsonDocument.Parse(json);
            if (doc.RootElement.ValueKind == JsonValueKind.Object &&
                doc.RootElement.TryGetProperty("data", out var dataEl) &&
                dataEl.ValueKind == JsonValueKind.Object)
            {
                return JsonSerializer.Deserialize<SpotifyStatusDto>(dataEl.GetRawText(), JsonOpts);
            }
            return JsonSerializer.Deserialize<SpotifyStatusDto>(json, JsonOpts);
        }
        catch
        {
            return null;
        }
    }

    public async Task<bool> ControlSpotifyPlaybackAsync(string command)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/spotify/playback", new { command = command });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return resp.IsSuccessStatusCode;
        }
        catch
        {
            return false;
        }
    }

    public async Task<bool> SetSpotifyVolumeAsync(int volume)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/spotify/volume", new { volume = Math.Clamp(volume, 0, 100) });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            return resp.IsSuccessStatusCode;
        }
        catch
        {
            return false;
        }
    }

    public async Task<(bool Ok, CalendarStatusDto? Data, string Message)> GetCalendarStatusAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/calendar/status");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, $"HTTP {(int)resp.StatusCode}");
            var dto = JsonSerializer.Deserialize<CalendarStatusDto>(json, JsonOpts);
            return (dto != null, dto, "OK");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, CalendarStatusDto? Data, string Message)> SyncCalendarAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/calendar/sync", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, $"HTTP {(int)resp.StatusCode}");
            var dto = JsonSerializer.Deserialize<CalendarStatusDto>(json, JsonOpts);
            return (dto != null, dto, "Calendar synced.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, CalendarStatusDto? Data, string Message)> UpdateCalendarConfigAsync(
        string? icalUrl = null,
        string? googleClientId = null,
        string? googleClientSecret = null,
        string? googleRedirectUri = null,
        string? selectedCalendarId = null)
    {
        try
        {
            var body = new Dictionary<string, object>();
            if (icalUrl != null) body["ical_url"] = icalUrl;
            if (googleClientId != null) body["google_client_id"] = googleClientId;
            if (googleClientSecret != null) body["google_client_secret"] = googleClientSecret;
            if (googleRedirectUri != null) body["google_redirect_uri"] = googleRedirectUri;
            if (selectedCalendarId != null) body["selected_calendar_id"] = selectedCalendarId;

            using var req = CreateRequest(HttpMethod.Post, "/api/app/calendar/config", body);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, $"HTTP {(int)resp.StatusCode}: {json}");
            var dto = JsonSerializer.Deserialize<CalendarStatusDto>(json, JsonOpts);
            return (dto != null, dto, "Saved calendar config.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, string? AuthUrl, string Message)> StartCalendarOAuthAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/calendar/oauth/start", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, json);
            using var doc = JsonDocument.Parse(json);
            var url = doc.RootElement.TryGetProperty("auth_url", out var u) ? u.GetString() : null;
            return (!string.IsNullOrEmpty(url), url, "OK");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, CalendarStatusDto? Data, string Message)> DisconnectCalendarOAuthAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/calendar/oauth/disconnect", new { });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, $"HTTP {(int)resp.StatusCode}");
            var dto = JsonSerializer.Deserialize<CalendarStatusDto>(json, JsonOpts);
            return (dto != null, dto, "Disconnected.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, CalendarStatusDto? Data, string Message)> CreateCalendarEventAsync(
        string title, string dateStr, string startTime, string endTime, bool allDay, string location)
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Post, "/api/app/calendar/events", new
            {
                title = title,
                date = dateStr,
                start_time = startTime,
                end_time = endTime,
                all_day = allDay,
                location = location
            });
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, json);
            var dto = JsonSerializer.Deserialize<CalendarStatusDto>(json, JsonOpts);
            return (dto != null, dto, "Event created.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, CalendarStatusDto? Data, string Message)> DeleteCalendarEventAsync(string eventId, string? calendarId = null)
    {
        try
        {
            var q = string.IsNullOrEmpty(calendarId) ? "" : $"?calendar_id={Uri.EscapeDataString(calendarId)}";
            using var req = CreateRequest(HttpMethod.Delete, $"/api/app/calendar/events/{Uri.EscapeDataString(eventId)}{q}");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, json);
            var dto = JsonSerializer.Deserialize<CalendarStatusDto>(json, JsonOpts);
            return (dto != null, dto, "Event deleted.");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    /// <summary>(#396, #397) Checks GitHub Releases for a newer DeskFlow version.</summary>
    public async Task<(bool UpdateAvailable, string LatestVersion, string Url)> CheckForUpdatesAsync()
    {
        try
        {
            using var req = new HttpRequestMessage(HttpMethod.Get, "https://api.github.com/repos/HenryYT13/deskflow-app/releases/latest");
            req.Headers.UserAgent.ParseAdd("DeskFlow-Windows/4.0.1");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, "4.0.1", "");
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            using var doc = JsonDocument.Parse(json);
            var tag = doc.RootElement.TryGetProperty("tag_name", out var t) ? (t.GetString() ?? "").TrimStart('v') : "4.0.1";
            var url = doc.RootElement.TryGetProperty("html_url", out var u) ? (u.GetString() ?? "") : "";
            return (!string.IsNullOrEmpty(tag) && tag != "4.0.1", string.IsNullOrEmpty(tag) ? "4.0.1" : tag, url);
        }
        catch (Exception)
        {
            return (false, "4.0.1", "");
        }
    }

    public async Task<(bool Ok, OtaStatusDto? Status, string Message)> GetOtaStatusAsync()
    {
        try
        {
            using var req = CreateRequest(HttpMethod.Get, "/api/app/control/ota/status");
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, json);
            var env = JsonSerializer.Deserialize<OtaStatusEnvelopeDto>(json, JsonOpts);
            return (env?.Data != null, env?.Data, env?.Data != null ? "OK" : "Empty OTA status");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, OtaCheckUpdateResponseDto? Data, string Message)> CheckOtaUpdateAsync(bool autoPull = true, bool autoFlash = false, bool force = false, string? variant = null)
    {
        try
        {
            var payload = new Dictionary<string, object?>
            {
                ["auto_pull"] = autoPull,
                ["auto_flash"] = autoFlash,
                ["force"] = force,
            };
            if (!string.IsNullOrWhiteSpace(variant)) payload["variant"] = variant;
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/ota/check-update", payload);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            if (!resp.IsSuccessStatusCode) return (false, null, json);
            var dto = JsonSerializer.Deserialize<OtaCheckUpdateResponseDto>(json, JsonOpts);
            return (dto != null && dto.Success, dto, "OK");
        }
        catch (Exception ex)
        {
            return (false, null, ex.Message);
        }
    }

    public async Task<(bool Ok, string Message)> FlashOtaFirmwareAsync(string? variant = null)
    {
        try
        {
            var payload = new Dictionary<string, object?>();
            if (!string.IsNullOrWhiteSpace(variant)) payload["variant"] = variant;
            using var req = CreateRequest(HttpMethod.Post, "/api/app/control/ota/flash", payload);
            using var resp = await _http.SendAsync(req).ConfigureAwait(false);
            var json = await resp.Content.ReadAsStringAsync().ConfigureAwait(false);
            return (resp.IsSuccessStatusCode, resp.IsSuccessStatusCode ? "OTA flash dispatched" : json);
        }
        catch (Exception ex)
        {
            return (false, ex.Message);
        }
    }
}
