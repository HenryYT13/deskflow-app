#include "DeskFlowOta.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <tuple>
#include <vector>

#ifdef ARDUINO_ARCH_ESP32
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#include <openssl/x509.h>
#endif

namespace deskflow::ota {
namespace {

using Digest = std::array<uint8_t, 32>;
constexpr uint8_t p256SpkiPrefix[] = {
    0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86, 0x48, 0xce, 0x3d,
    0x02, 0x01, 0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01,
    0x07, 0x03, 0x42, 0x00, 0x04};

class Sha256 {
 public:
#ifdef ARDUINO_ARCH_ESP32
  Sha256() {
    mbedtls_sha256_init(&context);
    valid = mbedtls_sha256_starts(&context, 0) == 0;
  }
  ~Sha256() { mbedtls_sha256_free(&context); }
  bool update(const uint8_t* data, size_t size) {
    return valid && mbedtls_sha256_update(&context, data, size) == 0;
  }
  bool finish(Digest& out) {
    return valid && mbedtls_sha256_finish(&context, out.data()) == 0;
  }
 private:
  mbedtls_sha256_context context;
  bool valid;
#else
  Sha256() : context(EVP_MD_CTX_new()),
             valid(context && EVP_DigestInit_ex(context, EVP_sha256(), nullptr) == 1) {}
  ~Sha256() { EVP_MD_CTX_free(context); }
  bool update(const uint8_t* data, size_t size) {
    return valid && EVP_DigestUpdate(context, data, size) == 1;
  }
  bool finish(Digest& out) {
    return valid && EVP_DigestFinal_ex(context, out.data(), nullptr) == 1;
  }
 private:
  EVP_MD_CTX* context;
  bool valid;
#endif
};

bool decimal(std::string_view text, uint32_t max, uint32_t& value) {
  if (text.empty() || text.size() > 10 || (text.size() > 1 && text.front() == '0')) return false;
  value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') return false;
    const auto digit = static_cast<uint32_t>(c - '0');
    if (value > (max - digit) / 10) return false;
    value = value * 10 + digit;
  }
  return true;
}

int nibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

bool decodeHex(std::string_view text, uint8_t* out, size_t bytes) {
  if (text.size() != 2 * bytes) return false;
  for (size_t i = 0; i < bytes; ++i) {
    const int high = nibble(text[2 * i]);
    const int low = nibble(text[2 * i + 1]);
    if (high < 0 || low < 0) return false;
    out[i] = static_cast<uint8_t>((high << 4) | low);
  }
  return true;
}

struct Manifest {
  Target target;
  Floor floor;
  uint32_t size;
  uint32_t issued;
  uint32_t expires;
  Digest digest;
  std::string_view keyId;
  std::string_view signedBytes;
  std::array<uint8_t, 72> signature;
  size_t signatureSize;
};

bool parse(std::string_view wire, Manifest& out) {
  if (wire.size() > manifestLimit) return false;
  constexpr const char* prefixes[] = {
      "DeskFlow OTA ", "target=", "version=", "security_version=", "size_bytes=",
      "sha256=", "key_id=", "issued_at=", "expires_at=", "signature="};
  std::array<std::string_view, 10> fields;
  auto remaining = wire;
  for (size_t i = 0; i < fields.size(); ++i) {
    if (i == fields.size() - 1) out.signedBytes = wire.substr(0, wire.size() - remaining.size());
    const size_t end = remaining.find('\n');
    const std::string_view prefix = prefixes[i];
    if (end == remaining.npos || end < prefix.size() || remaining.substr(0, prefix.size()) != prefix) return false;
    fields[i] = remaining.substr(prefix.size(), end - prefix.size());
    remaining.remove_prefix(end + 1);
  }
  if (!remaining.empty() || fields[0] != "1") return false;
  if (fields[1] == "esp32-classic") out.target = Target::classic;
  else if (fields[1] == "esp32-s3") out.target = Target::s3;
  else return false;
  out.keyId = fields[6];
  Digest keyDigest;
  out.signatureSize = fields[9].size() / 2;
  return parseVersion(fields[2], out.floor.version) &&
         decimal(fields[3], UINT32_MAX, out.floor.security) && out.floor.security > 0 &&
         decimal(fields[4], slotSize(out.target), out.size) && out.size >= 288 &&
         decodeHex(fields[5], out.digest.data(), out.digest.size()) &&
         decodeHex(out.keyId, keyDigest.data(), keyDigest.size()) &&
         decimal(fields[7], UINT32_MAX, out.issued) &&
         decimal(fields[8], UINT32_MAX, out.expires) &&
         out.signatureSize >= 8 && out.signatureSize <= out.signature.size() &&
         decodeHex(fields[9], out.signature.data(), out.signatureSize);
}

bool verify(const Manifest& manifest, const Key& key) {
  if (!key.der || key.derSize != 91 ||
      std::memcmp(key.der, p256SpkiPrefix, sizeof(p256SpkiPrefix)) != 0) return false;
  Sha256 keyHash;
  Digest fingerprint;
  Digest expected;
  if (!keyHash.update(key.der, key.derSize) || !keyHash.finish(fingerprint) ||
      !decodeHex(manifest.keyId, expected.data(), expected.size()) || fingerprint != expected) return false;
#ifdef ARDUINO_ARCH_ESP32
  Sha256 hash;
  Digest digest;
  if (!hash.update(reinterpret_cast<const uint8_t*>(manifest.signedBytes.data()),
                   manifest.signedBytes.size()) || !hash.finish(digest)) return false;
  mbedtls_pk_context context;
  mbedtls_pk_init(&context);
  const bool verified = mbedtls_pk_parse_public_key(&context, key.der, key.derSize) == 0 &&
                        mbedtls_pk_verify(&context, MBEDTLS_MD_SHA256, digest.data(), digest.size(),
                                          manifest.signature.data(), manifest.signatureSize) == 0;
  mbedtls_pk_free(&context);
#else
  const unsigned char* cursor = key.der;
  EVP_PKEY* publicKey = d2i_PUBKEY(nullptr, &cursor, key.derSize);
  EVP_MD_CTX* context = EVP_MD_CTX_new();
  const bool verified = publicKey && context &&
                        EVP_DigestVerifyInit(context, nullptr, EVP_sha256(), nullptr, publicKey) == 1 &&
                        EVP_DigestVerify(context, manifest.signature.data(), manifest.signatureSize,
                                         reinterpret_cast<const uint8_t*>(manifest.signedBytes.data()),
                                         manifest.signedBytes.size()) == 1;
  EVP_MD_CTX_free(context);
  EVP_PKEY_free(publicKey);
#endif
  return verified;
}

bool newer(const Version& a, const Version& b) {
  return std::tie(a.major, a.minor, a.patch) > std::tie(b.major, b.minor, b.patch);
}

bool compatibleHeader(const uint8_t* data, Target target) {
  // ESP image header (24 bytes), first segment header (8), then app descriptor.
  const uint8_t chip = target == Target::classic ? 0 : 9;
  return data[0] == 0xe9 && data[1] >= 1 && data[1] <= 16 &&
         data[12] == chip && data[13] == 0 &&
         data[32] == 0x32 && data[33] == 0x54 && data[34] == 0xcd && data[35] == 0xab;
}

class AbortOnFailure {
 public:
  explicit AbortOnFailure(Slot& slot) : slot(slot) {}
  ~AbortOnFailure() { if (active) slot.abort(); }
  bool finish() {
    active = false;
    return slot.finish();
  }
 private:
  Slot& slot;
  bool active = true;
};

} // namespace

