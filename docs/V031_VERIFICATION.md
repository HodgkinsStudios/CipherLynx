# CipherLynx — v0.3.1 verification (2026-12-13)

[Documentation index](README.md) · [Project README](../README.md)

## Build and scope

Restored CP000 exactly (archive SHA-256 `0cc326fe6f9778b09a0ee417012cbcab35df9d5e9b86fff28c69b8f2c99458ef`; inner manifest passed). Built the unmodified v0.3.0 baseline and v0.3.1 Release with GCC 14.2/CMake/Ninja on Linux. Baseline 70/70 CTest; candidate 71/71 including new path regression. The public C API header and 46 exports are unchanged; only `src/core/CipherLynxCore.cpp` (data-root resolution) and `CoreAPI.cpp` (version) differ in the core tree. All hardware execution and state encoding source files remain byte-identical.

## ROM regression comparisons

The supplied collection has 121 entries: 116 LNX cartridges, three BS93 RAM programs, and two identical copies of an alternate 512-byte firmware. The separate two BIOS ZIPs contain identical original firmware. Original BIOS SHA-256 `c26a36c1990bcf841155e5a6fea4d2ee1a4d53b3cc772e70f257a962ad43b383`; alternate `2e3aaf5ab638ad7d735232736bad78c90c4fce98f7a7974fd1d734f0c2e57d60`.

| Comparison | Result |
|---|---:|
| Original 32M master tick (2 emulated seconds) startup: 116 LNX + 3 BIOS-free BS93 | 119/119 identical |
| Alternate 32M master tick startup: 116 LNX | 116/116 identical |
| Two firmware files passed to ROM loader without BIOS | 2/2 identical rejection, excluded from game totals |
| Both BIOSes, 119 runnable images each, 15 frame calls with identical button sequence; exact framebuffer, stereo PCM and serialized state hash, then one-frame restore/replay | 238/238 matches |

The startup probe compared exit status, metrics, PCM summary and framebuffer SHA-256. The replay compared byte-derived SHA-256 of each complete framebuffer and stereo PCM sequence and serialized state; restoring the state and stepping one frame also reproduced the same framebuffer, PCM and subsequent state. Each candidate/baseline run used isolated application data. Per-image CSVs are in `docs/verification/v031/`. Reproduction helpers `tools/compare_v031_startup.py` and `tools/compare_v031_state_replay.py` accept local build and private-media paths. No firmware, commercial ROM bytes or gameplay images are bundled. These are short deterministic comparisons, not new title-screen judgments or full gameplay certification. The historical 119/119 per-BIOS chart remains unchanged.

## Desktop

Virtual X11 (Xvfb) with synthetic BS93 program and dummy audio: old GUI F5 save, new GUI F8 load, Ctrl+F1 menu traversal, Dark theme and status-bar preference persistence, mouse keyboard remap and explicit Save, PNG/AVI hotkeys, TAS recording and nested menu, fullscreen toggle commands, two successive GTK chooser cancellations, and clean exit/config persistence passed. `ffprobe` confirmed raw 160×102 AVI video and PCM s16le, 48 kHz, 2 channels. Dummy SDL display rendered the light/dark desktop, About, hardware, controller, preferences, shortcuts and forced bitmap fallback. The optional direct GUI tests do not exercise physical controllers or real audio, native desktop WM/compositor and high-DPI variations, all UI interaction combinations, or extended gameplay. A second virtual X11 session confirmed native TAS file selection and playback completion and all four manual rotation modes with correct PNG dimensions. Core tests cover state compatibility, output, EEPROM, TAS encoding and direction/rotation logic.

## Build packaging

Local install tree generated using CMake install with `$ORIGIN/../lib` runpath. Test binary is built on Debian 13 (glibc 2.41, GCC 14) and requires compatible runtime libraries (observed GLIBC_2.38, GLIBCXX_3.4.32). Ubuntu users should build source locally using `build_emulator.sh` for maximum compatibility. GitHub has not been modified. Code::Blocks metadata updated but IDE build not tested. Native hardware smoke testing remains outstanding.

## CP006 release-preparation revalidation (2026-12-13)

CP005 archive verified against SHA-256 `93221c1da4ce81b947abb59f0497cc7ad44ef92844cc9425808494b0b722c607` and its complete internal manifest before changes. The CP006 emulator C/C++ source tree and public headers remain byte-identical to CP005. Changes in this pass concern build/linker metadata, packaging, verification helpers, release workflow and documentation only.

| Fresh CP006 check | Result |
|---|---:|
| Clean GCC 14.2 Release build, CTest | 71/71 PASS |
| Clean Debug + UBSan build (including desktop), CTest | 71/71 PASS |
| Final relink and repeated Release / UBSan CTest | 71/71 each |
| Both-BIOS exact frame/PCM/state/replay rerun | 238/238 MATCH; CSV rows identical to CP005 |
| Extended 20-second probes (nine selected LNX images × two BIOSes) | 18/18 MATCH |
| Public ABI symbols vs v0.3.0 | 46/46 exact symbol-name match |
| Virtual X11 interactive smoke harness | PASS, including legacy state, preferences, remap, screenshots/AVI, TAS, four rotations, models, cheats, repeated chooser cancellation, synthetic BIOS install and exit |
| Clean runtime-only ZIP, extracted to different path containing spaces | PASS; 180 synthetic frames with dummy audio, PNG output and isolated config |

The extended probes include Dragnet, both Ishido images, Lode Runner, Malibu Bikini Volleyball, Super Off-Road, both T-Tris images and World Class Soccer. All compared exit codes, metrics, PCM summaries and final frame hashes matched; these are fixed 20-second runs without scripted gameplay, not extended title-screen or full gameplay certification. See `docs/verification/v031/cp006-extended-original.csv` and `cp006-extended-alternate.csv` for per-image hashes and results.

The reproducible `tests/gui_v031_smoke.py` test uses a generated BS93 program and a synthetic zero-filled 512-byte BIOS to verify file installation; it does not boot commercial games with the fixture. It checks input, UI and recording behavior under Xvfb, not physical input devices or speakers. The package uses a CMake staged install and a strict `$ORIGIN/../lib` runpath; no absolute build-machine paths or empty search-path entries are accepted. The GitHub publishing workflow is now manual-only and was not executed remotely. Code::Blocks XML and source paths can be checked locally; no IDE is installed.

Outstanding: Ubuntu 24.04 hosted CI execution, native window-manager/high-DPI, physical controller/hotplug, actual audio playback, extended gameplay and independent hardware accuracy. The maintainer has not selected a whole-project public redistribution license. This remains a release candidate; no remote repository modifications have occurred.
