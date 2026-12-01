# Changelog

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
