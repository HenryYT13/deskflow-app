#!/usr/bin/env python3
"""Verify ESP32-S3 and ESP32 Classic partition table layout compatibility with DeskFlow OTA."""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

EXPECTED_S3_PARTITIONS = [
    ("nvs", "data", "nvs", 0x009000, 0x005000),
    ("otadata", "data", "ota", 0x00E000, 0x002000),
    ("app0", "app", "ota_0", 0x010000, 0x640000),
    ("app1", "app", "ota_1", 0x650000, 0x640000),
    ("spiffs", "data", "spiffs", 0xC90000, 0x360000),
    ("coredump", "data", "coredump", 0xFF0000, 0x010000),
]


def parse_csv(path: Path):
    rows = []
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = [p.strip() for p in line.split(",")]
        name, ptype, subtype, offset_s, size_s = parts[:5]
        rows.append((name, ptype, subtype, int(offset_s, 0), int(size_s, 0)))
    return rows


def main() -> None:
    s3_csv = ROOT / "deskflow_s3" / "partitions.csv"
    rows = parse_csv(s3_csv)
    assert rows == EXPECTED_S3_PARTITIONS, f"S3 partition table mismatch!\nActual:   {rows}\nExpected: {EXPECTED_S3_PARTITIONS}"

    # Verify non-overlapping, aligned, and fits 16 MB flash exactly
    prev_end = 0x8000
    for name, ptype, _sub, offset, size in rows:
        assert offset >= prev_end, f"Partition {name} overlaps previous end 0x{prev_end:x}"
        assert size > 0 and (size % 0x1000) == 0, f"Partition {name} size not 4KB-aligned"
        if ptype == "app":
            assert (offset % 0x10000) == 0, f"App partition {name} offset 0x{offset:x} not 64KB-aligned"
        prev_end = offset + size
    assert prev_end == 0x1000000, f"Expected 16 MB total (0x1000000), got 0x{prev_end:x}"

    # Verify DeskFlowOta.h slot caps match both Classic min_spiffs (0x1E0000) and S3 custom (0x640000)
    ota_h = (ROOT / "libraries/DeskFlowOta/src/DeskFlowOta.h").read_text(encoding="utf-8")
    assert re.search(r"Target::classic\s*\?\s*0x1e0000\s*:\s*0x640000", ota_h, re.I), (
        "DeskFlowOta.h slotSize() does not match expected Classic (0x1e0000) / S3 (0x640000) limits"
    )

    # Verify build_s3.sh upload.maximum_size matches 0x640000 (6553600)
    build_s3 = (ROOT / "scripts/build_s3.sh").read_text(encoding="utf-8")
    assert "upload.maximum_size=6553600" in build_s3, "build_s3.sh upload.maximum_size mismatch"

    print("Partition table & OTA slot compatibility checks passed (S3 16MB custom + Classic min_spiffs)")


if __name__ == "__main__":
    main()
