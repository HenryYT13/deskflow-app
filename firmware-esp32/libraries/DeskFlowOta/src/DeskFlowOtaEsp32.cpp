#include "DeskFlowOtaEsp32.h"

#include <array>
#include <cstring>
#include <esp_rom_crc.h>
#include <nvs.h>
#include <sdkconfig.h>

#ifdef CONFIG_APP_ROLLBACK_ENABLE
extern "C" bool verifyRollbackLater() { return true; }
#endif

namespace deskflow::ota {
namespace {

constexpr char stateNamespace[] = "deskflow-ota";
constexpr char stateKey[] = "floor";
constexpr char recordMagic[] = "DFO1";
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
