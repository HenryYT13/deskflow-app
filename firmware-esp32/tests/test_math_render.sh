#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$(mktemp /tmp/test_math_render.XXXXXX)"
trap 'rm -f "$OUT"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror \
  -I"$ROOT/firmware-esp32/libraries/DeskFlowOta/src" \
  "$ROOT/firmware-esp32/tests/test_math_render.cpp" \
  -o "$OUT"
"$OUT"
