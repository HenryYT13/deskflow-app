#!/usr/bin/env bash
set -euo pipefail

# Build DeskFlow ESP32 Classic (ESP32-WROOM-32, 4 MB Flash, min_spiffs)
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SKETCH_DIR="${ROOT_DIR}/firmware-esp32/khkt"
OUT_DIR="${1:-${ROOT_DIR}/artifacts/firmware-classic}"
FQBN="${DESKFLOW_CLASSIC_FQBN:-esp32:esp32:esp32:PartitionScheme=min_spiffs}"

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "ERROR: arduino-cli is not installed in PATH." >&2
  exit 127
fi

mkdir -p "${OUT_DIR}"
BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT
echo "Building DeskFlow ESP32 Classic (${FQBN}) -> ${OUT_DIR}"
arduino-cli compile \
  --library "${ROOT_DIR}/firmware-esp32/libraries/DeskFlowOta" \
  --build-path "${BUILD_DIR}" \
  --fqbn "${FQBN}" \
  --output-dir "${OUT_DIR}" \
  "${SKETCH_DIR}"
