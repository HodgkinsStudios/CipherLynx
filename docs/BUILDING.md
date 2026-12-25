# CipherLynx — Build and installation

[Documentation index](README.md) · [Project README](../README.md)

**Project:** HodgkinsStudios CipherLynx | **Release:** v0.3.1 (experimental frontend update)

This is a native C++17 emulator with a standalone shared core (`libCipherLynxCore.so.1`) and a custom SDL2 desktop with GTK3 native dialogs (`CipherLynx`). Source also supports Code::Blocks. The build scripts do not download firmware or cartridges.

## Prerequisites

Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config python3 zlib1g-dev libsdl2-2.0-0 libgtk-3-0t64 libcairo2
```

SDL2 is required to launch the desktop; GTK3 is required for its native file/folder dialogs. Both are loaded at runtime, and their development headers are not required. On older Ubuntu releases install `libgtk-3-0` instead of `libgtk-3-0t64`. zlib is required for the core's ZIP cartridge support. The core and its headless tests can build without GTK3/SDL2.

## Two explicit build modes

### Emulator only (the normal v0.3.1 application build)

```bash
./build_emulator.sh
./build/emulator/CipherLynx
```

Builds the GUI and `libCipherLynxCore.so` only. Tests, internal static test library and diagnostic tools are **disabled**. This script requires a Linux desktop target; runtime libraries are checked when the app or dialog is opened. The core is stored next to the executable with an origin-relative runtime path.

### Full developer build and tests

```bash
./build_all.sh
```

Builds the shared core, all 71 CTest cases (with Python and tools enabled), the boot-probe/diagnostic tools, and the Linux SDL2 desktop, then runs all regression tests. Runtime libraries are not needed for the headless regression suite. CTest programs are kept outside production builds.

To repeat with custom settings:

```bash
CIPHERLYNX_BUILD_TYPE=Debug CIPHERLYNX_JOBS=4 ./build_all.sh
CIPHERLYNX_BUILD_DIR=/tmp/cipherlynx-runtime ./build_emulator.sh
```

Generated files live under `build/developer/` and `build/emulator/` by default. They are never part of the source checkpoint archive.

### Core-only SDK build (for integrators)

```bash
cmake -S . -B build/core -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF -DCIPHERLYNX_BUILD_TOOLS=ON \
  -DCIPHERLYNX_BUILD_FRONTEND=OFF
cmake --build build/core --target CipherLynxCore
```

The core exports ABI v1 and links against zlib; it has no GTK3 or SDL2 linkage. Public header: `include/cipherlynx/core_api.h`. Library export version script: `packaging/libCipherLynxCore.map`.

## Sanitizer verification

```bash
cmake -S . -B build/ubsan -DCMAKE_BUILD_TYPE=Debug \
  -DBUILD_TESTING=ON -DCIPHERLYNX_BUILD_TOOLS=ON \
  -DCIPHERLYNX_BUILD_FRONTEND=OFF \
  '-DCMAKE_C_FLAGS=-fsanitize=undefined -fno-sanitize-recover=all' \
  '-DCMAKE_CXX_FLAGS=-fsanitize=undefined -fno-sanitize-recover=all' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=undefined' \
  '-DCMAKE_SHARED_LINKER_FLAGS=-fsanitize=undefined'
cmake --build build/ubsan --parallel 2
ctest --test-dir build/ubsan --output-on-failure
```

## Cartridge and BIOS loading

Ordinary cartridges require a user-supplied 512-byte Atari Lynx BIOS through **File > Import Lynx BIOS**, then **File > Open ROM**. Valid BS93 RAM executables can launch with or without BIOS. The ROM chooser accepts `.lnx`, `.lyx`, `.rom`, `.bin`, `.o`, `.bll`, and `.zip`. ZIP archives must contain **exactly one** recognized cartridge file. Store and Deflate methods are supported; ZIP64, encrypted or split archives and multiple recognized ROMs are refused. The core enforces a 64 MiB ZIP and a 16 MiB expanded ROM limit, validates CRC-32, and does not extract ROMs to disk.

**Do not bundle BIOS, game images, screenshot captures from private cartridges, credentials or build caches.**

## Manual validation still required

GUI compilation and running a native interactive session are separate from headless core regression tests. Use `tests/MANUAL_SMOKE_CHECKLIST.md` on a Linux desktop with GTK3/SDL2 to check BIOS and game dialogs, video, audio, pause, gamepad hotplug/remapping, and exit behavior. Full game playability is not certified by automated tests.

Code::Blocks project files (`CipherLynx.workspace`, `CipherLynx_Core.cbp`, `CipherLynx_Frontend.cbp`) remain present for Ubuntu/Code::Blocks workflows. CMake is the canonical reproducible build definition.

## Optional Linux desktop installation

After a successful GUI build, you can install the application, shared core and icon/launcher under a chosen prefix:

```bash
cmake --install build/emulator --prefix "$HOME/.local"
```

The icon is installed under `share/icons/hicolor/256x256/apps/` and the desktop launcher under `share/applications/`. The installed executable uses an origin-relative library path; a simple run from `build/emulator/` does not require installation. See the verification report for local install smoke results. A real Ubuntu desktop still needs native-device validation.

The v0.3.1 desktop optionally loads `libcairo2` for system fonts; no Cairo development headers are needed. `CIPHERLYNX_BITMAP_TEXT=1` forces the fallback font for troubleshooting.
