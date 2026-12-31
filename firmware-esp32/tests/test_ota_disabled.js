// Run with: node firmware-esp32/tests/test_ota_disabled.js
// Verifies that neither firmware target can bypass ECDSA P-256 signed OTA verification.
const assert = require('assert');
const fs = require('fs');
const path = require('path');

for (const sketch of ['khkt/khkt.ino', 'deskflow_s3/deskflow_s3.ino']) {
  const source = fs.readFileSync(path.join(__dirname, '..', sketch), 'utf8');
  const update = source.match(/void performOtaUpdate\([^\n]*\) \{[\s\S]*?\n\}/)[0];
  const menu = source.match(/void triggerSelfOtaFromMenu\(\) \{[\s\S]*?\n\}/)[0];
  const mqtt = source.match(/else if \(topicStr == "deskflow\/display" && action == "ota_update"\) \{[\s\S]*?\n    \}/)[0];

  assert.match(source, /#include <DeskFlowOtaTrustStore\.h>/);
  assert.match(update, /deskflow::ota::executeSignedHttpsOta\(/);
  assert.match(update, /\(void\)url;/);
  assert.match(update, /otaErrorUntil = millis\(\) \+ 5000UL/);
  assert.match(menu, /performOtaUpdate\("", ""\)/);
  assert.match(mqtt, /pendingOtaRequest = true/);
  assert.match(source, /if \(pendingOtaRequest\) \{\s*pendingOtaRequest = false;\s*performOtaUpdate\("", ""\)/);
  // Strictly forbid unsigned/legacy OTA APIs or insecure TLS bypasses
  assert.doesNotMatch(source, /httpUpdate\s*\.|HTTPUpdate\.h|\bUpdate\s*\.\s*(?:begin|write|end)\s*\(/);
  assert.doesNotMatch(source, /setInsecure/);
}

const otaEsp32 = fs.readFileSync(
  path.join(__dirname, '..', 'libraries/DeskFlowOta/src/DeskFlowOtaEsp32.cpp'),
  'utf8'
);
assert.match(otaEsp32, /https:\/\/df\.api\.thetechdude\.io\.vn/);
assert.match(otaEsp32, /useBuiltinCACertBundle\(\)/);
assert.match(otaEsp32, /HTTPC_DISABLE_FOLLOW_REDIRECTS/);
assert.match(otaEsp32, /kDeskFlowOtaTrustedKeys/);
assert.match(otaEsp32, /install\(/);
assert.doesNotMatch(otaEsp32, /setInsecure/);

console.log('Signed ECDSA P-256 OTA enforcement source checks passed for both firmware targets');
