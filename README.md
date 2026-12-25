<p align="center">
  <img src="assets/branding/cipherlynx-logo.png" width="144" alt="CipherLynx logo" />
</p>
<h1 align="center">CipherLynx</h1>
<p align="center"><strong>Atari Lynx emulation for Linux</strong><br />C++17 / SDL2</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherLynx/releases/tag/v0.3.1"><img alt="Pre-release v0.3.1" src="https://img.shields.io/badge/version-v0.3.1-2563eb?style=flat-square" /></a>
  <img alt="Linux x86-64" src="https://img.shields.io/badge/platform-Linux%20x86--64-475569?style=flat-square" />
  <img alt="C++17" src="https://img.shields.io/badge/language-C%2B%2B17-00599C?style=flat-square" />
  <a href="docs/COMPATIBILITY.md"><img alt="Historical startup compatibility 119 of 119" src="https://img.shields.io/badge/startup-119%2F119-16803c?style=flat-square" /></a>
  <a href="docs/V031_VERIFICATION.md"><img alt="Regressions 71 of 71" src="https://img.shields.io/badge/regressions-71%2F71-16803c?style=flat-square" /></a>
</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherLynx/releases/tag/v0.3.1"><strong>Download</strong></a> ·
  <a href="docs/USER_GUIDE.md">User guide</a> ·
  <a href="docs/BUILDING.md">Build from source</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="CHANGELOG.md">Release notes</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

## Overview

CipherLynx is an Atari Lynx and Lynx II emulator for Linux written in C++17 with an SDL2 desktop frontend. Its standalone hardware core exposes a versioned C ABI.

| Startup compatibility (v0.2) | Regression tests (v0.3.1) | State and output comparisons (v0.3.1) |
| :---: | :---: | :---: |
| **119 / 119 (100%)** | **71 / 71** | **238 / 238** |

**Source version:** v0.3.1 (experimental prerelease).

**Platform support:** Linux (available), Windows and macOS (coming soon).

Startup results are historical. Deterministic comparisons do not establish full-game playability or cycle accuracy.

## Release highlights — v0.3.1

- Updated SDL2 desktop with System, Light and Dark themes and optional Cairo text rendering.
- Unified preferences, keyboard menu navigation and controller configuration.
- Preserved rotation, Lynx I and II profiles, save states, rewind, TAS, cheats and recording.
- Unified XDG-aware application data storage while preserving existing filenames and formats.
- Retained hardware execution, state encoding and all 46 public C ABI v1 functions.

[Release notes](docs/RELEASE.md) · [Changelog](CHANGELOG.md) · [Verification report](docs/V031_VERIFICATION.md)

## Desktop experience

The SDL2 frontend supports configurable controllers, native file dialogs, automatic and manual rotation, fullscreen modes, save states, rewind, TAS and recording. See the [user guide](docs/USER_GUIDE.md) for configuration and controls.

## Compatibility

| Historical v0.2 startup status | Original BIOS | Alternate BIOS |
|---|---:|---:|
| PASS | 119 | 119 |
| FAIL | 0 | 0 |
| **Total runnable images** | **119** | **119** |
| **PASS share** | **100.00%** | **100.00%** |

The tested collection contains 116 cartridges and three BS93 programs, including alternate dumps, prototypes and demos. Two additional firmware entries are excluded from the game totals. The collection is not exhaustive; additional releases, revisions and homebrew may remain untested. All compatibility percentages refer to this collection only. A PASS indicates a recognizable title, menu, gameplay or equivalent demo/diagnostic startup milestone, not a full playthrough.

### v0.3.1 regression comparisons

| Verification | Result |
|---|---:|
| Two-second startup — original BIOS cartridges and BIOS-free BS93 | **119 / 119 matched** |
| Two-second startup — alternate BIOS cartridges | **116 / 116 matched** |
| Framebuffer, stereo PCM, serialized state and restore/replay — both BIOS variants | **238 / 238 matched** |
| Selected 20-second probes — nine images, both BIOS variants | **18 / 18 matched** |

