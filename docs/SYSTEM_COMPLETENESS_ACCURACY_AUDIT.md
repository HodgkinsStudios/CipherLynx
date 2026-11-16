# CipherLynx — Atari Lynx System Completeness & Accuracy Audit

**HodgkinsStudios**  
**Assessment:** CP17 v0.1 source-preparation pass, 15 November 2026 (America/Toronto)  
**Baseline:** exact checksum-verified CP16 full-source archive; no earlier-source substitution  
**Scope:** code inspection of core/loader/frontend/CMake, prior CP15–CP16 evidence, local regression builds, reference comparison and release blockers  
**Release classification:** experimental developer preview; **not a fully compatible Atari Lynx emulator**

---

## 1. Executive assessment

CipherLynx is a real, independently buildable C++17 emulation project featuring an ABI-stable shared core, a native GTK3/SDL2 frontend, meaningful subsystem implementations, and a 30-test regression suite. It has reached BIOS/cartridge instruction execution, synthetic/diagnostic sprite and LCD output, scheduled peripheral activity, and observable game graphics in past experiments. These are important engineering milestones, but they are **not** proof that retail games are playable from start to finish, that input/audio/video timing is faithful, or that the implementation matches original hardware.

The last source-backed engineering-breadth estimate is **approximately 54–56%** (CP15, carried forward unchanged at CP16). This is a **subjective planning estimate**, not a measured correctness, coverage, compatibility, frame-rate, or playability percentage. This housekeeping pass changes no hardware algorithms and does not increase that estimate.

**Critical qualification:** Passing all current regression tests validates the behavior covered by those tests only. A complete hardware test suite, measured original-console traces, strict bus-timing comparison, end-to-end multi-game playthroughs and native interactive GUI validation have **not** been demonstrated.

## 2. Evidence and assessment methodology

| Evidence class | What was checked | Interpretation |
|---|---|---|
| Current source inspection | `src/core/*.cpp`, `src/core/*.hpp`, `src/frontend/*.cpp`, `include/cipherlynx/core_api.h`, `CMakeLists.txt` | Presence and limits of implemented behavior |
| Repeatable regression | 30 CTest cases exercising CPU, RAM, timer, audio, Suzy, DMA, ZIP, frontend adapter and ABI | Regression stability; does not establish real-hardware parity |
| Prior saved CP16 tests | 30/30 Release and 30/30 Debug+UBSan recorded in CP16 Drive package | Historical evidence retained on Drive |
| Prior private BIOS/cart diagnostics | CP16 *California Games* raw-vs-Store-vs-Deflate parity for 1,000,000 executed instructions | Loader parity only, not playability certification |
| Prior CP15 game probes | Eight retail-game runs at 25 million diagnostic CPU steps per game, with 0 reported stops/fallback opcodes in that experiment | Progress in boot execution only; differing traces require hardware verification |
| External hardware specifications | Lynx Suzy/Mikey system, 16 MHz master, CPU/memory/timers, video, audio, serial, cartridge | Design targets; not independent validation of this emulator |
| Native interactive frontend | GTK3/SDL2 headers absent in this evaluation environment | **Not validated** end to end in this pass |

**Audit labels:** `Implemented (partial)` means functional portions exist but fidelity/completeness remains unproven. `Experimental` means behavior is present but heavily provisional. `Not implemented` means a capability is absent or remains a placeholder. Percentages below are inherited CP15 engineering judgments, not revised or independently derived accuracy scores.

## 3. System-by-system audit

