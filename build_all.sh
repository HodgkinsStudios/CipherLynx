#!/usr/bin/env bash
# Developer build: core, optional GTK/SDL frontend, diagnostic tools and all CTest suites.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${CIPHERLYNX_BUILD_DIR:-$ROOT/build/developer}"
BUILD_TYPE="${CIPHERLYNX_BUILD_TYPE:-Release}"
cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCIPHERLYNX_BUILD_FRONTEND=ON -DCIPHERLYNX_REQUIRE_FRONTEND=OFF \
  -DCIPHERLYNX_BUILD_TOOLS=ON -DBUILD_TESTING=ON
cmake --build "$BUILD_DIR" --parallel "${CIPHERLYNX_JOBS:-2}"
ctest --test-dir "$BUILD_DIR" --output-on-failure --parallel "${CIPHERLYNX_JOBS:-2}"
if [ ! -x "$BUILD_DIR/CipherLynx" ]; then
    printf '\nNOTE: GTK3/SDL2 headers missing: GUI was NOT built. Install libgtk-3-dev libsdl2-dev for a complete developer build.\n' >&2
fi
printf 'Developer build directory: %s\n' "$BUILD_DIR"
