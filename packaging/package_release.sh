#!/usr/bin/env bash
# Build a clean, relocatable desktop ZIP; never publishes or contacts GitHub.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION=0.3.1
BUILD_DIR="${CIPHERLYNX_BUILD_DIR:-$ROOT/build/release}"
DIST="${1:-$ROOT/dist}"
mkdir -p "$DIST"
DIST="$(cd "$DIST" && pwd)"
NAME="CipherLynx-v${VERSION}-Linux-$(uname -m)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_BUILD_TYPE=Release -DCIPHERLYNX_BUILD_FRONTEND=ON \
    -DCIPHERLYNX_REQUIRE_FRONTEND=ON -DBUILD_TESTING=OFF -DCIPHERLYNX_BUILD_TOOLS=OFF
cmake --build "$BUILD_DIR" --parallel "${CIPHERLYNX_JOBS:-2}" --target CipherLynx CipherLynxCore
p="$WORK/$NAME"
cmake --install "$BUILD_DIR" --prefix "$WORK/install"
mkdir -p "$p/bin" "$p/lib"
cp "$WORK/install/bin/CipherLynx" "$p/bin/"
cp -L "$WORK/install/lib/libCipherLynxCore.so.1" "$p/lib/"
cp "$ROOT/CHANGELOG.md" "$ROOT/docs/USER_GUIDE.md" "$ROOT/docs/V031_VERIFICATION.md" "$p/"
cp -r "$ROOT/assets" "$ROOT/third_party" "$p/"
cat > "$p/START_HERE.txt" <<TEXT
CipherLynx v${VERSION} — Linux $(uname -m)
Keep the bin/ and lib/ directories in their original relative layout.
Install SDL2, GTK3, zlib, libstdc++ and optional Cairo runtime libraries.
Ubuntu 24.04: sudo apt install libsdl2-2.0-0 libgtk-3-0t64 zlib1g libstdc++6 libcairo2
Run ./bin/CipherLynx. Import your own Lynx BIOS and ROMs.
If both gamepad axes are reversed, use Settings > Invert Gamepad Directions.
Data defaults to ~/.local/share/HodgkinsStudios/CipherLynx.
Build from source on systems with incompatible runtime library versions.
TEXT
# Ensure the archive has no build-machine absolute search paths.
runpath="$(readelf -d "$p/bin/CipherLynx" | sed -n 's/.*Library runpath: \[\(.*\)\].*/\1/p')"
if [[ "$runpath" != '$ORIGIN/../lib' ]]; then
    printf 'Unexpected runtime library search path: %s\n' "$runpath" >&2
    exit 1
fi
# Check the copied binary can resolve its packaged core, not just the build tree.
(cd "$p" && env -u LD_LIBRARY_PATH ./bin/CipherLynx --help)
(cd "$WORK" && zip -qr "$NAME.zip" "$NAME")
unzip -tq "$WORK/$NAME.zip"
mv -f "$WORK/$NAME.zip" "$DIST/$NAME.zip"
printf 'Package: %s/%s.zip\n' "$DIST" "$NAME"
