#include "DeskFlowStationTls.h"
#include "DeskFlowOta.h"

#include <atomic>
#include <ctime>
#include <esp_sntp.h>
#include <sdkconfig.h>

namespace deskflow::station {
namespace {
std::atomic<bool> clockSynchronized{false};
void onTimeSync(struct timeval*) { clockSynchronized.store(true); }
}

void watchForTimeSync() { sntp_set_time_sync_notification_cb(onTimeSync); }

bool beginHttps(HTTPClient& http, WiFiClientSecure& client, HttpsRoute route) {
#if CONFIG_MBEDTLS_HAVE_TIME_DATE && CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
  if (!clockSynchronized.load() || std::time(nullptr) < ota::earliestTime) return false;
  const char* url = route == HttpsRoute::pairCode
      ? "https://df.api.thetechdude.io.vn/api/app/station/pair-code"
      : "https://df.api.thetechdude.io.vn/api/app/station/screenshot?w=240&h=320";
  client.useBuiltinCACertBundle();
  client.setHandshakeTimeout(6);
  http.setConnectTimeout(6000);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  return http.begin(client, url);
#else
  (void)http;
  (void)client;
  (void)route;
  return false;
#endif
}

} // namespace deskflow::station
