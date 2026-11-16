# CipherLynx v0.1 — Experimental Developer Preview

**Project:** HodgkinsStudios CipherLynx · **Platform:** Ubuntu Linux · **Language:** C++17

## Release scope

This is an **early development/source preview**, focused on an independently usable emulation core, GTK3/SDL2 frontend source, regression infrastructure and honest documentation of what remains incomplete. It is not marketed as a commercial-game-compatible or cycle-accurate emulator.

## Included

- Independent `libCipherLynxCore.so.1`, public C ABI v1 (34 exported `cl_*` functions), and CMake/Code::Blocks source.
- Partial 65SC02, RAM/cartridge, Mikey and Suzy subsystem implementations and experimental frame/audio paths.
- Validated `.zip` cartridge loading for Store/Deflate archives containing exactly one recognized cartridge ROM.
- Separate `build_emulator.sh` and `build_all.sh` scripts.
- Native application branding (logo, desktop icon and launcher), release documentation and GitHub CI source.
- 30 internal automated CTest checks retained alongside the application source.

## Known limitations

- No commercial retail game is certified fully playable.
- Bus/DMA and CPU wait-state fidelity, sprite source FIFO, LCD arbitration, Mikey analog/audio accuracy and ComLynx reception remain incomplete.
- GTK3/SDL2 runtime audio/video/input behavior must be manually tested on Ubuntu before distributing a claimed working desktop binary.
- Encrypted, ZIP64, split or multi-ROM archives are unsupported.
- Users must supply their own BIOS and cartridges; none are redistributed.

## Verification context

The v0.1 preparation source completed **30/30 Release** and **30/30 Debug+UBSan** regression suites (repeated independently after the CP17 cleanup baseline). This GitHub-documentation preparation does not claim additional hardware accuracy. For the detailed evidence and remaining work see [TESTING.md](TESTING.md) and [SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

## Publication gate

The user/project owner must still select an explicit code license (if public reuse is intended) and validate a native desktop build before claiming a desktop binary release. See [RELEASE_CHECKLIST.md](RELEASE_CHECKLIST.md).
