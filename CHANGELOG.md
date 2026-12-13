# Changelog

## v0.3.1 — CipherNES-style desktop upgrade (2026-12-13)

- Release preparation: clean Release and Debug+UBSan suites, reproducible virtual-desktop smoke harness, relocatable Linux package and manually dispatched pre-release workflow.

- Adopted CipherNES visual system: persistent System/Light/Dark appearance, optional Cairo system fonts, compact menus, consistent controls and original Lynx branding.
- Added seven-category Preferences and keyboard menu navigation/shortcut reference; preserved all Lynx hardware, rotation, input, audio, TAS, recording, rewind, states and cheat features.
- Unified application-data resolution, kept legacy state/BIOS/EEPROM paths and added atomic PNG commit. Fixed idempotent display selection and held input leakage on panel/menu transitions.
- Kept C ABI v1 and all 46 exports; no hardware execution or state format changes. 71/71 CTest cases pass. See v0.3.1 verification for current and historical test scope.

## v0.3.0 — UI / Frontend update (2026-12-02)

- Gamepad direction correction: digital D-pad priority over the analog stick, explicit direction mapping and a persistent gamepad-only inversion option.

- Replaced GTK-based main window with the supplied CipherSMS-style SDL2 desktop, runtime-loaded GTK file chooser and original Lynx branding.
- Added Lynx hardware and rotation settings, remappable handheld controls, hotplug support, fullscreen modes, host speed, audio controls, save slots, rewind, TAS, PNG/AVI capture and RAM cheats.
- Added versioned state serialization and eight additive ABI v1 functions; preserved existing hardware execution and all original APIs.
- Updated CMake, Code::Blocks, local CI definition, user guide, SDK and release documentation. Preserved the v0.2 compatibility chart and scoped MIT notices.
- See [frontend port notes](docs/FRONTEND_PORT.md) for deliberate exclusions and verification limits.

## v0.2.0 — Experimental release candidate (2026-11-30)

### Emulation
- Added explicit CPU opcode decoding, Lynx I/II differences, IRQ ordering, access-edge timing, page mode and CMOS bus reads.
- Corrected CPU sleep/Suzy completion handshake, timer status and Timer 6 direct clock; resolved the T-Tris timeout.
- Improved sprite scaling, geometry, collision, shared registers, unsafe-access flags, palette errata, literal padding and math quirks.
- Added timed LCD fetch and palette sampling; experimental approximate contention is disabled by default.
- Added stereo audio, local UART receive/echo and turbo clock, AUDIN banking, persistent Microwire EEPROM and controller orientation.
- Valid BS93 executables launch with or without BIOS; ordinary cartridges still require genuine firmware.

### Verification and integration
- Regression suite expanded from 30 to 68 cases, with reconstructed hardware-measured sprite CRC workloads and a repeatable multi-BIOS ROM sweep.
- Four additive C ABI functions for stereo and hardware model selection; all 34 original exports and ABI major 1 retained.
- Refreshed README and documentation, release metadata, CI and issue template. No game-specific patches.

### Limitations
See [hardware implementation](docs/HARDWARE.md), [compatibility](docs/COMPATIBILITY.md) and [release preparation](docs/RELEASE.md). Native desktop verification and exact hardware timing remain outstanding.

## v0.1.0 — Experimental developer preview (2026-11-15)

Initial shared core, desktop frontend, C ABI, ZIP support, 30 regression tests, branding, build scripts and developer documentation.
