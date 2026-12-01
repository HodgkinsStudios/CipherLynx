<div align="center">
  <img src="assets/branding/cipherlynx-logo.png" alt="CipherLynx — Atari Lynx emulator logo" width="420" />

  # CipherLynx

  **An experimental Atari Lynx emulator for Ubuntu Linux**

  *HodgkinsStudios · v0.2 developer preview*

  ![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
  ![Platform](https://img.shields.io/badge/Platform-Ubuntu%20Linux-E95420?logo=ubuntu)
  ![Build](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake)
  ![Release](https://img.shields.io/badge/Release-v0.2%20Experimental-7845BC)
</div>

---

CipherLynx is a C++17 emulator for the Atari Lynx handheld console, developed by HodgkinsStudios with an emphasis on hardware-level accuracy rather than game-specific workarounds. It includes a standalone shared-library core and GTK3/SDL2 desktop frontend.

> [!IMPORTANT]
> **v0.2 is an experimental developer preview.** Startup compatibility does not certify complete gameplay or cycle-exact emulation. Native desktop validation and independent physical hardware timing tests remain outstanding.

## Overview

| | |
|---|---|
| **Language** | C++17 |
| **Platform** | Ubuntu Linux · CMake and Code::Blocks |
| **Core library** | `libCipherLynxCore.so.1` · C ABI v1, 38 public functions |
| **Frontend** | GTK3 · SDL2 stereo audio and controller input |
| **Display** | Native 160 × 102 ARGB framebuffer |
| **Hardware models** | Lynx I and II selection through the core API; Lynx II default |
| **BIOS** | Genuine user-supplied 512-byte firmware for ordinary cartridges; optional for BS93 executables |

## What's new in v0.2?

- More accurate CPU instruction and interrupt timing, RAM overlays, timer and Suzy handshakes.
- Improved sprite scaling, collisions, palette loading and arithmetic; timed LCD raster events.
- Four-channel stereo audio, local ComLynx UART receive/transmit and turbo mode.
- AUDIN cartridge banking, persistent Microwire EEPROM saves and BS93 executable loading with or without BIOS.
- General Timer 6 correction that resolves a serial timeout observed in T-Tris.
- 68 automated regression cases, including 40 hardware-reference sprite CRC workloads checked in both renderer paths.

See the [changelog](CHANGELOG.md) and [hardware implementation](docs/HARDWARE.md) for details and remaining limitations.

## ROM compatibility

| Test | v0.2 result |
|---|---:|
| Original BIOS | **119/119 PASS** |
| Alternate BIOS | **119/119 PASS** |
| No BIOS (BS93 only) | **3/3 PASS** |
| No BIOS (ordinary cartridges) | 116 expected BIOS-required rejections |
| Release / Debug+UBSan regressions | **68/68 each** |

Results are for bounded startup or equivalent milestones, not certified full gameplay.

The [complete compatibility chart](docs/COMPATIBILITY.md) lists every tested ROM image, including alternate dumps, prototypes and demos, with separate original BIOS, alternate BIOS and no-BIOS results. No game or BIOS binaries are included.

## Quick start — Ubuntu

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config python3 zlib1g-dev libgtk-3-dev libsdl2-dev
./build_emulator.sh
./build/emulator/CipherLynx
```

The emulator-only build requires GTK3 and SDL2. For the full developer build, use `./build_all.sh` (includes regression tests and diagnostic tools). See [build instructions](docs/BUILDING.md) for the standalone core, Code::Blocks, sanitizer builds and desktop installation.

## Using the emulator

- **File → Load Lynx BIOS:** select your own legitimately obtained 512-byte boot ROM.
- **File → Load Atari Lynx ROM:** open a supported `.lnx`, `.lyx`, `.rom`, `.bin`, `.o`, `.bll` or single-ROM ZIP archive. Valid BS93 RAM executables may launch directly without firmware. Ordinary cartridges require real BIOS; there is no HLE replacement.
- **Config → Input:** configure keyboard and gamepad bindings. Desktop input/hotplug and sound remain to be validated interactively.

ZIP supports Store and Deflate; encrypted, ZIP64, split archives and archives with multiple recognized ROMs are rejected.

## Documentation

| Guide | Contents |
|---|---|
| [Compatibility](docs/COMPATIBILITY.md) | Full per-image BIOS matrix and testing scope |
| [Building](docs/BUILDING.md) | Dependencies, desktop/core builds, sanitizers and install |
| [Architecture](docs/ARCHITECTURE.md) | Core/frontend design and source layout |
| [Core C ABI](docs/CORE_API.md) | SDK, model selection and stereo integration |
| [Hardware](docs/HARDWARE.md) | Implemented subsystems, limitations and references |
| [Testing](docs/TESTING.md) | Regression and reproducible compatibility commands |
| [Release](docs/RELEASE.md) | v0.2 release scope and outstanding checks |
| [Changelog](CHANGELOG.md) | Release history |

## Source layout

```text
CipherLynx/
├── assets/              # Original logo and desktop icon
├── include/cipherlynx/  # Public C API
├── src/core/            # CPU, memory, Mikey, Suzy, cartridge and ABI
├── src/frontend/        # GTK3/SDL2 application
├── tests/               # Active regression suite and desktop checklist
├── tools/               # Optional diagnostic sources
├── docs/                # Consolidated documentation
├── packaging/           # Linux desktop integration and export map
└── build_*.sh           # Emulator and developer build entry points
```

## Contributions and responsible testing

See [CONTRIBUTING.md](CONTRIBUTING.md). Provide reproducible logs, expected versus observed behavior, and redistributable synthetic test programs. Do not attach commercial ROMs, BIOS files, private saves or credentials.

CipherLynx is an independent, unofficial emulator, not affiliated with or endorsed by Atari. Atari and Lynx are trademarks of their respective owners. A public redistribution license has not yet been selected by the maintainer.