| Subsystem | CP15/CP16 breadth estimate | Present implementation, by inspection | Remaining accuracy/completeness issues |
|---|---:|---|---|
| **65SC02 CPU** | 68% | Interpreter with standard 6502 and CMOS extensions, decimal arithmetic, interrupt entry, WAI/STP and fallback counter; `Cpu65SC02.cpp` | Instruction-level nominal cycles instead of bus-per-access wait states; exact IRQ latency and illegal/NOP encoding behavior require broader reference testing |
| **64 KiB RAM / MAPCTL** | 58% | RAM shadow/overlay for Suzy/Mikey/BIOS/vector regions and staged DMA RAM commits; `MemoryBus` | Memory alias edge cases, physical ownership arbitration and CPU/Suzy/LCD contention |
| **512-byte BIOS and startup** | 57% | Strict 512-byte BIOS load, reset/vector access, persisted BIOS API and running boot diagnostics | Boot timeline has no complete silicon-equivalent trace; retail bootstrap completion/behavior not certified across games |
| **Cartridge interface** | 48% | LNX header parser, raw ROMs, 2-bank serial strobe/ripple model and defensive ZIP loader | EEPROM and uncommon cartridge variants, board-specific bank addressing, raw header heuristics; ZIP improves UX, not hardware accuracy |
| **Mikey timers / IRQ** | 68% | Eight timers, prescaler and linked chains, pending IRQs, Timer4 serial clocks and master-tick scheduler | Per-access timing, physical divider/borrow pulse edges, interrupt-latency and bus interaction parity |
| **Mikey four-channel audio** | 48% | Audio oscillators, LFSR/volume/integrate mode, chronological PCM generation, approximate low-pass filter | Hardware-exact shifts/carry/clock edge verification, analog PWM/RC matching, stereo analog output and in-game audio certification |
| **Suzy math** | 45% | Scheduled multiply/divide/accumulate with registers and busy status | Exact timing, signed/overflow corner cases, register hazards and bus timing |
| **Suzy sprite/collision/DMA** | 62% | SCB traversal, scaling/tilt, sprite paint/collision, row-staged DMA, masked/XOR writes at deferred commit edges | **Highest-impact gap:** real bit-level source FIFO, individual 16 MHz memory transactions and arbitration, per-pixel timing, clipping and collision edge cases |
| **LCD/video** | 55% | 160×102 ARGB framebuffer, 2bpp/4bpp decode, flip, palette, display-address latch, line/frame progression | Real LCD DMA bus priority, scanout contention, raster-accurate fetch timing and unusual display modes |
| **ComLynx/UART** | 23% | Timer4-driven TX framing/parity, holding/shift/interrupt state; `Mikey::clockSerialBit` | **Receive path absent** (`SERDAT` returns idle 0xFF); no peer/wire simulation or verified multi-unit link play |
| **GTK3/SDL2 frontend** | 76% | Native BIOS/ROM file chooser, ROM ZIP filter, framebuffer presentation loop, queued SDL audio, input remapping and gamepad polling | Native build and interactive validation unavailable in audit environment; gameplay, input events, graphics/audio latency and stability not certified |

### 3.1 CPU and bus: accuracy ceiling

The CPU decoder explicitly supplies a safe timed NOP fallback for unrecognized opcodes. The interpreter records fallback events, but the fallback behavior itself is not evidence of correct silicon execution. `Machine::debugStep()` advances the peripherals after instruction execution and models CPU bus yielding in coarse chunks. A bus-exact 16 MHz CPU/access, Suzy, Mikey and LCD arbitration scheduler is not present; this affects IRQ ordering, DMA races and many timing-sensitive programs.

### 3.2 Sprite source and collision pipeline

CP14 implemented deferred SCB fetch and CP15 added row-delayed source reads and staged live-RAM pixel commits. Current code (`CipherLynxCore.cpp`, `SpriteEngine.cpp`) still plans source-row operations ahead of physical per-fetch events and distributes writes using estimated time. This leaves source FIFO refill, compressed bitstream clocks and read-modify-write transactions unverified against real bus traces. A correct-looking frame does not establish correct sprite timing or collision semantics.

### 3.3 Video and audio

`captureDisplayLine()` handles palette conversion, 2/4bpp scanout and flips and can advance frame counters. The actual LCD arbitration/read schedule remains simplified. Audio has a PCM output path with 48 kHz sampling and a modeled 4 kHz low-pass stage; that stage is expressly approximate. No objective frame/audio comparison against original hardware, and no native end-to-end interactive audio validation, is available for this pass.

### 3.4 Link and special peripherals

The `ComLynx` struct is a placeholder, and `Mikey::read(0x8D)` returns a constant idle RX byte. Transmit timing exists; receive, wire contention and peer/network play do not. EEPROM/special cartridge variants are also unsupported. These are real compatibility limitations, not merely missing regression coverage.

## 4. Regression and compatibility evidence

