#ifndef DESKFLOW_OTA_ESP32_H
#define DESKFLOW_OTA_ESP32_H

#include "DeskFlowOta.h"
#include <esp_ota_ops.h>

namespace deskflow::ota {

class EspSlot final : public Slot {
 public:
  EspSlot();
  ~EspSlot() override;
  EspSlot(const EspSlot&) = delete;
  EspSlot& operator=(const EspSlot&) = delete;

  size_t capacity() const override;
  bool begin(uint32_t size) override;
  bool write(const uint8_t* data, size_t size) override;
  bool finish() override;
  void abort() override;
  bool activate() override;

 private:
  const esp_partition_t* partition = nullptr;
  esp_ota_handle_t handle = 0;
  bool writing = false;
  bool ready = false;
};

class NvsVersionState final : public VersionState {
 public:
  bool load(Floor& floor) override;
  bool commit(const Floor& floor) override;

  // Seeds the NVS floor record ONLY when the key does not yet exist
  // (ESP_ERR_NVS_NOT_FOUND). Never overwrites existing or corrupt records.
  static bool seedIfMissing(const Floor& baseline);
};

// Maps an OTA Result or Stage to a deterministic status code for MQTT / UI telemetry.
const char* resultStatusCode(Result result);
const char* stageName(Stage stage);

// Requests the fixed DeskFlow backend to check GitHub Releases and stage the
// signed manifest + binary for `variant` before executeSignedHttpsOta() runs.
bool requestBackendOtaRefresh(const char* variant);

// Fetches a signed DeskFlow OTA 1 manifest and firmware image exclusively from
// the fixed DeskFlow HTTPS origin (using the built-in CA bundle and disabling
// redirects), verifies the ECDSA P-256 signature against DeskFlowOtaTrustStore,
// enforces anti-rollback floor & partition bounds, and streams into the inactive
// OTA slot via deskflow::ota::install(). Never bypasses verification.
Result executeSignedHttpsOta(Target target,
                             const char* variant,
                             const char* runningVersionStr,
                             uint32_t baselineSecurityVersion,
                             const char*& outStatus,
                             ProgressCallback progress = nullptr,
                             void* progressCtx = nullptr);

// Called once after the first full station loop. The Arduino early-boot hook
// below this API defers confirmation to that point on rollback-enabled builds.
bool confirmBoot(bool healthy);

} // namespace deskflow::ota
#endif
