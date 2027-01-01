#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT_DIR="${1:-${ROOT_DIR}/artifacts/firmware-s3-audio-matrix}"
FQBN="${DESKFLOW_S3_FQBN:-esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=custom,CPUFreq=240,USBMode=hwcdc,CDCOnBoot=cdc}"
export PATH="${HOME}/.local/bin:${PATH}"

if ! command -v arduino-cli >/dev/null 2>&1; then
  echo "ERROR: arduino-cli is not installed in PATH." >&2
  exit 127
fi

mkdir -p "${OUT_DIR}"
{
  echo "arduino-cli $(arduino-cli version)"
  arduino-cli core list
  arduino-cli lib list
} > "${OUT_DIR}/toolchain.txt"

FLASH_MAP="${OUT_DIR}/flash_offsets.txt"
cat > "${FLASH_MAP}" <<'EOF'
ESP32-S3 Arduino-ESP32 3.x flash layout (N16R8, custom partitions.csv)
  0x0      bootloader          deskflow_s3.ino.bootloader.bin
  0x8000   partition table     deskflow_s3.ino.partitions.bin
  0xe000   boot_app0           boot_app0.bin (Arduino core)
  0x10000  application (app0)  deskflow_s3.ino.bin
Merged image: deskflow_s3.ino.merged.bin (esptool write_flash 0x0)
EOF

SUMS="${OUT_DIR}/SHA256SUMS.txt"
: > "${SUMS}"

build_one() {
  local port="$1"
  local spi_hz="$2"
  local name="i2s${port}_spi$((spi_hz / 1000000))mhz"
  local dest="${OUT_DIR}/${name}"
  local log="${dest}/compile.log"
  mkdir -p "${dest}"
  echo "Building ${name}"
  local flags="-DDESKFLOW_AUDIO_I2S_PORT=${port} -DDESKFLOW_TFT_SPI_HZ=${spi_hz}UL"
  set +e
  EXTRA_FLAGS="${flags}" "${ROOT_DIR}/firmware-esp32/scripts/build_s3.sh" "${dest}" > "${log}" 2>&1
  local rc=$?
  set -e
  echo "exit=${rc}" >> "${log}"
  if [[ ${rc} -ne 0 ]]; then
    echo "FAILED ${name} (see ${log})" >&2
    return ${rc}
  fi
  (
    cd "${dest}"
    shopt -s nullglob
    for f in deskflow_s3.ino.bin deskflow_s3.ino.elf deskflow_s3.ino.merged.bin deskflow_s3.ino.bootloader.bin deskflow_s3.ino.partitions.bin; do
      if [[ -f "${f}" ]]; then
        shasum -a 256 "${f}" | awk -v p="${name}" '{print $1 "  " p "/" $2}'
      fi
    done
  ) >> "${SUMS}"
}

build_one 0 80000000
build_one 0 40000000
build_one 0 20000000
build_one 1 80000000
build_one 1 40000000
build_one 1 20000000

echo "Matrix complete: ${OUT_DIR}"
