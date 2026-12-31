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

const s3Partitions = fs.readFileSync(path.join(__dirname, '..', 'deskflow_s3', 'partitions.csv'), 'utf8');
for (const line of [
  'nvs,      data, nvs,     0x9000,   0x5000,',
  'otadata,  data, ota,     0xe000,   0x2000,',
  'app0,     app,  ota_0,   0x10000,  0x640000,',
  'app1,     app,  ota_1,   0x650000, 0x640000,',
  'spiffs,   data, spiffs,  0xc90000, 0x360000,',
  'coredump, data, coredump,0xFF0000, 0x10000,',
]) assert.match(s3Partitions, new RegExp(line.replace(/[.*+?^${}()|[\]\\]/g, '\\$&')));
assert.match(fs.readFileSync(path.join(__dirname, '..', 'scripts', 'build_s3.sh'), 'utf8'), /PartitionScheme=custom/);
assert.doesNotMatch(fs.readFileSync(path.join(__dirname, '..', 'scripts', 'build_s3.sh'), 'utf8'), /PartitionScheme=fatflash/);

console.log('Network recovery and exact S3 partition checks passed');
