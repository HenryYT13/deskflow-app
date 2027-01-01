#!/usr/bin/env bash
set -euo pipefail

# Build DeskFlow ESP32-S3 N16R8 (16 MB QIO Flash + 8 MB Octal PSRAM, 240 MHz)
# Override EXTRA_FLAGS to enable MicroSD / I2S Audio at compile time, e.g.:
#   EXTRA_FLAGS="-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SKETCH_DIR="${ROOT_DIR}/firmware-esp32/deskflow_s3"
OUT_DIR="${1:-${ROOT_DIR}/artifacts/firmware-s3}"
FQBN="${DESKFLOW_S3_FQBN:-esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=custom,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc}"
EXTRA_FLAGS="${EXTRA_FLAGS:-}"

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "ERROR: arduino-cli is not installed in PATH." >&2
  exit 127
fi

mkdir -p "${OUT_DIR}"
BUILD_DIR="$(mktemp -d)"
trap 'rm -rf "$BUILD_DIR"' EXIT
echo "Building DeskFlow ESP32-S3 (${FQBN}) -> ${OUT_DIR}"
if [[ -n "${EXTRA_FLAGS}" ]]; then
  arduino-cli compile \
    --library "${ROOT_DIR}/firmware-esp32/libraries/DeskFlowOta" \
    --build-path "${BUILD_DIR}" \
    --build-property upload.maximum_size=6553600 \
    --fqbn "${FQBN}" \
    --build-property "compiler.cpp.extra_flags=${EXTRA_FLAGS}" \
    --build-property "compiler.c.extra_flags=${EXTRA_FLAGS}" \
    --output-dir "${OUT_DIR}" \
    "${SKETCH_DIR}"
else
  arduino-cli compile \
    --library "${ROOT_DIR}/firmware-esp32/libraries/DeskFlowOta" \
    --build-path "${BUILD_DIR}" \
    --build-property upload.maximum_size=6553600 \
    --fqbn "${FQBN}" \
    --output-dir "${OUT_DIR}" \
    "${SKETCH_DIR}"
fi
