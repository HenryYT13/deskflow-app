#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT_DIR"

BIN="/tmp/test_s3_freeze_stability"
c++ -std=c++17 -Wall -Wextra -Werror \
  -DDESKFLOW_HOST_TEST=1 \
  firmware-esp32/tests/test_s3_freeze_stability.cpp \
  -o "$BIN"
"$BIN"
rm -f "$BIN"
