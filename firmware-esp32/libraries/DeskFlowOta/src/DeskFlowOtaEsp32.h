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
};

// Called once after the first full station loop. The Arduino early-boot hook
// below this API defers confirmation to that point on rollback-enabled builds.
bool confirmBoot(bool healthy);

} // namespace deskflow::ota
#endif
