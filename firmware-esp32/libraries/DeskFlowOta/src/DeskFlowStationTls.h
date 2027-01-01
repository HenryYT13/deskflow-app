#ifndef DESKFLOW_STATION_TLS_H
#define DESKFLOW_STATION_TLS_H

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

namespace deskflow::station {
enum class HttpsRoute { pairCode, screenshot };
void watchForTimeSync();
bool beginHttps(HTTPClient& http, WiFiClientSecure& client, HttpsRoute route);
bool configureMqttTls(WiFiClientSecure& client);
bool isLegacyMqttBrokerHost(const String& host);
} // namespace deskflow::station

#endif
