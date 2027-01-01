// Run with: node firmware-esp32/tests/test_wifi_qr.js
const assert = require('assert');
const fs = require('fs');
const path = require('path');

function escapeWifiQrField(value) {
  return value.replace(/[\\;,:"]/g, match => '\\' + match);
}

function buildWifiQrPayload(ssid, password) {
  return `WIFI:T:WPA;S:${escapeWifiQrField(ssid)};P:${escapeWifiQrField(password)};;`;
}

const expected = 'WIFI:T:WPA;S:Desk\\;Flow\\,Cafe\\:5\\";P:p\\;a\\,s\\:s\\\\word;;';
assert.strictEqual(buildWifiQrPayload('Desk;Flow,Cafe:5"', 'p;a,s:s\\word'), expected);

for (const sketch of ['khkt/khkt.ino', 'deskflow_s3/deskflow_s3.ino']) {
  const root = path.join(__dirname, '..');
  const source = fs.readFileSync(path.join(root, sketch), 'utf8');
  const header = fs.readFileSync(path.join(root, sketch.replace(/\/[^/]+$/, '') + '/wifi_qr.h'), 'utf8');
  assert.match(source, /buildWifiQrPayload\("DeskFlow", apPassword\)/);
  assert.match(header, /c == '\\\\' \|\| c == ';' \|\| c == ',' \|\| c == ':' \|\| c == '"'/);
  assert.match(header, /escaped \+= '\\\\'/);
}

console.log('Wi-Fi QR escaping checks passed for both firmware targets');
