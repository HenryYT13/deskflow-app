#ifndef DESKFLOW_OTA_H
#define DESKFLOW_OTA_H

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace deskflow::ota {

constexpr size_t manifestLimit = 512;
constexpr uint32_t maxValiditySeconds = 7 * 24 * 60 * 60;
constexpr uint32_t earliestTime = 1704067200; // 2024-01-01 UTC
enum class Target { classic, s3 };
enum class Result {
  ok, malformed, unknownKey, revokedKey, signature, time, target, version,
  state, capacity, contentLength, image, download, hash, flash, activation
};

struct Version {
  uint16_t major, minor, patch;
};

struct Floor {
  Version version;
  uint32_t security;
};

struct Key {
  const char* id;
  const uint8_t* der;
  size_t derSize;
  bool revoked;
};

constexpr uint32_t slotSize(Target target) {
  return target == Target::classic ? 0x1e0000 : 0x640000;
}

class Download {
 public:
  virtual ~Download() = default;
  // Starts the authenticated fixed-origin request. Implementations must enforce
  // status 200, identity framing, I/O deadlines and exact HTTP Content-Length.
  virtual bool open(uint32_t expectedBytes) = 0;
  // Positive byte count, zero on end of body, negative on transport failure.
  virtual int read(uint8_t* data, size_t capacity) = 0;
};

class Slot {
 public:
  virtual ~Slot() = default;
  virtual size_t capacity() const = 0;
  virtual bool begin(uint32_t size) = 0;
  virtual bool write(const uint8_t* data, size_t size) = 0;
  virtual bool finish() = 0; // Consumes the handle even on failure.
  virtual void abort() = 0;
  virtual bool activate() = 0;
};

class VersionState {
 public:
  virtual ~VersionState() = default;
  virtual bool load(Floor& floor) = 0;
  virtual bool commit(const Floor& floor) = 0;
};

enum class Stage {
  checking, downloading, verifying, installing, rebooting, failed
};

using ProgressCallback = void (*)(Stage stage, uint8_t percent, void* ctx);

// Call from a serialized worker only after authenticating the station and
// verifying its authorization. This layer never handles notification data.
Result install(std::string_view manifest, Target target, Version running,
               uint32_t now, const Key* keys, size_t keyCount,
               Download& download, Slot& slot, VersionState& state,
               ProgressCallback progress = nullptr, void* progressCtx = nullptr);

bool parseVersion(std::string_view text, Version& output);

} // namespace deskflow::ota
#endif
