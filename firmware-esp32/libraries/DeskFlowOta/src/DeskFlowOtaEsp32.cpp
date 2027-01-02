#include "DeskFlowOtaEsp32.h"
#include "DeskFlowOtaTrustStore.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <array>
#include <atomic>
#include <cstring>
#include <ctime>
#include <esp_rom_crc.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <memory>
#include <nvs.h>
#include <sdkconfig.h>
#include <string>

#ifdef CONFIG_APP_ROLLBACK_ENABLE
extern "C" bool verifyRollbackLater() { return true; }
#endif

namespace deskflow::ota {
namespace {

constexpr char stateNamespace[] = "deskflow-ota";
constexpr char stateKey[] = "floor";
constexpr char recordMagic[] = "DFO1";
constexpr char fixedOtaOrigin[] = "https://df.api.thetechdude.io.vn";
using Record = std::array<uint8_t, 18>;

void store(uint8_t* dest, uint32_t value, size_t count) {
  for (size_t i = 0; i < count; ++i) dest[i] = static_cast<uint8_t>(value >> (8 * i));
}

uint32_t read(const uint8_t* src, size_t count) {
  uint32_t value = 0;
  for (size_t i = 0; i < count; ++i) value |= uint32_t(src[i]) << (8 * i);
  return value;
}

Record encode(const Floor& floor) {
  Record record;
  std::memcpy(record.data(), recordMagic, 4);
  store(record.data() + 4, floor.version.major, 2);
  store(record.data() + 6, floor.version.minor, 2);
  store(record.data() + 8, floor.version.patch, 2);
  store(record.data() + 10, floor.security, 4);
  store(record.data() + 14, esp_rom_crc32_le(0, record.data(), 14), 4);
  return record;
}

bool isValidVariantToken(const char* variant) {
  if (!variant || !variant[0]) return false;
  for (size_t i = 0; variant[i] != '\0'; ++i) {
    const char c = variant[i];
    const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    if (!ok || i >= 40) return false;
  }
  return true;
}

#if CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
class FixedOriginHttpsDownload final : public Download {
 public:
  explicit FixedOriginHttpsDownload(const char* variant) {
    url = String(fixedOtaOrigin) + "/api/app/control/ota/firmware.bin?variant=" + String(variant);
  }
  ~FixedOriginHttpsDownload() override { close(); }

  bool open(uint32_t expectedBytes) override {
    close();
    expected = expectedBytes;
    received = 0;
    client.useBuiltinCACertBundle();
    client.setHandshakeTimeout(10);
    client.setTimeout(15);
    http.setConnectTimeout(8000);
    http.setTimeout(15000);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    if (!http.begin(client, url)) return false;
    http.addHeader("Accept-Encoding", "identity");
    const int code = http.GET();
    if (code != 200) {
      close();
      return false;
    }
    const int contentLen = http.getSize();
    if (contentLen <= 0 || static_cast<uint32_t>(contentLen) != expected) {
      close();
      return false;
    }
    stream = http.getStreamPtr();
    if (!stream) {
      close();
      return false;
    }
    opened = true;
    return true;
  }

  int read(uint8_t* data, size_t capacity) override {
    if (!opened || !stream) return -1;
    if (received >= expected) {
      // Confirm no trailing unexpected bytes exist beyond declared Content-Length.
      return stream->available() > 0 ? -1 : 0;
    }
    const unsigned long deadline = millis() + 15000UL;
    while (stream->available() == 0) {
      if (!http.connected() || millis() >= deadline) return -1;
      delay(2);
    }
    const size_t avail = static_cast<size_t>(stream->available());
    const size_t toRead = avail < capacity ? avail : capacity;
    const int n = stream->readBytes(data, toRead);
    if (n <= 0) return -1;
    received += static_cast<uint32_t>(n);
    return n;
  }

 private:
  void close() {
    if (opened) {
      http.end();
      opened = false;
      stream = nullptr;
    }
  }

