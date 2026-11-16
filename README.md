<div align="center">
  <img src="assets/branding/cipherlynx-logo.png" alt="CipherLynx — Atari Lynx emulator logo" width="420" />

  # CipherLynx

  **An experimental Atari Lynx emulator for Ubuntu Linux**

  *HodgkinsStudios · v0.1 developer preview*

  ![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
  ![Platform](https://img.shields.io/badge/Platform-Ubuntu%20Linux-E95420?logo=ubuntu)
  ![Build](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake)
  ![Release](https://img.shields.io/badge/Release-v0.1%20Experimental-7845BC)
</div>

---

CipherLynx is a C++17 **work-in-progress emulator** for Atari's Lynx handheld console. It contains an independent shared-library core, a GTK3/SDL2 desktop frontend, a public C ABI, and automated subsystem tests. The project is being developed with a focus on hardware understanding and increasingly accurate emulation—not game-specific workarounds.

> [!IMPORTANT]
> **v0.1 is an experimental developer preview, not a compatibility-certified emulator.** Commercial games are **not yet certified fully playable**; timing, graphics, audio and peripheral accuracy are incomplete. Passing the internal tests does not establish full Lynx hardware compatibility. Native GUI build and interactive testing remain to be completed on a suitable Ubuntu desktop.

## Overview

| | |
|---|---|
| **Language** | C++17 core and native desktop application |
| **Platform** | Ubuntu Linux; CMake and Code::Blocks projects |
| **Core library** | `libCipherLynxCore.so.1` (public C ABI version 1, 34 exported `cl_*` functions) |
| **Desktop frontend** | GTK3 interface with SDL2 audio and controller input |
| **Display** | 160 × 102 ARGB output |
| **Development tests** | 30 internal CTest regressions passed in Release and Debug+UBSan during v0.1 preparation |
| **Release classification** | Experimental source/developer preview |

## What is implemented so far?

- Partial 65SC02 CPU interpreter, interrupts, RAM mapping and BIOS/cartridge startup.
- Partial Mikey timer/IRQ scheduling, four-channel audio, framebuffer scanout and UART transmit handling.
- Partial Suzy math, sprite/collision operations and staged DMA.
- Native file pickers, input configuration, keyboard/controller polling, and SDL2 audio output paths.
- Raw cartridge support for `.lnx`, `.lyx`, `.rom`, `.bin`, `.o` and validated single-game ZIP archives (Store or Deflate).
- A standalone core SDK for programs using the stable C ABI.

These are **implemented portions of subsystems**, not guarantees of cycle-exact operation or game compatibility. The detailed [completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) explains each subsystem's limitations and outstanding priorities.

## Quick start — Ubuntu

Install the development dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config zlib1g-dev libgtk-3-dev libsdl2-dev
```

Build **only the desktop emulator and its shared core**:

```bash
./build_emulator.sh
./build/emulator/CipherLynx
```

This script deliberately excludes test programs and diagnostic utilities. It stops with a clear error if the GTK3/SDL2 headers are unavailable, rather than silently shipping a core-only binary as the complete app.

For a developer build with the full regression suite:

```bash
./build_all.sh
```

For a core-only library build, Code::Blocks guidance, sanitizer commands, and optional local installation, consult [Building CipherLynx](docs/BUILDING.md).

## Using the emulator

Supply **your own legitimately obtained** 512-byte Atari Lynx boot ROM using **File → Load Lynx BIOS**. Then use **File → Load Atari Lynx ROM** to choose a cartridge. ZIP files must contain exactly one recognized ROM; encrypted, ZIP64 and split archives are unsupported. No BIOS, cartridges or commercial game content is distributed with CipherLynx.

The **Config → Input** window allows binding keyboard and gamepad controls; controller hotplug and audio behavior require further live desktop validation. The core's framebuffer-ready indication is provisional and should not be interpreted as verified gameplay.

## Test results and known limitations

- **30/30** Release CTest regressions passed after the v0.1 GitHub preparation.
- **30/30** Debug+UBSan CTest regressions passed after the v0.1 GitHub preparation.
- The public C ABI v1 retains **34 exported functions**.
- Full desktop runtime validation and hardware-accurate playability testing are **still pending**.
- Known gaps include CPU/bus wait states, Suzy source FIFO/per-pixel timing, LCD arbitration, more faithful audio output and ComLynx receive/link functionality.

The historical **54–56%** figure in the [audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) is a subjective estimate of implementation breadth. It is **not** a compatibility, performance, test-coverage or accuracy percentage.

## Documentation

| Guide | Contents |
|---|---|
| [Build and installation](docs/BUILDING.md) | Dependencies, emulator-only vs developer build, SDK and sanitizers |
| [Architecture](docs/ARCHITECTURE.md) | Core/frontend boundaries, hardware modules and directory layout |
| [Core C ABI](docs/CORE_API.md) | Stable library interface, API groups and integration notes |
| [Accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) | System-by-system engineering assessment and known gaps |
| [Testing](docs/TESTING.md) | Regressions, UBSan and manual desktop validation |
| [v0.1 release notes](docs/RELEASE_NOTES_v0.1.md) | Scope, changes and limitations for the experimental preview |
| [Hardware references](docs/HARDWARE_REFERENCES.md) | Relevant publicly available technical references |
| [Release checklist](docs/RELEASE_CHECKLIST.md) | Outstanding publication/packaging checks |

## Building blocks

```text
CipherLynx/
├── assets/               # Logo and desktop icon
├── include/cipherlynx/   # Public C API header
├── src/core/             # C++17 CPU, Mikey, Suzy, memory, cartridge, ABI
├── src/frontend/         # GTK3/SDL2 desktop frontend
├── tests/                # Regression sources and manual test checklist
├── tools/                # Optional developer diagnostic source
├── docs/                 # Public-facing technical documentation
├── packaging/            # Desktop integration and Linux export map
├── build_emulator.sh     # Production targets only
└── build_all.sh          # Developer tools and tests
```

## Contributions and responsible testing

Technical bug reports and diagnostic cases are welcome; see [CONTRIBUTING.md](CONTRIBUTING.md). Do **not** attach copyrighted ROMs, BIOS files, user credentials or private game captures. Share reproduction steps, test logs, expected vs. actual behavior, and freely redistributable test programs instead.

**Project notice:** This is an independent, unofficial emulator and is not affiliated with or endorsed by Atari. Atari and Lynx are trademarks of their respective owners. The supplied artwork is project branding, not evidence of hardware compatibility.

**Licensing:** A public redistribution/open-source license has **not yet been selected**. Until the project owner adds one, do not assume a permission to redistribute or modify the source. This is tracked in the [release checklist](docs/RELEASE_CHECKLIST.md).
