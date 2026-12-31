#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_BIN="/tmp/deskflow_test_s3_audio_playback"

c++ -std=c++17 -O2 -Wall -Wextra \
  -DDESKFLOW_HOST_TEST=1 \
  -DDESKFLOW_ENABLE_AUDIO=1 \
  -DDESKFLOW_ENABLE_EXTERNAL_SPEAKER=1 \
  -DDESKFLOW_ENABLE_AIRPLAY=1 \
  -I"${ROOT_DIR}/tests/speaker_host" \
  -I"${ROOT_DIR}/deskflow_s3" \
  "${ROOT_DIR}/tests/test_s3_audio_playback.cpp" \
  "${ROOT_DIR}/deskflow_s3/audio_manager.cpp" \
  "${ROOT_DIR}/deskflow_s3/memory_manager.cpp" \
  "${ROOT_DIR}/deskflow_s3/alarm_tune.cpp" \
  -o "${OUT_BIN}"

(cd "${ROOT_DIR}/tests" && "${OUT_BIN}")
rm -f "${OUT_BIN}"