  String url;
  WiFiClientSecure client;
  HTTPClient http;
  NetworkClient* stream = nullptr;
  uint32_t expected = 0;
  uint32_t received = 0;
  bool opened = false;
};

bool fetchSignedManifest(const char* variant, std::string& outManifest) {
  outManifest.clear();
  auto client = std::make_unique<WiFiClientSecure>();
  auto http = std::make_unique<HTTPClient>();
  if (!client || !http) return false;
  client->useBuiltinCACertBundle();
  client->setHandshakeTimeout(8);
  client->setTimeout(10);
  http->setConnectTimeout(8000);
  http->setTimeout(10000);
  http->setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  const String url = String(fixedOtaOrigin) + "/api/app/control/ota/manifest?variant=" + String(variant);
  if (!http->begin(*client, url)) return false;
  http->addHeader("Accept", "text/plain");
  http->addHeader("Accept-Encoding", "identity");
  const int code = http->GET();
  if (code != 200) {
    http->end();
    return false;
  }
  const int len = http->getSize();
  if (len <= 0 || static_cast<size_t>(len) > manifestLimit) {
    http->end();
    return false;
  }
  NetworkClient* stream = http->getStreamPtr();
  if (!stream) {
    http->end();
    return false;
  }
  outManifest.resize(static_cast<size_t>(len));
  size_t got = 0;
  const unsigned long deadline = millis() + 8000UL;
  while (got < static_cast<size_t>(len)) {
    if (stream->available() > 0) {
      const int n = stream->readBytes(reinterpret_cast<uint8_t*>(&outManifest[got]),
                                      static_cast<size_t>(len) - got);
      if (n <= 0) break;
      got += static_cast<size_t>(n);
    } else {
      if (!http->connected() || millis() >= deadline) break;
      delay(2);
    }
  }
  http->end();
  if (got != static_cast<size_t>(len)) {
    outManifest.clear();
    return false;
  }
  return true;
}

struct OtaWorkerCtx {
  Target target = Target::s3;
  const char* variant = nullptr;
  Version running{};
  uint32_t baselineSecurityVersion = 1;
  uint32_t epoch = 0;
  std::atomic<uint32_t> packedProgress{0};
  std::atomic<bool> progressDirty{false};
  std::atomic<bool> done{false};
  Result result = Result::state;
  const char* status = "failed:verification_unavailable";
};

void otaWorkerProgress(Stage stage, uint8_t percent, void* ctxPtr) {
  auto* ctx = static_cast<OtaWorkerCtx*>(ctxPtr);
  if (!ctx) return;
  const uint32_t packed = (static_cast<uint32_t>(static_cast<uint8_t>(stage)) << 8) |
                          static_cast<uint32_t>(percent);
  ctx->packedProgress.store(packed, std::memory_order_relaxed);
  ctx->progressDirty.store(true, std::memory_order_release);
}

void otaWorkerTaskFn(void* arg) {
  auto* ctx = static_cast<OtaWorkerCtx*>(arg);
  if (ctx) {
    NvsVersionState::seedIfMissing({ctx->running, ctx->baselineSecurityVersion});
    std::string manifestWire;
    if (!fetchSignedManifest(ctx->variant, manifestWire)) {
      ctx->status = "failed:manifest_unavailable";
      ctx->result = Result::download;
    } else {
      auto download = std::make_unique<FixedOriginHttpsDownload>(ctx->variant);
      EspSlot slot;
      NvsVersionState state;
      if (!download) {
        ctx->status = "failed:out_of_memory";
        ctx->result = Result::download;
      } else {
        ctx->result = install(
            manifestWire,
            ctx->target,
            ctx->running,
            ctx->epoch,
            kDeskFlowOtaTrustedKeys,
            kDeskFlowOtaTrustedKeyCount,
            *download,
            slot,
            state,
            &otaWorkerProgress,
            ctx);
        ctx->status = resultStatusCode(ctx->result);
      }
    }
    ctx->done.store(true, std::memory_order_release);
  }
  vTaskDelete(nullptr);
}

struct OtaRefreshCtx {
  const char* variant = nullptr;
  std::atomic<bool> done{false};
  bool ok = false;
};

void otaRefreshTaskFn(void* arg) {
  auto* ctx = static_cast<OtaRefreshCtx*>(arg);
  if (ctx) {
    auto client = std::make_unique<WiFiClientSecure>();
    auto http = std::make_unique<HTTPClient>();
    if (client && http) {
      client->useBuiltinCACertBundle();
      client->setHandshakeTimeout(8);
      client->setTimeout(12);
      http->setConnectTimeout(8000);
      http->setTimeout(15000);
      http->setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
      const String url = String(fixedOtaOrigin) + "/api/app/station/ota-trigger?variant=" + String(ctx->variant);
      if (http->begin(*client, url)) {
        http->addHeader("Accept", "application/json");
        const int code = http->POST("");
        http->end();
        ctx->ok = (code >= 200 && code < 300);
      }
    }
    ctx->done.store(true, std::memory_order_release);
  }
  vTaskDelete(nullptr);
}
#endif

} // namespace

EspSlot::EspSlot() {
  const auto* running = esp_ota_get_running_partition();
  const auto* boot = esp_ota_get_boot_partition();
  if (!running || !boot || running->address != boot->address) return;
  const auto* next = esp_ota_get_next_update_partition(running);
  if (next && next->address != running->address) partition = next;
}

EspSlot::~EspSlot() { abort(); }

size_t EspSlot::capacity() const { return partition ? partition->size : 0; }

bool EspSlot::begin(uint32_t size) {
  if (writing || !partition || size > capacity()) return false;
  ready = false;
  // Erase as writes progress so a large S3 slot erase does not monopolize flash.
  writing = esp_ota_begin(partition, OTA_WITH_SEQUENTIAL_WRITES, &handle) == ESP_OK;
  return writing;
}

bool EspSlot::write(const uint8_t* data, size_t size) {
  return writing && esp_ota_write(handle, data, size) == ESP_OK;
}

bool EspSlot::finish() {
  if (!writing) return false;
  writing = false;
  ready = esp_ota_end(handle) == ESP_OK;
  return ready;
}

void EspSlot::abort() {
  if (writing) {
    esp_ota_abort(handle);
    writing = false;
  }
}

bool EspSlot::activate() {
  if (!ready) return false;
  ready = false;
  return esp_ota_set_boot_partition(partition) == ESP_OK;
}

bool NvsVersionState::load(Floor& floor) {
  nvs_handle_t handle;
  if (nvs_open(stateNamespace, NVS_READONLY, &handle) != ESP_OK) return false;
  Record record;
  size_t size = record.size();
  const auto result = nvs_get_blob(handle, stateKey, record.data(), &size);
  nvs_close(handle);
  if (result != ESP_OK || size != record.size() || std::memcmp(record.data(), recordMagic, 4) != 0 ||
      read(record.data() + 14, 4) != esp_rom_crc32_le(0, record.data(), 14)) return false;
  floor = {{static_cast<uint16_t>(read(record.data() + 4, 2)),
            static_cast<uint16_t>(read(record.data() + 6, 2)),
            static_cast<uint16_t>(read(record.data() + 8, 2))}, read(record.data() + 10, 4)};
  return floor.security > 0;
}

bool NvsVersionState::commit(const Floor& floor) {
  Floor previous;
  if (!load(previous) || floor.security <= previous.security) return false;
  nvs_handle_t handle;
  if (nvs_open(stateNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
  const auto record = encode(floor);
  const bool ok = nvs_set_blob(handle, stateKey, record.data(), record.size()) == ESP_OK &&
                  nvs_commit(handle) == ESP_OK;
  nvs_close(handle);
  return ok;
}

bool NvsVersionState::seedIfMissing(const Floor& baseline) {
  if (baseline.security == 0) return false;
  nvs_handle_t handle;
  if (nvs_open(stateNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
  Record existing;
  size_t size = existing.size();
  const esp_err_t err = nvs_get_blob(handle, stateKey, existing.data(), &size);
  if (err == ESP_ERR_NVS_NOT_FOUND) {
    const auto record = encode(baseline);
    const bool ok = nvs_set_blob(handle, stateKey, record.data(), record.size()) == ESP_OK &&
                    nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
  }
  nvs_close(handle);
  // Existing record present (valid or corrupt) — never overwrite.
  return err == ESP_OK;
}

const char* resultStatusCode(Result result) {
  switch (result) {
    case Result::ok: return "applied";
    case Result::malformed: return "failed:manifest_malformed";
    case Result::unknownKey: return "failed:unknown_key";
    case Result::revokedKey: return "failed:revoked_key";
    case Result::signature: return "failed:signature";
    case Result::time: return "failed:time";
    case Result::target: return "failed:target";
    case Result::version: return "failed:version_rollback";
    case Result::state: return "failed:floor_state";
    case Result::capacity: return "failed:partition_capacity";
    case Result::contentLength: return "failed:content_length";
    case Result::image: return "failed:invalid_image";
    case Result::download: return "failed:download";
    case Result::hash: return "failed:sha256_mismatch";
    case Result::flash: return "failed:flash_write";
    case Result::activation: return "failed:activation";
  }
  return "failed:unknown";
}

const char* stageName(Stage stage) {
  switch (stage) {
    case Stage::checking:    return "checking";
    case Stage::downloading: return "downloading";
    case Stage::verifying:   return "verifying";
    case Stage::installing:  return "installing";
    case Stage::rebooting:   return "rebooting";
    case Stage::failed:      return "failed";
  }
  return "unknown";
}

bool requestBackendOtaRefresh(const char* variant) {
#if !CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
  (void)variant;
  return false;
#else
  if (!isValidVariantToken(variant)) return false;
  auto ctx = std::make_unique<OtaRefreshCtx>();
  if (!ctx) return false;
  ctx->variant = variant;
  constexpr uint32_t kRefreshStackBytes = 12288;
  TaskHandle_t taskHandle = nullptr;
  if (xTaskCreate(&otaRefreshTaskFn, "df_ota_ref", kRefreshStackBytes, ctx.get(), 1, &taskHandle) != pdPASS) {
    return false;
  }
  while (!ctx->done.load(std::memory_order_acquire)) {
    delay(20);
  }
  return ctx->ok;
#endif
}

Result executeSignedHttpsOta(Target target,
                             const char* variant,
                             const char* runningVersionStr,
                             uint32_t baselineSecurityVersion,
                             const char*& outStatus,
                             ProgressCallback progress,
                             void* progressCtx) {
  outStatus = "failed:verification_unavailable";
  if (progress) progress(Stage::checking, 0, progressCtx);
#if !CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
  (void)target;
  (void)variant;
  (void)runningVersionStr;
  (void)baselineSecurityVersion;
  return Result::state;
#else
  if (!isValidVariantToken(variant) || !runningVersionStr) {
    outStatus = "failed:invalid_variant";
    return Result::target;
  }
  Version running{};
  if (!parseVersion(runningVersionStr, running)) {
    outStatus = "failed:invalid_running_version";
    return Result::version;
  }
  const time_t epoch = std::time(nullptr);
  if (epoch < static_cast<time_t>(earliestTime)) {
    outStatus = "failed:time_unsynced";
    return Result::time;
  }

  // Run HTTPS TLS handshakes, ECDSA P-256 verification, and flash writes on a
  // dedicated worker task with a 16 KB stack so loopTask (8 KB stack) never
  // overflows during mbedTLS handshake or signature verification.
  auto ctx = std::make_unique<OtaWorkerCtx>();
  if (!ctx) {
    outStatus = "failed:out_of_memory";
    return Result::download;
  }
  ctx->target = target;
  ctx->variant = variant;
  ctx->running = running;
  ctx->baselineSecurityVersion = baselineSecurityVersion;
  ctx->epoch = static_cast<uint32_t>(epoch);

#if defined(CONFIG_IDF_TARGET_ESP32S3)
  constexpr uint32_t kOtaWorkerStackBytes = 16384;
#else
  constexpr uint32_t kOtaWorkerStackBytes = 12288;
#endif
  TaskHandle_t taskHandle = nullptr;
  if (xTaskCreate(&otaWorkerTaskFn, "df_ota_work", kOtaWorkerStackBytes, ctx.get(), 2, &taskHandle) != pdPASS) {
    outStatus = "failed:ota_task_alloc";
    return Result::download;
  }

  uint32_t lastDispatched = 0xFFFFFFFFu;
  while (!ctx->done.load(std::memory_order_acquire)) {
    if (ctx->progressDirty.exchange(false, std::memory_order_acq_rel)) {
      const uint32_t packed = ctx->packedProgress.load(std::memory_order_relaxed);
      if (packed != lastDispatched && progress) {
        lastDispatched = packed;
        const Stage st = static_cast<Stage>((packed >> 8) & 0xFFu);
        const uint8_t pct = static_cast<uint8_t>(packed & 0xFFu);
        progress(st, pct, progressCtx);
      }
    }
    delay(25);
  }
  if (ctx->progressDirty.exchange(false, std::memory_order_acq_rel)) {
    const uint32_t packed = ctx->packedProgress.load(std::memory_order_relaxed);
    if (packed != lastDispatched && progress) {
      const Stage st = static_cast<Stage>((packed >> 8) & 0xFFu);
      const uint8_t pct = static_cast<uint8_t>(packed & 0xFFu);
      progress(st, pct, progressCtx);
    }
  }
  outStatus = ctx->status;
  return ctx->result;
#endif
}

bool confirmBoot(bool healthy) {
#ifdef CONFIG_APP_ROLLBACK_ENABLE
  const auto* running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  if (esp_ota_get_state_partition(running, &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY) {
    if (!healthy) return esp_ota_mark_app_invalid_rollback_and_reboot() == ESP_OK;
    return esp_ota_mark_app_valid_cancel_rollback() == ESP_OK;
  }
#else
  (void)healthy;
#endif
  return true;
}

} // namespace deskflow::ota
