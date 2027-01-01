#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
scratch="$(mktemp -d)"
trap 'rm -rf "$scratch"' EXIT
src="$root/deskflow_s3"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -DDESKFLOW_HOST_TEST \
  -I"$root/tests/speaker_host" -I"$src" "$root/tests/test_s3_speaker.cpp" \
  "$src/audio_manager.cpp" "$src/memory_manager.cpp" -o "$scratch/test_s3_speaker"
"$scratch/test_s3_speaker"
