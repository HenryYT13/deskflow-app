// Run with: node firmware-esp32/tests/test_ota_disabled.js
const assert = require('assert');
const fs = require('fs');
const path = require('path');

for (const sketch of ['khkt/khkt.ino', 'deskflow_s3/deskflow_s3.ino']) {
  const source = fs.readFileSync(path.join(__dirname, '..', sketch), 'utf8');
  const update = source.match(/void performOtaUpdate\([^\n]*\) \{[\s\S]*?\n\}/)[0];
  const menu = source.match(/void triggerSelfOtaFromMenu\(\) \{[\s\S]*?\n\}/)[0];
  const mqtt = source.match(/else if \(topicStr == "deskflow\/display" && action == "ota_update"\) \{[\s\S]*?\n    \}/)[0];
  assert.match(update, /failed:verification_unavailable/);
  assert.match(update, /otaErrorUntil = millis\(\) \+ 5000UL/);
  assert.match(menu, /performOtaUpdate\("", ""\)/);
  assert.match(mqtt, /pendingOtaRequest = true/);
  assert.match(source, /if \(pendingOtaRequest\) \{\s*pendingOtaRequest = false;\s*performOtaUpdate\("", ""\)/);
  assert.match(source, /OTA BLOCKED/);
  assert.match(source, /Verification unavailable/);
  assert.doesNotMatch(source, /httpUpdate\s*\.|HTTPUpdate\.h|\bUpdate\s*\.\s*(?:begin|write|end)\s*\(/);
  assert.doesNotMatch(source, /api\/app\/(?:station\/ota-trigger|control\/ota\/firmware\.bin)/);
}
console.log('OTA disabled source checks passed for both firmware targets');
