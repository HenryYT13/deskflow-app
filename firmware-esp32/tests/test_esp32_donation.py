#!/usr/bin/env python3
"""Host regression tests for ESP32-S3 & ESP32 Classic Donation QR screen & NVS offline cache."""

from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SKETCHES = [
    ROOT / "firmware-esp32/deskflow_s3/deskflow_s3.ino",
    ROOT / "firmware-esp32/khkt/khkt.ino",
]


def assert_contains(text: str, needle: str, label: str) -> None:
    if needle not in text:
        raise AssertionError(f"{label}: missing expected snippet {needle!r}")


def assert_not_contains(text: str, needle: str, label: str) -> None:
    if needle in text:
        raise AssertionError(f"{label}: forbidden hardcoded payment/secret string {needle!r}")


def verify_sketch(path: pathlib.Path) -> None:
    label = str(path.relative_to(ROOT))
    src = path.read_text(encoding="utf-8")

    # 1. Dedicated Donate screen in View Menu & navigation
    assert_contains(src, '{ "donate",    "19. Ủng hộ DeskFlow" }', label)
    assert_contains(src, '"19. Support DeskFlow"', label)
    assert_contains(src, "int activeViewMenuCount()", label)
    assert_contains(src, 'else if (srvStats.activeView == "donate")', label)
    assert_contains(src, "void drawDonateView(bool viewChanged)", label)
    assert_contains(src, "void drawDonateThanksOverlay()", label)

    # 2. Direct Settings entry + separate Settings toggle + NVS persistence
    assert_contains(src, 'tr("ỦNG HỘ DESKFLOW", "SUPPORT DESKFLOW")', label)
    assert_contains(src, 'tr("MÀN HÌNH ỦNG HỘ", "DONATE SCREEN")', label)
    assert_contains(src, 'prefs.putBool("donate_en", donateScreenEnabled)', label)
    assert_contains(src, 'prefs.getBool("donate_en", true)', label)
    assert_contains(src, "prevViewBeforeDonate", label)

    # 3. Offline NVS cache for unique VietQR session, bank, reference, stats & dedupe
    assert_contains(src, "void loadDonateCache()", label)
    assert_contains(src, "void saveDonateCache()", label)
    for key in ('"don_cfg"', '"don_id"', '"don_code"', '"don_sz"', '"don_bits"', '"don_ref"', '"don_bank"', '"don_cnt"', '"don_amt"', '"don_lcid"'):
        assert_contains(src, key, label)

    # 4. Device-scoped private MQTT topics + global stats
    assert_contains(src, "getDonationStationId()", label)
    assert_contains(src, '"/donation/session"', label)
    assert_contains(src, '"/donation/confirmed"', label)
    assert_contains(src, '"/donation/request"', label)
    assert_contains(src, '"deskflow/donation/stats"', label)
    assert_contains(src, 'tr("Đã nhận: ", "Received: ")', label)

    # 5. High-contrast ST7789 VietQR scaling & guaranteed >=4-module quiet zone
    assert_contains(src, "int cell = max(2, min(5, 184 / (donateQrSize + 8)));", label)
    assert_contains(src, "int quietPx = 4 * cell;", label)
    assert_contains(src, "tft->fillRect(cardX, cardY, cardW, cardW, 0xFFFF);", label)
    assert_contains(src, "0x0000", label)

    # 5b. Dedicated centered Bank line + separate centered non-truncated Reference line below QR
    assert_contains(src, "void drawCenteredFitText(", label)
    assert_contains(src, "drawCenteredFitText(donateBank, infoY, COL_WHITE, COL_BG, &infoY);", label)
    assert_contains(src, "drawCenteredFitText(donateReference, infoY, COL_AMBER, COL_BG, &infoY);", label)
    assert_not_contains(src, 'refLine += " • ";', label)

    # 6. No fixed amount prompt, no donor PII, no hardcoded banking/SePay secrets
    assert_contains(src, 'tr("Quét VietQR • Nhập số tiền tùy ý", "Scan VietQR • Enter any amount")', label)
    for forbidden in ("102888932897", "SEVQR", "SEPAY_DONATION_WEBHOOK_SECRET", "Apikey"):
        assert_not_contains(src, forbidden, label)

    # 7. Ensure drawDonateView never calls blocking delay()
    m = re.search(r"void drawDonateView\(bool viewChanged\)\s*\{.*?\n\}", src, flags=re.S)
    if not m:
        raise AssertionError(f"{label}: could not extract drawDonateView body")
    if "delay(" in m.group(0):
        raise AssertionError(f"{label}: drawDonateView must not call blocking delay()")


def verify_st7789_qr_geometry() -> None:
    """Verify integer scaling, >=4-module quiet zone, and 4 info lines fit cleanly above y=296 footer."""
    for qr_size in (21, 25, 29, 33, 37, 41, 45, 49):
        cell = max(2, min(5, 184 // (qr_size + 8)))
        quiet_px = 4 * cell
        card_w = qr_size * cell + quiet_px * 2
        card_bottom = 42 + card_w
        assert card_w <= 200, f"QR {qr_size} card too large for 4-line footer layout: card_w={card_w}"
        assert quiet_px >= 8, f"QR {qr_size} quiet zone too small: {quiet_px}px"
        assert cell >= 2, f"QR {qr_size} cell too small: {cell}px"
        # Bank (15px) + Reference (12..15px) + Instruction (15px) + Stats (15px) must stay above y=296
        assert card_bottom + 6 + 60 <= 296, f"QR {qr_size} collides with footer: bottom={card_bottom}"


def main() -> int:
    for sketch in SKETCHES:
        verify_sketch(sketch)
    verify_st7789_qr_geometry()
    print("ESP32-S3 and ESP32 Classic Donation QR screen, NVS cache, Settings toggle & geometry tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