These are deterministic comparisons against v0.3.0 and do not replace the historical v0.2 startup judgments. All per-image SHA-256 evidence and methods are available in the linked reports.

[Complete compatibility register](docs/COMPATIBILITY.md) · [v0.3.1 verification](docs/V031_VERIFICATION.md)

## Hardware accuracy

| Diagnostic or regression check | Result |
|---|---:|
| Clean Release regression suite | **71 / 71 PASS** |
| Debug + UndefinedBehaviorSanitizer regression suite | **71 / 71 PASS** |
| Reconstructed hardware-measured sprite workloads | **40 workloads / 80 renderer-path comparisons** |
| Public C ABI symbols versus v0.3.0 | **46 / 46 preserved** |

The historical v0.2 Release and Debug+UBSan suites passed 68/68 tests each. Current hardware diagnostics cover CPU, Mikey, Suzy, cartridge, rendering and state behavior. The sprite workloads use published video and collision CRCs; they are internal reconstructions, not original external hardware test-ROM executions. These results do not constitute an overall hardware accuracy percentage.

The [accuracy documentation](docs/ACCURACY.md) identifies the diagnostic sources, test scope and reproduction procedures. A comprehensive scored external diagnostic ROM register has not been established.

[Hardware implementation and limitations](docs/HARDWARE.md) · [Testing and reproduction](docs/TESTING.md)

## Getting started

