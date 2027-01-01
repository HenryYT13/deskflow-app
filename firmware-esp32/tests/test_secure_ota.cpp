#include "DeskFlowOta.h"

#include <algorithm>
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace deskflow::ota;

namespace {
std::string file(const std::filesystem::path& path) {
  std::ifstream input(path, std::ios::binary);
  assert(input);
  return {std::istreambuf_iterator<char>(input), {}};
}

struct TestDownload : Download {
  std::string image;
  size_t offset = 0;
  size_t interruptAt = SIZE_MAX;
  bool correctLength = true;
  bool opened = false;

  bool open(uint32_t) override { opened = true; return correctLength; }
  int read(uint8_t* data, size_t capacity) override {
    if (offset >= interruptAt) return -1;
    const size_t count = std::min({image.size() - offset, capacity, size_t{233}});
    std::memcpy(data, image.data() + offset, count);
    offset += count;
    return static_cast<int>(count);
  }
};

struct TestSlot : Slot {
  size_t space = 4096;
  bool open = false;
  bool aborted = false;
  bool rejectWrite = false;
  bool rejectFinish = false;
  bool rejectActivation = false;
  bool activated = false;
  size_t written = 0;

  size_t capacity() const override { return space; }
  bool begin(uint32_t) override { open = true; return true; }
  bool write(const uint8_t*, size_t size) override {
    assert(open);
    written += size;
    return !rejectWrite;
  }
  bool finish() override { assert(open); open = false; return !rejectFinish; }
  void abort() override { assert(open); open = false; aborted = true; }
  bool activate() override { activated = !rejectActivation; return activated; }
};

struct TestState : VersionState {
  Floor current{{2, 4, 11}, 2};
  bool readable = true;
  bool writable = true;
  bool committed = false;

  bool load(Floor& floor) override { floor = current; return readable; }
  bool commit(const Floor& floor) override {
    if (!writable) return false;
    current = floor;
    return committed = true;
  }
};

struct Fixture {
  std::string manifest;
  TestDownload download;
  TestSlot slot;
  TestState state;
  Target target = Target::classic;
  Version running{2, 4, 11};
  uint32_t now = 1760000100;
  const Key* key;
  size_t keyCount = 1;

  Fixture(const std::string& manifest, const std::string& image, const Key& key)
      : manifest(manifest), key(&key) { download.image = image; }

  void expect(Result expected, bool aborted = false) {
    assert(install(manifest, target, running, now, key, keyCount, download, slot, state) == expected);
    assert(slot.aborted == aborted);
    assert(!slot.open);
    assert(slot.activated == (expected == Result::ok));
    if (expected != Result::ok && expected != Result::activation) assert(!state.committed);
  }
};
} // namespace