| Verification | Baseline CP16 | CP17 verified state |
|---|---|---|
| Release CTest | 30/30 PASS | 30/30 PASS; independently rerun in v0.1 preparation |
| Debug+UBSan CTest | 30/30 PASS | 30/30 PASS; independently rerun in v0.1 preparation |
| ABI | 34 `cl_*` symbols, C ABI major 1 | Maintain symbol count and SONAME 1 |
| ZIP loader | Store/Deflate, CRC and bounds, 1 recognized ROM | Keep CP16 behavior unchanged |
| Full retail-game playthrough | **None certified** | Still outstanding |
| Native GUI playback/runtime | **Not verified** | Still outstanding without GTK3/SDL2 development packages |

All CP16 source history and original test logs remain available through the CP16 Drive checkpoint. Historical retail-run probes are deliberately not shipped as individual checkpoint-era data files in the clean source tree. This report retains only the interpretation needed to avoid inflating test evidence into compatibility claims.

## 5. Risk register / prioritized next engineering work

| Priority | Gap | Why it matters | Acceptance evidence for closure |
|---|---|---|---|
| **P0** | CPU/Sixty-four-KB RAM/Suzy/LCD shared-bus arbitration | Raster corruption, wrong game state, interrupt and DMA races | 16 MHz read/write trace comparisons against trusted Lynx hardware or validated reference |
| **P0** | Suzy serial source FIFO and per-pixel/strobe timing | Dynamic sprite decode/collision correctness | Independent sprite, clipping, DMA and collision test ROMs plus visual reference traces |
| **P0** | Native Linux frontend actually running | Current source has not been proven interactive with GTK3/SDL2 here | GUI build + full manual smoke with legal BIOS/cart, sound, input/window handling and controller hotplug |
| **P1** | CPU opcode/timing and IRQ boundary tests | BIOS and game branching can diverge silently | Official-opcode, invalid/CMOS NOP and IRQ/wait-state differential tests |
| **P1** | Mikey LCD DMA scanline fetch/priority | In-game pixel/cycle mismatch | Side-by-side timed scanline and palette-change reference |
| **P1** | Mikey audio/analog and stereo output | Audio drift and wrong timbres/channels | Deterministic frequency/envelope test ROMs and audio capture comparisons |
| **P1** | Cartridge EEPROM/variants and BIOS boot matrix | Missing game support | Variant-specific diagnostic cases and cartridge bank traces |
| **P2** | ComLynx receive and multi-peer line | Link-mode game incompatibility | Two-machine RX/TX/framing/IRQ/line-sharing tests |
| **P2** | Extended compatibility and endurance suite | Individual samples cannot certify games | Long-run menus, gameplay, save/loading, completion and regression trace archive |

## 6. v0.1 readiness decision

**Ready for:** a clearly labeled **experimental source/developer-preview v0.1**, with a functioning build configuration, independently consumable core, non-invasive GUI source, passing controlled regression tests and explicit feature limitations.

**Not ready to claim:** accurate complete Atari Lynx hardware emulation; stable performance on a real desktop; commercial game compatibility; zero unknown opcodes across all titles; or finished audio/graphics precision. A complete v0.1 desktop binary should not be advertised until GTK3/SDL2 frontend compilation and live manual smoke testing have been completed on Ubuntu.

**This pass is a cleanup/audit, not an accuracy implementation pass.** No changes to CPU, Mikey, Suzy, timing, video, audio or cartridge loading algorithms are claimed here.

## 7. Source and reproducibility references

Project source: `src/core/Cpu65SC02.cpp`, `src/core/CipherLynxCore.cpp`, `src/core/Hardware.cpp`, `src/core/MikeyAudio.cpp`, `src/core/SuzyMath.cpp`, `src/core/SpriteEngine.cpp`, `src/core/CartridgeArchive.cpp`, `src/frontend/main.cpp`, `include/cipherlynx/core_api.h`.

Prior evidence: CP15 and CP16 status/test results from the project’s internally archived, checksum-verified checkpoint records. These historical records are not required to build the public v0.1 source.

Hardware background (specifications, **not** evidence of tested accuracy): [Atari Lynx hardware reference](https://github.com/asterick/atari-lynx-hardware-reference), particularly the overview, bus, timers, sprite, LCD, audio and UART chapters; [AtariAge Lynx FAQ](https://www.atariage.com/Lynx/faq/index.html). Additional primary technical references appear in `docs/HARDWARE_REFERENCES.md`.
