<div align="center">
  <img src="assets/branding/cipherlynx-logo.png" alt="CipherLynx — Atari Lynx emulator logo" width="420" />

  # CipherLynx

  **Hardware-focused Atari Lynx emulation for Ubuntu Linux**

  *HodgkinsStudios · v0.3.1 frontend update*

  ![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
  ![Platform](https://img.shields.io/badge/Platform-Ubuntu%20Linux-E95420?logo=ubuntu)
  ![Build](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake)
  ![Release](https://img.shields.io/badge/Release-v0.3.1%20Frontend-7845BC)
</div>

---

CipherLynx is a C++17 emulator for the Atari Lynx handheld console, developed by HodgkinsStudios with an emphasis on hardware-level accuracy rather than game-specific workarounds. It includes a standalone shared-library core and custom SDL2 desktop frontend with GTK3 native file dialogs.

> [!IMPORTANT]
> **v0.3.1 is an experimental frontend-focused update.** Startup compatibility does not certify complete gameplay or cycle-exact emulation. Native desktop validation and independent physical hardware timing tests remain outstanding.

## Overview

| | |
|---|---|
| **Language** | C++17 |
| **Platform** | Ubuntu Linux · CMake and Code::Blocks |
| **Core library** | `libCipherLynxCore.so.1` · C ABI v1, 46 public functions |
| **Frontend** | CipherNES-style SDL2 UI · optional Cairo fonts · runtime-loaded GTK3 dialogs · stereo PCM |
| **Display** | Native 160 × 102 ARGB framebuffer |
| **Hardware models** | Lynx I and II selection in desktop and core API; Lynx II default |
| **BIOS** | Genuine user-supplied 512-byte firmware required for normal cartridge use |

## What's new in v0.3.1?

- CipherNES-inspired desktop using its actual theme tokens and optional Cairo system-font renderer, with light/dark/system appearance, compact menus, persistent status-bar preference and original Lynx branding.
- Six organized menus, categorized Preferences, keyboard menu navigation (Ctrl+F1), shortcut reference and updated controller, hardware, cheat and About screens.
- Preserved aspect-ratio/fullscreen modes, rotation, both Lynx hardware profiles, keyboard/gamepad input, stereo audio, Mikey channels, five save-state slots, rewind, fast-forward, TAS, RAM cheats, PNG and AVI recording.
- Shared application-data resolver for core and frontend, defaulting to `~/.local/share/HodgkinsStudios/CipherLynx`; valid absolute `XDG_DATA_HOME` overrides are honored. Existing storage filenames and formats remain intact.
- No hardware execution changes; public C ABI major 1 and all 46 exported functions retained.

See the [user guide](docs/USER_GUIDE.md), [frontend port notes](docs/FRONTEND_PORT.md) and [changelog](CHANGELOG.md).

## Compatibility and verification

| Historical startup milestone (v0.2) | Result |
|---|---:|
| Original BIOS | **119/119 PASS** |
| Alternate BIOS | **119/119 PASS** |
| Release / Debug+UBSan regressions | **68/68 each** |

The historical compatibility chart is kept intact; those results establish observed startup milestones, not full gameplay or cycle accuracy.

| v0.3.1 release verification | Result |
|---|---:|
| Clean Release regression suite | **71/71** |
| Debug + UndefinedBehaviorSanitizer regression suite | **71/71** |
| Two-second startup comparison (original BIOS / BIOS-free BS93) | **119/119 matched** |
| Two-second startup comparison (alternate BIOS, LNX only) | **116/116 matched** |
| Framebuffer, stereo PCM and serialized-state/replay comparison (both BIOS variants) | **238/238 matched** |
| Selected 20-second startup comparisons (nine images, both BIOSes) | **18/18 matched** |
| Public C ABI exports | **46/46 preserved** |

The v0.3.1 comparison covers 119 runnable images (116 cartridges and three BS93 programs); two additional collection entries are firmware, not games. These are deterministic short-run comparisons against v0.3.0, not fresh title-screen judgments. See [v0.3.1 verification](docs/V031_VERIFICATION.md) for methods, limitations and per-image SHA-256 evidence.

The [complete compatibility chart](docs/COMPATIBILITY.md) lists every tested ROM image, including alternate dumps, prototypes and demos, with full SHA-256 hashes and separate original BIOS and alternate BIOS results. No game or BIOS binaries are included.

## Quick start — Ubuntu

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config python3 zlib1g-dev libsdl2-2.0-0 libgtk-3-0t64 libcairo2
./build_emulator.sh
./build/emulator/CipherLynx
```

The desktop loads SDL2, GTK3 and optional Cairo at runtime; development headers are not required. On older Ubuntu versions use `libgtk-3-0` instead of `libgtk-3-0t64`. For the full developer build, use `./build_all.sh` (includes regression tests and diagnostic tools). See [build instructions](docs/BUILDING.md) for the standalone core, Code::Blocks, sanitizer builds and desktop installation.

## Using the emulator

- **File → Import Lynx BIOS:** select your own legitimately obtained 512-byte boot ROM.
- **File → Open ROM:** open a supported `.lnx`, `.lyx`, `.rom`, `.bin`, `.o`, `.bll` or single-ROM ZIP archive. Load the genuine BIOS first for normal cartridge use; there is no HLE replacement. See the [core API](docs/CORE_API.md) for BS93 development executable support.
- **Settings → Controller Configuration:** configure keyboard and gamepad bindings. Use ESC to cycle windowed/fullscreen/stretched, or F11 to toggle fullscreen. See the [user guide](docs/USER_GUIDE.md) for recording, states, rewind and other controls.

ZIP supports Store and Deflate; encrypted, ZIP64, split archives and archives with multiple recognized ROMs are rejected.

## Documentation

| Guide | Contents |
|---|---|
| [User guide](docs/USER_GUIDE.md) | Menus, controls, files and frontend features |
| [Frontend port](docs/FRONTEND_PORT.md) | CipherNES desktop and preserved Lynx features |
| [Compatibility](docs/COMPATIBILITY.md) | Full per-image BIOS matrix and testing scope |
| [Building](docs/BUILDING.md) | Dependencies, desktop/core builds, sanitizers and install |
| [Architecture](docs/ARCHITECTURE.md) | Core/frontend design and source layout |
| [Core C ABI](docs/CORE_API.md) | SDK, model selection and stereo integration |
| [Hardware](docs/HARDWARE.md) | Implemented subsystems, limitations and references |
| [Testing](docs/TESTING.md) | Regression and reproducible compatibility commands |
| [Release notes](docs/RELEASE.md) | v0.3.1 changes and verification scope |
| [Release procedure](docs/RELEASING.md) | Local package and explicitly authorized manual release |
| [v0.3.1 verification](docs/V031_VERIFICATION.md) | Reproducible regression and comparison evidence |
| [Changelog](CHANGELOG.md) | Release history |

## Source layout

```text
CipherLynx/
├── assets/              # Original logo and desktop icon
├── include/cipherlynx/  # Public C API
├── src/common/          # Shared application data paths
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

## Troubleshooting

If both D-pad axes are reversed on your controller, select **Settings → Invert Gamepad Directions**. The setting persists and does not affect keyboard controls. The digital D-pad overrides the left stick while pressed.
