#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP_BIN="$(mktemp /tmp/test_local_webserver_and_wifi_qr.XXXXXX)"
trap 'rm -f "$TMP_BIN"' EXIT

g++ -std=c++17 -Wall -Wextra -Werror \
  -I"${ROOT_DIR}/libraries/DeskFlowOta/src" \
  "${ROOT_DIR}/tests/test_local_webserver_and_wifi_qr.cpp" \
  -o "${TMP_BIN}"

"${TMP_BIN}"

python3 - "${ROOT_DIR}" <<'PY'
import pathlib
import re
import sys

root = pathlib.Path(sys.argv[1])
sketches = [
    root / "deskflow_s3" / "deskflow_s3.ino",
    root / "khkt" / "khkt.ino",
]

for sk in sketches:
    src = sk.read_text(encoding="utf-8")
    name = sk.name

    # 1. Local HTTP server hardening & recovery
    assert "DeskFlowWebServer server(80);" in src, f"{name}: missing DeskFlowWebServer"
    assert "server.send_P(200, \"text/html; charset=utf-8\", HTML_PAGE);" in src, (
        f"{name}: handleRoot must stream HTML_PAGE via send_P without 22KB heap copy"
    )
    assert "server.send(200, \"text/html\", HTML_PAGE)" not in src, (
        f"{name}: legacy heap-copying server.send(HTML_PAGE) still present"
    )
    assert "void ensureLocalHttpServer(" in src, f"{name}: missing ensureLocalHttpServer"
    assert "void serviceLocalHttpServer(" in src, f"{name}: missing serviceLocalHttpServer"
    assert "void ensureStationMdns(" in src, f"{name}: missing ensureStationMdns"
    assert "mdns_service_add(\"DeskFlow\", \"_http\", \"_tcp\", 80" in src, (
        f"{name}: missing _http._tcp mDNS registration"
    )
    assert "WiFi.setHostname(\"deskflow\")" in src, f"{name}: missing STA hostname"
    assert "server.on(\"/api/health\", handleApiHealth)" in src, f"{name}: missing /api/health"
    assert "server.onNotFound(handleNotFound)" in src, f"{name}: missing onNotFound handler"
    assert "ARDUINO_EVENT_WIFI_AP_START" in src and "ARDUINO_EVENT_WIFI_AP_STOP" in src, (
        f"{name}: missing AP event handling for server/mDNS recovery"
    )
    assert "let pollBusy = false;" in src and "new AbortController()" in src, (
        f"{name}: HTML_PAGE must use sequential in-flight-guarded polling"
    )

    # 2. Wi-Fi & Portal QR code support
    assert "MENU_WIFI_INFO" in src, f"{name}: missing MENU_WIFI_INFO state"
    assert "void drawWifiQrScreen(" in src, f"{name}: missing drawWifiQrScreen"
    assert "formatWifiApQrPayload(" in src, f"{name}: missing AP Wi-Fi QR formatter"
    assert "formatLocalPortalUrl(" in src, f"{name}: missing local portal URL QR formatter"
    assert "computeQrLayout(" in src, f"{name}: missing integer QR layout helper"
    assert "ipChanged" in src, f"{name}: missing DHCP IP-change QR invalidation"

    # 3. Security invariant: home Wi-Fi password must NEVER be rendered in drawWifiQrScreen
    m = re.search(r"void drawWifiQrScreen\(bool isPopupOverlay\) \{[\s\S]*?\nvoid updateProvisioningAp", src)
    assert m, f"{name}: could not isolate drawWifiQrScreen"
    qr_fn = m.group(0)
    assert "wifiListJson" not in qr_fn, f"{name}: drawWifiQrScreen must never read saved Wi-Fi credentials"
    assert '["pass"]' not in qr_fn, f"{name}: drawWifiQrScreen must never access home Wi-Fi passwords"
    assert "WiFi.psk()" not in src, f"{name}: WiFi.psk() must never be exposed in firmware"

    print(f"PASS contract checks for {name}")
PY
