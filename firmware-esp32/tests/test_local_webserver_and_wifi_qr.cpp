#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

#include "DeskFlowWifiQr.h"
#include "DeskFlowLocalServer.h"

static bool mockQrGen(const char* payload, deskflow::wifiqr::CachedQrMatrix& out) {
  const size_t len = std::strlen(payload);
  const int sz = (len <= 25) ? 25 : ((len <= 56) ? 29 : 33);
  if (!out.beginPopulate(sz)) return false;
  // Deterministic checkerboard + payload hash pattern for bit verification
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < len; ++i) {
    h ^= static_cast<uint8_t>(payload[i]);
    h *= 16777619u;
  }
  for (int y = 0; y < sz; ++y) {
    for (int x = 0; x < sz; ++x) {
      bool dark = (((x + y + static_cast<int>(h & 7u)) & 1) == 0);
      out.setModule(x, y, dark);
    }
  }
  return true;
}

static void testWifiQrPayloadFormatting() {
  char buf[160] = {0};

  // Standard DeskFlow WPA2 AP payload
  assert(deskflow::wifiqr::formatWifiApQrPayload(
      "DeskFlow", "0123456789abcdef", "WPA", false, buf, sizeof(buf)));
  assert(std::strcmp(buf, "WIFI:T:WPA;S:DeskFlow;P:0123456789abcdef;H:false;;") == 0);

  // Special character escaping per Android/iOS/ZXing Wi-Fi QR specification
  assert(deskflow::wifiqr::formatWifiApQrPayload(
      "Desk;Flow:AP,1\"\\", "a;b:c,d\"e\\f", "WPA", true, buf, sizeof(buf)));
  assert(std::strcmp(
      buf,
      "WIFI:T:WPA;S:Desk\\;Flow\\:AP\\,1\\\"\\\\;P:a\\;b\\:c\\,d\\\"e\\\\f;H:true;;") == 0);

  // Open network fallback
  assert(deskflow::wifiqr::formatWifiApQrPayload(
      "DeskFlow", "", "WPA", false, buf, sizeof(buf)));
  assert(std::strcmp(buf, "WIFI:T:nopass;S:DeskFlow;H:false;;") == 0);

  // Reject empty SSID or undersized buffer
  assert(!deskflow::wifiqr::formatWifiApQrPayload("", "12345678", "WPA", false, buf, sizeof(buf)));
  assert(!deskflow::wifiqr::formatWifiApQrPayload("DeskFlow", "0123456789abcdef", "WPA", false, buf, 12));
}

static void testLocalPortalUrlFormatting() {
  char buf[64] = {0};
  assert(deskflow::wifiqr::formatLocalPortalUrl("192.168.4.1", buf, sizeof(buf)));
  assert(std::strcmp(buf, "http://192.168.4.1/") == 0);

  assert(deskflow::wifiqr::formatLocalPortalUrl("192.168.1.174", buf, sizeof(buf)));
  assert(std::strcmp(buf, "http://192.168.1.174/") == 0);

  // Reject invalid/placeholder IPs
  assert(!deskflow::wifiqr::formatLocalPortalUrl("", buf, sizeof(buf)));
  assert(!deskflow::wifiqr::formatLocalPortalUrl("0.0.0.0", buf, sizeof(buf)));
  assert(!deskflow::wifiqr::formatLocalPortalUrl("192.168.1.999", buf, sizeof(buf)));
  assert(!deskflow::wifiqr::formatLocalPortalUrl("192.168.1", buf, sizeof(buf)));
  assert(!deskflow::wifiqr::formatLocalPortalUrl("deskflow.local", buf, sizeof(buf)));
}