bool parseVersion(std::string_view text, Version& output) {
  std::array<uint32_t, 3> components;
  for (size_t i = 0; i < components.size(); ++i) {
    const size_t dot = text.find('.');
    if ((i == 2) != (dot == text.npos) || !decimal(text.substr(0, dot), UINT16_MAX, components[i])) {
      return false;
    }
    if (dot != text.npos) text.remove_prefix(dot + 1);
  }
  output = {static_cast<uint16_t>(components[0]), static_cast<uint16_t>(components[1]),
            static_cast<uint16_t>(components[2])};
  return true;
}

Result install(std::string_view wire, Target target, Version running,
               uint32_t now, const Key* keys, size_t keyCount,
               Download& download, Slot& slot, VersionState& state,
               ProgressCallback progress, void* progressCtx) {
  auto emit = [&](Stage st, uint8_t pct) {
    if (progress) progress(st, pct, progressCtx);
  };
  emit(Stage::checking, 0);
  Manifest manifest;
  if (!parse(wire, manifest)) return Result::malformed;
  if (!keys) return Result::unknownKey;
  const Key* key = nullptr;
  for (size_t i = 0; i < keyCount; ++i) {
    if (keys[i].id && manifest.keyId == keys[i].id) {
      if (keys[i].revoked) return Result::revokedKey;
      if (key) return Result::unknownKey;
      key = &keys[i];
    }
  }
  if (!key) return Result::unknownKey;
  if (!verify(manifest, *key)) return Result::signature;
  if (now < earliestTime || now < manifest.issued || manifest.issued < earliestTime ||
      now >= manifest.expires || manifest.expires - manifest.issued > maxValiditySeconds) return Result::time;
  if (manifest.target != target) return Result::target;
  Floor floor;
  if (!state.load(floor) || floor.security == 0) return Result::state;
  if (!newer(manifest.floor.version, running) || !newer(manifest.floor.version, floor.version) ||
      manifest.floor.security <= floor.security) return Result::version;
  if (manifest.size > slot.capacity()) return Result::capacity;
  if (!download.open(manifest.size)) return Result::contentLength;
  emit(Stage::downloading, 0);

  std::vector<uint8_t> buffer(1024);
  // Read the complete fixed header before any erase or write.
  constexpr size_t headerSize = 36;
  size_t received = 0;
  while (received < headerSize) {
    const size_t wanted = headerSize - received;
    const int count = download.read(buffer.data() + received, wanted);
    if (count <= 0 || static_cast<size_t>(count) > wanted) return Result::download;
    received += count;
  }
  if (!compatibleHeader(buffer.data(), target)) return Result::image;
  if (!slot.begin(manifest.size)) return Result::flash;
  AbortOnFailure transaction(slot);
  Sha256 hash;
  if (!hash.update(buffer.data(), received)) return Result::hash;
  if (!slot.write(buffer.data(), received)) return Result::flash;

  uint8_t lastPct = 0;
  while (received < manifest.size) {
    const size_t wanted = std::min<size_t>(buffer.size(), manifest.size - received);
    const int count = download.read(buffer.data(), wanted);
    if (count <= 0 || static_cast<size_t>(count) > wanted) return Result::download;
    if (!hash.update(buffer.data(), count)) return Result::hash;
    if (!slot.write(buffer.data(), count)) return Result::flash;
    received += count;
    const uint8_t pct = static_cast<uint8_t>((static_cast<uint64_t>(received) * 100ULL) / manifest.size);
    if (pct >= lastPct + 5 || (pct == 100 && lastPct != 100)) {
      lastPct = pct;
      emit(Stage::downloading, pct);
    }
  }
  if (download.read(buffer.data(), 1) != 0) return Result::download;
  emit(Stage::verifying, 100);
  Digest digest;
  if (!hash.finish(digest)) return Result::hash;
  // Accumulate differences across the entire digest before branching.
  volatile uint8_t difference = 0;
  for (size_t i = 0; i < digest.size(); ++i) difference = difference | (digest[i] ^ manifest.digest[i]);
  if (difference != 0) return Result::hash;
  if (!transaction.finish()) return Result::image;
  emit(Stage::installing, 100);
  if (!state.commit(manifest.floor)) return Result::state;
  return slot.activate() ? Result::ok : Result::activation;
}

} // namespace deskflow::ota
