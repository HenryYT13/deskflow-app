// Run with: node firmware-esp32/tests/test_network_recovery.js
const assert = require('assert');
const fs = require('fs');
const path = require('path');

for (const sketch of ['khkt/khkt.ino', 'deskflow_s3/deskflow_s3.ino']) {
  const source = fs.readFileSync(path.join(__dirname, '..', sketch), 'utf8');
  const autoConnect = source.match(/void autoConnectMultiWiFi\(\) \{[\s\S]*?\n\}/)[0];
  const recovery = source.match(/void serviceWifiRecovery\(\) \{[\s\S]*?\n\}/)[0];
  const mqtt = source.match(/void reconnectMqtt\(\) \{[\s\S]*?\n\}/)[0];

  assert.match(autoConnect, /WiFi\.begin\(/);
  assert.doesNotMatch(autoConnect, /scanNetworks\(false/);
  assert.doesNotMatch(autoConnect, /delay\(/);
  assert.match(source, /WiFi\.scanNetworks\(true, false\)/);
  assert.match(source, /WiFi\.scanComplete\(\)/);
  assert.match(source, /WIFI_SCAN_TIMEOUT_MS/);
  assert.match(source, /NETWORK_RETRY_MAX_MS/);
  assert.match(source, /networkRetryDelay\(uint8_t attempt\)/);
  assert.match(recovery, /wifiScanInProgress/);
  assert.match(recovery, /wifiNextRetryAt/);
  assert.match(mqtt, /WiFi\.hostByName\(/);
  assert.match(mqtt, /mqtt\.state\(\)/);
  assert.match(source, /WiFi\.onEvent\(onWifiEvent\)/);
  assert.match(source, /deskflow::station::watchForTimeSync\(\)/);
  assert.match(source, /wifi_sta_disconnected\.reason/);
  assert.match(source, /ESP\.getFreeHeap\(\)/);
  assert.match(source, /ESP\.getMinFreeHeap\(\)/);
  assert.match(source, /mqttNextRetryAt/);
  assert.doesNotMatch(source, /setInsecure\s*\(/);
}

console.log('Network recovery source checks passed for both firmware targets');
