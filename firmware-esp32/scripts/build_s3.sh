#!/usr/bin/env bash
set -euo pipefail

# Build DeskFlow ESP32-S3 N16R8 (16 MB QIO Flash + 8 MB Octal PSRAM, 240 MHz)
# Override EXTRA_FLAGS to enable MicroSD / I2S Audio at compile time, e.g.:
#   EXTRA_FLAGS="-DDESKFLOW_ENABLE_SDCARD=1 -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SKETCH_DIR="${ROOT_DIR}/firmware-esp32/deskflow_s3"
LIBRARIES_DIR="${ROOT_DIR}/firmware-esp32/libraries"
OUT_DIR="${1:-${ROOT_DIR}/artifacts/firmware-s3}"
# Preserve the device's existing 16 MB default_16MB SPIFFS layout.
FQBN="${DESKFLOW_S3_FQBN:-esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=custom,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc}"
PARTITIONS_FILE="${DESKFLOW_S3_PARTITIONS_FILE:-${SKETCH_DIR}/partitions.csv}"
EXTRA_FLAGS="${EXTRA_FLAGS:-}"

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "ERROR: arduino-cli is not installed in PATH." >&2
  exit 127
fi

mkdir -p "${OUT_DIR}"
if [[ ! -f "${PARTITIONS_FILE}" ]]; then
  echo "ERROR: partition table not found: ${PARTITIONS_FILE}" >&2
  exit 1
fi

echo "Building DeskFlow ESP32-S3 (${FQBN}) -> ${OUT_DIR}"
if [[ -n "${EXTRA_FLAGS}" ]]; then
  arduino-cli compile \
    --fqbn "${FQBN}" \
    --libraries "${LIBRARIES_DIR}" \
    --build-property "build.partitions=${PARTITIONS_FILE}" \
    --build-property "compiler.cpp.extra_flags=${EXTRA_FLAGS}" \
    --build-property "compiler.c.extra_flags=${EXTRA_FLAGS}" \
    --output-dir "${OUT_DIR}" \
    "${SKETCH_DIR}"
else
  arduino-cli compile \
    --fqbn "${FQBN}" \
    --libraries "${LIBRARIES_DIR}" \
    --build-property "build.partitions=${PARTITIONS_FILE}" \
    --output-dir "${OUT_DIR}" \
    "${SKETCH_DIR}"
fi