int main(int argc, char** argv) {
  assert(argc == 2);
  const std::filesystem::path directory(argv[1]);
  const std::string classic = file(directory / "esp32-classic.manifest");
  const std::string s3 = file(directory / "esp32-s3.manifest");
  const std::string classicImage = file(directory / "esp32-classic.bin");
  const std::string s3Image = file(directory / "esp32-s3.bin");
  const auto der = file(directory / "test-only.der");
  const auto keyId = classic.substr(classic.find("key_id=") + 7, 64);
  Key key{keyId.c_str(), reinterpret_cast<const uint8_t*>(der.data()), der.size(), false};
  const auto fixture = [&] { return Fixture(classic, classicImage, key); };

  auto good = fixture();
  good.expect(Result::ok);
  assert(good.slot.written == classicImage.size() && good.state.current.security == 3);
  auto replay = fixture();
  replay.state = good.state;
  replay.state.committed = false;
  replay.expect(Result::version);
  assert(!replay.download.opened);

  Fixture s3Good(s3, s3Image, key);
  s3Good.target = Target::s3;
  s3Good.expect(Result::ok);
  Fixture(s3, s3Image, key).expect(Result::target);
  auto wrongManifest = fixture();
  wrongManifest.target = Target::s3;
  wrongManifest.expect(Result::target);

  auto badSig = fixture();
  const size_t sig = classic.find("signature=");
  char& lastHex = badSig.manifest[badSig.manifest.size() - 2];
  lastHex = lastHex == '0' ? '1' : '0';
  badSig.expect(Result::signature);
  auto modified = fixture();
  modified.manifest[modified.manifest.find("2.5.0") + 4] = '1';
  modified.expect(Result::signature);
  auto missing = fixture();
  missing.manifest.resize(sig);
  missing.expect(Result::malformed);
  auto encoding = fixture();
  encoding.manifest[sig + 10] = 'G';
  encoding.expect(Result::malformed);
  auto invalidDer = fixture();
  invalidDer.manifest.replace(sig + 10, 2, "31");
  invalidDer.expect(Result::signature);
  auto unknown = fixture();
  unknown.keyCount = 0;
  unknown.expect(Result::unknownKey);
  auto unpinned = fixture();
  unpinned.manifest[unpinned.manifest.find(keyId)] = keyId[0] == '0' ? '1' : '0';
  unpinned.expect(Result::unknownKey);
  Key revoked = key;
  revoked.revoked = true;
  auto revocation = fixture();
  revocation.key = &revoked;
  revocation.expect(Result::revokedKey);
  auto malformed = fixture();
  malformed.manifest += "url=https://example.invalid/firmware.bin\n";
  malformed.expect(Result::malformed);
  auto oversized = fixture();
  oversized.manifest.resize(manifestLimit + 1, ' ');
  oversized.expect(Result::malformed);
  auto missingTime = fixture();
  missingTime.now = 0;
  missingTime.expect(Result::time);
  auto expired = fixture();
  expired.now = 1760000600;
  expired.expect(Result::time);
  auto future = fixture();
  future.now = 1759999999;
  future.expect(Result::time);

  Fixture(file(directory / "esp32-classic-downgrade.manifest"), classicImage, key).expect(Result::version);
  Fixture(file(directory / "esp32-classic-low-counter.manifest"), classicImage, key).expect(Result::version);
  auto stateMissing = fixture();
  stateMissing.state.readable = false;
  stateMissing.expect(Result::state);
  auto noCapacity = fixture();
  noCapacity.slot.space = 2000;
  noCapacity.expect(Result::capacity);
  auto length = fixture();
  length.download.correctLength = false;
  length.expect(Result::contentLength);
  auto shortBody = fixture();
  shortBody.download.image.pop_back();
  shortBody.expect(Result::download, true);
  auto extraData = fixture();
  extraData.download.image += 'A';
  extraData.expect(Result::download, true);
  auto interrupted = fixture();
  interrupted.download.interruptAt = 800;
  interrupted.expect(Result::download, true);
  auto invalidImage = fixture();
  invalidImage.download.image[0] = 0;
  invalidImage.expect(Result::image);
  Fixture(classic, s3Image, key).expect(Result::image);
  auto corruptFirmware = fixture();
  corruptFirmware.download.image[300] = 1;
  corruptFirmware.expect(Result::hash, true);
  auto writeError = fixture();
  writeError.slot.rejectWrite = true;
  writeError.expect(Result::flash, true);
  auto badStructure = fixture();
  badStructure.slot.rejectFinish = true;
  badStructure.expect(Result::image);
  auto stateWriteError = fixture();
  stateWriteError.state.writable = false;
  stateWriteError.expect(Result::state);
  auto activationError = fixture();
  activationError.slot.rejectActivation = true;
  activationError.expect(Result::activation);
  assert(activationError.state.committed);

  // Verify progress callback reports checking -> downloading (0..100) -> verifying -> installing
  {
    auto progFix = fixture();
    bool sawChecking = false, sawDownload0 = false, sawDownload100 = false, sawVerifying = false, sawInstalling = false;
    struct Tracker { bool* c; bool* d0; bool* d100; bool* v; bool* i; uint8_t lastPct; };
    Tracker tr{&sawChecking, &sawDownload0, &sawDownload100, &sawVerifying, &sawInstalling, 0};
    auto cb = [](Stage st, uint8_t pct, void* ctx) {
      auto* t = static_cast<Tracker*>(ctx);
      if (st == Stage::checking) *t->c = true;
      else if (st == Stage::downloading) {
        if (pct == 0) *t->d0 = true;
        if (pct == 100) *t->d100 = true;
        assert(pct >= t->lastPct);
        t->lastPct = pct;
      } else if (st == Stage::verifying) *t->v = true;
      else if (st == Stage::installing) *t->i = true;
    };
    assert(install(progFix.manifest, progFix.target, progFix.running, progFix.now,
                   progFix.key, progFix.keyCount, progFix.download, progFix.slot, progFix.state, cb, &tr) == Result::ok);
    assert(sawChecking && sawDownload0 && sawDownload100 && sawVerifying && sawInstalling);
  }

  std::cout << "Secure OTA host checks passed for both targets\n";
}
