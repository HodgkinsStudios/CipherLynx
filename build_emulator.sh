#!/usr/bin/env bash
# Runtime-only build: SDL2 desktop emulator with GTK3 native dialogs + independent libCipherLynxCore.
# Never compiles test binaries, benchmark/diagnostic utilities or static test core.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${CIPHERLYNX_BUILD_DIR:-$ROOT/build/emulator}"
BUILD_TYPE="${CIPHERLYNX_BUILD_TYPE:-Release}"
cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCIPHERLYNX_BUILD_FRONTEND=ON -DCIPHERLYNX_REQUIRE_FRONTEND=ON \
  -DCIPHERLYNX_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF
cmake --build "$BUILD_DIR" --parallel "${CIPHERLYNX_JOBS:-2}" --target CipherLynx CipherLynxCore
printf 'Emulator: %s/CipherLynx\nCore: %s/libCipherLynxCore.so\n' "$BUILD_DIR" "$BUILD_DIR"