Download the Linux x86-64 ZIP and SHA256SUMS from [Releases](https://github.com/HodgkinsStudios/CipherLynx/releases/tag/v0.3.1). The current v0.3.1 package is a pre-release. For maximum compatibility, build from source on your own Ubuntu installation.

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config python3 zlib1g-dev libsdl2-2.0-0 libgtk-3-0t64 libcairo2
./build_emulator.sh
./build/emulator/CipherLynx
```

SDL2, GTK3 and optional Cairo are loaded at runtime; their development headers are not required. Older Ubuntu releases may use `libgtk-3-0` instead of `libgtk-3-0t64`. Use `./build_all.sh` for the full developer build, regression suite and diagnostic tools.

1. Select **File → Import Lynx BIOS** to import your own genuine 512-byte firmware.
2. Select **File → Open ROM** to open a cartridge or supported single-ROM ZIP archive.
3. Use **Settings → Controller Configuration** to customize keyboard and gamepad input.

Normal cartridges require original BIOS firmware; there is no HLE replacement. Valid BS93 RAM executables can launch without BIOS. No commercial ROMs or BIOS images are bundled.

[Build and installation guide](docs/BUILDING.md) · [User guide](docs/USER_GUIDE.md)

## Features

| Emulation | Desktop and integration |
|---|---|
| 65SC02 CPU; Lynx I and II hardware profiles (Lynx II default) | Keyboard/gamepad remapping and persistent preferences |
| Mikey timers, IRQs and four-channel stereo audio | Native 160 × 102 display, rotation and aspect-ratio/fullscreen modes |
| Suzy sprite rendering, collision, DMA and math | Five save-state slots, rewind, fast-forward and TAS |
| Genuine BIOS boot, BS93 RAM programs and cartridge EEPROM | RAM cheats, PNG screenshots and AVI capture |
| LNX, LYX, ROM, BIN, O, BLL and supported ZIP media | SDL2 desktop, native GTK3 dialogs, drag and drop |
| Local ComLynx UART behavior | Standalone shared core, C ABI v1 with 46 public functions |

The shared library is `libCipherLynxCore.so.1`; its public header is `include/cipherlynx/core_api.h`. CMake is the canonical build system, with Code::Blocks projects also provided.

## Controls

| Action | Default |
| :--- | :--- |
| Direction | Arrow keys |
| A / B | Z / X |
| Option 1 / Option 2 | 1 / 2 |
| Lynx Pause button | Enter |
| Display mode cycle / fullscreen toggle | Esc / F11 |
| Save / load / next slot | F5 / F8 / F6 |
| Screenshot | F9 |
| Start / stop AVI | F10 / F12 |
| Rewind / fast-forward | Hold R / T |
| Open ROM / keyboard menu navigation | Ctrl+O / Ctrl+F1 |
| Configure keyboard or controller | Settings → Controller Configuration |

If both controller D-pad axes are reversed, use **Settings → Invert Gamepad Directions**. The setting persists and does not affect keyboard controls. The digital D-pad takes priority over the left stick when pressed. See the [user guide](docs/USER_GUIDE.md) for configuration, save file locations and complete controls.

## Known limitations

- Exact CPU bus access, shared-bus arbitration, DRAM refresh, Suzy DMA/FIFO and LCD contention timing remain incomplete. Experimental LCD stalls are disabled by default.
- Exact analog audio, Timer 6 silicon timing, math edge cases and physical EEPROM behavior require additional hardware validation.
- ComLynx currently models local UART behavior; external peers and cable transport are not implemented.
- Save states require matching media, firmware and hardware model. Rewind and TAS have EEPROM and recording constraints; see the user guide.
- ZIP supports Store and Deflate with exactly one recognized ROM. Encrypted, ZIP64, split or multi-ROM archives are rejected.
- Virtual X11 desktop smoke tests passed, but native desktop/high-DPI, physical gamepad/hotplug, actual audio playback and extended gameplay remain unverified. Commercial compatibility is startup-based, not full-game playability.

## Documentation

| Getting started | Technical reference |
|---|---|
| [User guide](docs/USER_GUIDE.md) | [Core architecture](docs/ARCHITECTURE.md) |
| [Build and installation](docs/BUILDING.md) | [Hardware accuracy](docs/HARDWARE.md) |
| [Frontend port](docs/FRONTEND_PORT.md) | [Core C ABI](docs/CORE_API.md) |
| [Release notes](docs/RELEASE.md) | [Compatibility](docs/COMPATIBILITY.md) |
| [Changelog](CHANGELOG.md) | [Testing](docs/TESTING.md) |
| [Release procedure](docs/RELEASING.md) | [v0.3.1 verification](docs/V031_VERIFICATION.md) |

See the [documentation index](docs/README.md) for additional technical references.

## Reporting issues

Please include the CipherLynx version, Linux distribution, selected Lynx model, ROM SHA-256, expected and observed behavior, and steps to reproduce. For BIOS-related issues, include the firmware SHA-256 rather than the firmware itself.

Search [existing issues](https://github.com/HodgkinsStudios/CipherLynx/issues) and see [CONTRIBUTING.md](CONTRIBUTING.md) before reporting. Do not attach copyrighted ROMs, firmware, private saves or credentials.

## Acknowledgements

CipherLynx benefits from independent hardware documentation, reference implementations and the Atari Lynx development and preservation community.

| Project | Contribution |
| :--- | :--- |
| [Atari Lynx Hardware Reference](https://github.com/asterick/atari-lynx-hardware-reference) | Consolidated hardware specifications for CPU, system bus, Mikey, Suzy, LCD, audio and cartridge behavior. |
| [Lynx hardware tests](https://github.com/drhelius/lynx-tests) | Published sprite video/collision CRCs used in reconstructed regression workloads. |
| [Handy](https://github.com/libretro/libretro-handy) | Independent behavioral cross-checks for sprite geometry, collision semantics and timers. |
| [CipherNES](https://github.com/HodgkinsStudios/CipherNES) and [CipherSMS](https://github.com/HodgkinsStudios/CipherSMS) | Reused desktop UI components and the shared Cipher emulator frontend design. |

For additional references and attribution, see [Hardware documentation](docs/HARDWARE.md) and [Third-party notices](third_party/NOTICE.md).

## License

A public redistribution license for CipherLynx as a whole has not yet been selected by HodgkinsStudios. Reused CipherNES and CipherSMS UI portions retain their respective MIT notices; see [third-party notices](third_party/NOTICE.md). No commercial game ROMs or BIOS images are included.

Atari and Lynx are trademarks of their respective owners. CipherLynx is an independent project and is not affiliated with or endorsed by Atari.
