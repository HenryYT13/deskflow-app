#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP_BIN="$(mktemp /tmp/test_kntt_formulas.XXXXXX)"
trap 'rm -f "$TMP_BIN"' EXIT

g++ -std=c++17 -Wall -Wextra -Werror \
  -I"${ROOT_DIR}/libraries/DeskFlowOta/src" \
  "${ROOT_DIR}/tests/test_kntt_formulas.cpp" \
  -o "${TMP_BIN}"

"${TMP_BIN}"
