# CipherLynx — Core architecture

[Documentation index](README.md) · [Project README](../README.md)


**Version:** v0.3.1 experimental frontend update · **Primary environment:** C++17 / Ubuntu Linux

## Separation of concerns

```text
SDL2 desktop frontend ─── runtime-loaded GTK3 file dialogs
           │
           ▼
   Public C ABI
           │
           ▼
  libCipherLynxCore.so.1
           ├─ 65SC02 interpreter / IRQ dispatch
           ├─ Memory bus, MAPCTL and cartridge access
           ├─ Mikey timers, LCD scanout, audio, UART TX/RX and stereo
           ├─ Suzy mathematics, sprite/collision, staged DMA
           └─ CartridgeArchive (ZIP Store/Deflate via zlib)
```

The GUI links through the public `include/cipherlynx/core_api.h` entry points. Core consumers need not link GTK or SDL2. The shared library exports 46 public (38 inherited and eight additive) `cl_*` functions of ABI major 1. Its `.so` SONAME is 1, and it links dynamically against zlib for ZIP loading.

## Source responsibilities

| Path | Responsibility |
|---|---|
| `src/core/Cpu65SC02.cpp` | 65SC02 instruction execution and access-edge timing and model-specific instructions |
| `src/core/CipherLynxCore.cpp` and `.hpp` | Machine state, cartridge, memory mapping, scheduling |
| `src/core/Hardware.cpp` | Mikey register and timer/display behavior |
| `src/core/MikeyAudio.cpp` | Four-channel audio with stereo PCM |
| `src/core/SpriteEngine.cpp` | Partial sprite decode, collisions, and staged DMA |
| `src/core/SuzyMath.cpp` | Suzy arithmetic support |
| `src/core/CartridgeArchive.cpp` | Validated single-game ZIP parsing and inflation |
| `src/core/State.cpp` | Versioned explicit hardware state encoding and transactional restore |
| `src/core/CoreAPI.cpp` | Public stable C-callable ABI adapter |
| `src/frontend/` | SDL2 visual menus/panels, rotation, controller input, audio pacing, persistence and capture |
| `tests/` | Headless regression and API/front-end adapter tests |
| `tools/` | Optional developer-only diagnostics |

## Timing and fidelity disclaimer

The CPU scheduler, shared-bus arbitration, sprite FIFO, display DMA and analog audio approximation do **not** establish cycle accuracy. `cl_machine_frame` indicates experimental emulator presentation progress, not certified fully playable game frames. Consult the [hardware implementation and limitations](HARDWARE.md) before relying on the implementation for compatibility claims.

## Build modes

`build_emulator.sh` builds a runtime-loaded Linux desktop and excludes all tests/tools; `build_all.sh` runs the regression suite and builds diagnostics (Linux desktop target is built without SDL/GTK development headers). `CMakeLists.txt` remains authoritative; Code::Blocks project/workspace files are provided for development convenience. See [BUILDING.md](BUILDING.md) and [CORE_API.md](CORE_API.md).

## v0.3 boundaries

The desktop directly uses the public C ABI; it does not include private core headers. `HostFeatures.hpp` owns per-image settings, compressed rewind history, and input movie encoding. `DesktopUi.hpp` handles rendering and capture; `NativeChooser.hpp` runs a GTK dialog helper process. `CoreClient` and `InputConfig` are legacy sources, not linked into the new desktop; the former retains its regression test. State serialization is necessarily core-side because only the core owns the CPU, memory, DMA, timer, audio and EEPROM internals. All file naming, save slots, movie policy and UI scheduling remain host-side.

### v0.3.1 desktop layer

The theme/font renderer and desktop screens live under `src/frontend/ui/`. The application data resolver in `src/common/DataDirectory.hpp` is shared by the UI and core. No hardware execution components were changed.