static void testQrGeometry() {
  // Station URL QR (Version 2 = 25x25) inside 160px box on 240px ST7789
  auto lay25 = deskflow::wifiqr::computeQrLayout(240, 58, 160, 25);
  assert(lay25.valid);
  assert(lay25.cellPx == 4); // (25 + 8) * 4 = 132 <= 160; *5 = 165 > 160
  assert(lay25.quietModules == 4);
  assert(lay25.quietPx == 16);
  assert(lay25.qrPx == 100);
  assert(lay25.cardSizePx == 132);
  assert(lay25.cardX == (240 - 132) / 2);
  assert(lay25.cardX + lay25.cardSizePx <= 240);

  // Wi-Fi AP QR (Version 3 = 29x29) inside 156px box on 240px ST7789
  auto lay29 = deskflow::wifiqr::computeQrLayout(240, 54, 156, 29);
  assert(lay29.valid);
  assert(lay29.cellPx == 4); // (29 + 8) * 4 = 148 <= 156
  assert(lay29.quietPx == 16);
  assert(lay29.cardSizePx == 148);
  assert(lay29.cardX == (240 - 148) / 2);

  // Version 4 (33x33) inside 156px box -> exact integer cell=3, quiet=12, card=123
  auto lay33 = deskflow::wifiqr::computeQrLayout(240, 54, 156, 33);
  assert(lay33.valid);
  assert(lay33.cellPx == 3);
  assert(lay33.quietPx == 12);
  assert(lay33.cardSizePx == 123);

  // Invalid tiny QR rejected
  assert(!deskflow::wifiqr::computeQrLayout(240, 54, 156, 17).valid);
}

static void testQrCachingAndDhcpRegeneration() {
  deskflow::wifiqr::CachedQrMatrix cache;
  assert(!cache.valid());
  assert(cache.generationCount() == 0);

  assert(cache.ensurePayloadWithGenerator("http://192.168.1.174/", mockQrGen));
  assert(cache.valid());
  assert(cache.size() == 25);
  assert(cache.generationCount() == 1);

  // Repeated render with same IP must NOT regenerate
  assert(cache.ensurePayloadWithGenerator("http://192.168.1.174/", mockQrGen));
  assert(cache.generationCount() == 1);

  // DHCP IP change must automatically regenerate QR
  assert(cache.ensurePayloadWithGenerator("http://192.168.1.205/", mockQrGen));
  assert(cache.generationCount() == 2);
  assert(std::strcmp(cache.payload(), "http://192.168.1.205/") == 0);

  // Switching to AP Wi-Fi QR regenerates cleanly
  assert(cache.ensurePayloadWithGenerator("WIFI:T:WPA;S:DeskFlow;P:0123456789abcdef;H:false;;", mockQrGen));
  assert(cache.generationCount() == 3);
  assert(cache.size() == 29);

  // Out-of-bounds module reads return false (white) safely
  assert(!cache.getModule(-1, 0));
  assert(!cache.getModule(0, -1));
  assert(!cache.getModule(cache.size(), 0));
}

static void testLocalServerPolicies() {
  // Speculative idle browser socket dropped past 750ms
  assert(!deskflow::localnet::shouldDropStalledReadClient(true, false, 700));
  assert(deskflow::localnet::shouldDropStalledReadClient(true, false, 751));
  // Never drop socket that has bytes ready
  assert(!deskflow::localnet::shouldDropStalledReadClient(true, true, 3000));
  assert(!deskflow::localnet::shouldDropStalledReadClient(false, false, 3000));

  // Close-wait timeout drops normal HTTP clients but preserves SSE streams
  assert(!deskflow::localnet::shouldDropStalledCloseClient(true, false, 400));
  assert(deskflow::localnet::shouldDropStalledCloseClient(true, false, 501));
  assert(!deskflow::localnet::shouldDropStalledCloseClient(true, true, 60000));

  // Captive portal probe paths recognized across Android, iOS, macOS, Windows
  assert(deskflow::localnet::isCaptivePortalProbePath("/generate_204"));
  assert(deskflow::localnet::isCaptivePortalProbePath("/hotspot-detect.html"));
  assert(deskflow::localnet::isCaptivePortalProbePath("/connecttest.txt"));
  assert(deskflow::localnet::isCaptivePortalProbePath("/ncsi.txt"));
  assert(!deskflow::localnet::isCaptivePortalProbePath("/api/status"));
  assert(!deskflow::localnet::isCaptivePortalProbePath("/"));
}

int main() {
  testWifiQrPayloadFormatting();
  testLocalPortalUrlFormatting();
  testQrGeometry();
  testQrCachingAndDhcpRegeneration();
  testLocalServerPolicies();
  std::printf("PASS test_local_webserver_and_wifi_qr (all C++ unit assertions passed)\n");
  return 0;
}
