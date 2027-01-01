// Run with: node firmware-esp32/tests/test_wifi_portal.js
const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

async function testSketch(sketch) {
  const source = fs.readFileSync(sketch, 'utf8');
  const ap = source.match(/void updateProvisioningAp\(\) \{[\s\S]*?\n\}/)[0];
  assert.match(ap, /apManual \|\| WiFi\.status\(\) != WL_CONNECTED/);
  assert.match(ap, /!wanted && apRunning[\s\S]*WiFi\.softAPdisconnect\(false\)/);
  assert.doesNotMatch(ap, /WiFi\.softAPdisconnect\(true\)/);
  assert.match(ap, /wanted && !apRunning && apStorageReady/);
  assert.match(ap, /WiFi\.softAP\("DeskFlow", apPassword\.c_str\(\)/);
  assert.match(source, /prefs\.putString\("ap_pass", apPassword\) != 16/);
  assert.match(source, /prefs\.getString\("ap_pass", ""\) != apPassword/);
  assert.match(source, /SSID: DeskFlow/);
  assert.match(source, /Wi-Fi disconnected/);
  assert.match(source, /Manual AP enabled/);
  assert.doesNotMatch(source, /addLog\([^\n]*apPassword/);
  const scan = source.match(/void handleScanWifi\(\) \{[\s\S]*?\n\}/)[0];
  const saved = source.match(/void handleGetSavedWifi\(\) \{[\s\S]*?\n\}/)[0];
  assert.match(scan, /ssidValue\.set\(ssid\);\s*serializeJson\(ssidValue, encodedSsid\)/);
  assert.doesNotMatch(scan, /serializeJson\(ssidValue, json\)/);
  assert.match(saved, /serializeJson\(arr\[i\]\["ssid"\], encodedSsid\)/);
  assert.doesNotMatch(saved, /serializeJson\(arr\[i\]\["ssid"\], json\)/);
  assert.doesNotMatch(saved, /\["pass"\]/);

  const functions = source.match(/    function loadSavedWifi\(\) \{[\s\S]*?\n    function saveBroker\(\)/)[0]
    .replace(/    function saveBroker\(\)$/, '');
  const ssids = ['ordinary', `quote'"\\`, '<img src=x onerror=alert(1)>', 'Việt Nam & café', 'line\nfeed'];
  const requests = [];
  const box = {children: [], set innerHTML(value) { this.children = []; }, appendChild(child) { this.children.push(child); }};
  const select = {children: [], value: '', set innerHTML(value) { this.children = []; }, appendChild(child) { this.children.push(child); }};
  const elements = {savedWifiList: box, wifiList: select, wifiPass: {value: 'p&=word'}};
  const document = {
    getElementById(id) { return elements[id]; },
    createElement(tag) {
      return {tag, children: [], appendChild(child) { this.children.push(child); },
        addEventListener(event, callback) { this[event] = callback; },
        set innerHTML(value) { throw new Error('SSID rendered as HTML'); }};
    }
  };
  const fetch = url => {
    requests.push(url);
    return Promise.resolve({json: () => Promise.resolve(url === '/api/get_saved_wifi'
      ? ssids.map(ssid => ({ssid})) : ssids.map(ssid => ({ssid, rssi: -42}))) });
  };
  const context = vm.createContext({document, fetch, confirm: () => true, alert: () => {}});
  vm.runInContext(functions, context);
  const flush = () => new Promise(resolve => setImmediate(resolve));
  context.loadSavedWifi();
  context.scanWifi();
  await flush();
  assert.strictEqual(box.children.length, ssids.length);
  assert.strictEqual(select.children.length, ssids.length);
  for (let i = 0; i < ssids.length; i++) {
    const [label, button] = box.children[i].children;
    assert.strictEqual(label.textContent, '📶 ' + ssids[i]);
    assert.strictEqual(select.children[i].value, ssids[i]);
    assert.strictEqual(select.children[i].innerText, ssids[i] + ' (-42 dBm)');
    button.click();
    assert.strictEqual(requests.at(-1), '/api/delete_wifi?ssid=' + encodeURIComponent(ssids[i]));
  }
  select.value = ssids[1];
  context.connectWifi();
  assert.strictEqual(requests.at(-1), '/api/connect_wifi?ssid=' + encodeURIComponent(ssids[1]) + '&pass=p%26%3Dword');
  await flush();
  console.log(`PASS ${sketch}`);
}

(async () => {
  for (const sketch of ['khkt/khkt.ino', 'deskflow_s3/deskflow_s3.ino']) {
    await testSketch(path.join(__dirname, '..', sketch));
  }
})().catch(error => { console.error(error); process.exitCode = 1; });
