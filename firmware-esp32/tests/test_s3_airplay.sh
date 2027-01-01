#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/test_s3_airplay.XXXXXX")"
trap 'rm -rf "${TMP_DIR}"' EXIT

CFLAGS=(-std=c11 -Wall -Wextra -DDESKFLOW_HOST_TEST -DDESKFLOW_ENABLE_AIRPLAY=1 -I"${ROOT_DIR}/firmware-esp32/deskflow_s3")
cc "${CFLAGS[@]}" -c "${ROOT_DIR}/firmware-esp32/deskflow_s3/airplay_dmap.c" -o "${TMP_DIR}/dmap.o"
cc "${CFLAGS[@]}" -c "${ROOT_DIR}/firmware-esp32/deskflow_s3/airplay_raop.c" -o "${TMP_DIR}/raop.o"
cc -std=c11 -DDESKFLOW_HOST_TEST -DDESKFLOW_ENABLE_AIRPLAY=1 -I"${ROOT_DIR}/firmware-esp32/deskflow_s3" \
  -c "${ROOT_DIR}/firmware-esp32/deskflow_s3/airplay_alac.c" -o "${TMP_DIR}/alac.o"

c++ -std=c++17 -Wall -Wextra -Werror \
  -DDESKFLOW_HOST_TEST -DDESKFLOW_ENABLE_AUDIO=1 -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1 -DDESKFLOW_ENABLE_AIRPLAY=1 \
  -I"${ROOT_DIR}/firmware-esp32/tests/speaker_host" \
  -I"${ROOT_DIR}/firmware-esp32/deskflow_s3" \
  "${ROOT_DIR}/firmware-esp32/tests/test_s3_airplay.cpp" \
  "${ROOT_DIR}/firmware-esp32/deskflow_s3/audio_manager.cpp" \
  "${ROOT_DIR}/firmware-esp32/deskflow_s3/airplay_receiver.cpp" \
  "${ROOT_DIR}/firmware-esp32/deskflow_s3/memory_manager.cpp" \
  "${TMP_DIR}/dmap.o" "${TMP_DIR}/raop.o" "${TMP_DIR}/alac.o" \
  -o "${TMP_DIR}/test_s3_airplay"

"${TMP_DIR}/test_s3_airplay"
