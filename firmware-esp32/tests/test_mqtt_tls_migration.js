// Run with: node firmware-esp32/tests/test_mqtt_tls_migration.js
const assert = require('assert');
const fs = require('fs');
const path = require('path');

const tlsCpp = fs.readFileSync(
  path.join(__dirname, '..', 'libraries', 'DeskFlowOta', 'src', 'DeskFlowStationTls.cpp'),
  'utf8'
);
assert.match(tlsCpp, /bool configureMqttTls\(WiFiClientSecure& client\)/);
assert.match(tlsCpp, /client\.useBuiltinCACertBundle\(\)/);
assert.doesNotMatch(tlsCpp, /setInsecure\s*\(/);
assert.match(tlsCpp, /isLegacyMqttBrokerHost/);
assert.match(tlsCpp, /10th012013\.duckdns\.org/);
assert.match(tlsCpp, /df\.api\.thetechdude\.io\.vn/);
assert.match(tlsCpp, /221\.121\.3\.24/);

for (const sketch of ['khkt/khkt.ino', 'deskflow_s3/deskflow_s3.ino']) {
  const source = fs.readFileSync(path.join(__dirname, '..', sketch), 'utf8');
  assert.match(source, /#define DESKFLOW_MQTT_DEFAULT_HOST "mqtt\.thetechdude\.io\.vn"/);
  assert.match(source, /#define DESKFLOW_MQTT_DEFAULT_PORT 8883/);
  assert.match(source, /#define DESKFLOW_MQTT_DEFAULT_PASS ""/);
  assert.match(source, /WiFiClientSecure espClient;/);
  assert.match(source, /deskflow::station::configureMqttTls\(espClient\)/);
  assert.match(source, /migrateAndLoadMqttConfig\(\)/);
  assert.match(source, /mqtt\.connect\(clientId\.c_str\(\), mqttUser\.c_str\(\), mqttPass\.c_str\(\)\)/);
  assert.match(source, /mqtt\.subscribe\("deskflow\/spotify\/ack"\)/);
  assert.doesNotMatch(source, /setInsecure\s*\(/);
  assert.doesNotMatch(source, /addLog\([^\n]*mqttPass/);
  assert.doesNotMatch(source, /doc\["mqtt_pass"\]/);
}

console.log('MQTT TLS migration and security checks passed for both firmware targets');
