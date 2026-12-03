<div align="center">
  <img src="assets/branding/cipherlynx-logo.png" alt="CipherLynx — Atari Lynx emulator logo" width="420" />

  # CipherLynx

  **An experimental Atari Lynx emulator for Ubuntu Linux**

  *HodgkinsStudios · v0.3 frontend update*

  ![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
  ![Platform](https://img.shields.io/badge/Platform-Ubuntu%20Linux-E95420?logo=ubuntu)
  ![Build](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake)
  ![Release](https://img.shields.io/badge/Release-v0.3%20Frontend-7845BC)
</div>

---

CipherLynx is a C++17 emulator for the Atari Lynx handheld console, developed by HodgkinsStudios with an emphasis on hardware-level accuracy rather than game-specific workarounds. It includes a standalone shared-library core and custom SDL2 desktop frontend with GTK3 native file dialogs.

> [!IMPORTANT]
> **v0.3 is an experimental frontend-focused update.** Startup compatibility does not certify complete gameplay or cycle-exact emulation. Native desktop validation and independent physical hardware timing tests remain outstanding.

## Overview

| | |
|---|---|
| **Language** | C++17 |
| **Platform** | Ubuntu Linux · CMake and Code::Blocks |
| **Core library** | `libCipherLynxCore.so.1` · C ABI v1, 46 public functions |
| **Frontend** | CipherSMS-style SDL2 UI · runtime-loaded GTK3 dialogs · stereo PCM |
| **Display** | Native 160 × 102 ARGB framebuffer |
| **Hardware models** | Lynx I and II selection in desktop and core API; Lynx II default |
| **BIOS** | Genuine user-supplied 512-byte firmware required for normal cartridge use |

## What's new in v0.3?

- Entire desktop rebuilt around the supplied CipherSMS visual style: dark menus, in-window controller/hardware/About panels, status bar and notifications.
- Windowed, aspect-preserving fullscreen and stretched fullscreen; integer scaling where possible, automatic cartridge rotation and manual rotation.
- Lynx I/II hardware selection, nine handheld buttons, configurable keyboard and hot-plug controllers, stereo output and four Mikey channel toggles.
- Five save-state slots, bounded rewind, slow motion and fast-forward, deterministic input recording/playback, PNG screenshots and stereo AVI capture.
- Per-image RAM cheat configuration, configurable AVI folder, persistent settings and migration of common legacy keyboard bindings.
- Eight additive core ABI functions for state snapshots, output controls, cartridge metadata and physical RAM writes. Existing ABI v1 and underlying hardware execution remain intact.

See the [user guide](docs/USER_GUIDE.md), [frontend port notes](docs/FRONTEND_PORT.md) and [changelog](CHANGELOG.md).

## ROM compatibility

| Test | v0.2 result |
|---|---:|
| Original BIOS | **119/119 PASS** |
| Alternate BIOS | **119/119 PASS** |
| Release / Debug+UBSan regressions | **68/68 each** |

The table preserves the inherited v0.2 startup/milestone results, not certified full gameplay. The final v0.3 Release build passes **70/70** CTest cases. The preceding v0.3 build separately verified 242 short-startup state round-trips and deterministic one-frame replays across 121 supplied images and two BIOS variants.

The [complete compatibility chart](docs/COMPATIBILITY.md) lists every tested ROM image, including alternate dumps, prototypes and demos, with full SHA-256 hashes and separate original BIOS and alternate BIOS results. No game or BIOS binaries are included.

## Quick start — Ubuntu

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config python3 zlib1g-dev libsdl2-2.0-0 libgtk-3-0t64
./build_emulator.sh
./build/emulator/CipherLynx
```

The desktop loads SDL2 and GTK3 at runtime; development headers are not required. On older Ubuntu versions use `libgtk-3-0` instead of `libgtk-3-0t64`. For the full developer build, use `./build_all.sh` (includes regression tests and diagnostic tools). See [build instructions](docs/BUILDING.md) for the standalone core, Code::Blocks, sanitizer builds and desktop installation.

## Using the emulator

- **File → Load Lynx BIOS:** select your own legitimately obtained 512-byte boot ROM.
- **File → Load Atari Lynx ROM:** open a supported `.lnx`, `.lyx`, `.rom`, `.bin`, `.o`, `.bll` or single-ROM ZIP archive. Load the genuine BIOS first for normal cartridge use; there is no HLE replacement. See the [core API](docs/CORE_API.md) for BS93 development executable support.
- **Configure → Controller Input:** configure keyboard and gamepad bindings. Use ESC to cycle windowed/fullscreen/stretched, or F11 to toggle fullscreen. See the [user guide](docs/USER_GUIDE.md) for recording, states, rewind and other controls.

ZIP supports Store and Deflate; encrypted, ZIP64, split archives and archives with multiple recognized ROMs are rejected.

## Documentation

| Guide | Contents |
|---|---|
| [User guide](docs/USER_GUIDE.md) | Menus, controls, files and frontend features |
| [Frontend port](docs/FRONTEND_PORT.md) | SMS parity and Lynx adaptations |
| [Compatibility](docs/COMPATIBILITY.md) | Full per-image BIOS matrix and testing scope |
| [Building](docs/BUILDING.md) | Dependencies, desktop/core builds, sanitizers and install |
| [Architecture](docs/ARCHITECTURE.md) | Core/frontend design and source layout |
| [Core C ABI](docs/CORE_API.md) | SDK, model selection and stereo integration |
| [Hardware](docs/HARDWARE.md) | Implemented subsystems, limitations and references |
| [Testing](docs/TESTING.md) | Regression and reproducible compatibility commands |
| [Release](docs/RELEASE.md) | v0.3 release scope and outstanding checks |
| [Changelog](CHANGELOG.md) | Release history |

## Source layout

```text
CipherLynx/
├── assets/              # Original logo and desktop icon
├── include/cipherlynx/  # Public C API
├── src/core/            # CPU, memory, Mikey, Suzy, cartridge and ABI
├── src/frontend/        # SDL2 desktop, GTK3 dialogs and host utilities
├── tests/               # Active regression suite and desktop checklist
├── tools/               # Optional diagnostic sources
├── docs/                # Consolidated documentation
├── packaging/           # Linux desktop integration and export map
└── build_*.sh           # Emulator and developer build entry points
```

## Contributions and responsible testing

See [CONTRIBUTING.md](CONTRIBUTING.md). Provide reproducible logs, expected versus observed behavior, and redistributable synthetic test programs. Do not attach commercial ROMs, BIOS files, private saves or credentials.

CipherLynx is an independent, unofficial emulator, not affiliated with or endorsed by Atari. Atari and Lynx are trademarks of their respective owners. A public redistribution license has not yet been selected by the maintainer.

Frontend reuse notices are in [third_party/NOTICE.md](third_party/NOTICE.md).

### Gamepad direction troubleshooting

If both D-pad axes are reversed on your controller, select **Input → Invert Gamepad Directions**. The setting persists and does not affect keyboard controls. The digital D-pad overrides the left stick while pressed.
