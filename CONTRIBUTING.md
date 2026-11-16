# Contributing to CipherLynx

CipherLynx is an experimental Atari Lynx emulator. Small, clearly scoped fixes backed by tests and reproducible evidence are preferred over broad assumptions of hardware correctness.

## Before submitting changes

1. Read the [architecture](docs/ARCHITECTURE.md) and [accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
2. Preserve the independent C++17 shared core and the stable public C ABI v1.
3. Add targeted regression tests for hardware changes. Run `./build_all.sh`, and a Debug+UBSan build where feasible.
4. Include a clear expected-versus-observed description, evidence source and platform details. State when behavior remains unverified on real hardware.
5. Do not share licensed BIOS images, commercial cartridge dumps, credentials or private game captures. Prefer independently distributable synthetic/diagnostic data.

For bugs, open a GitHub issue with a minimal reproducer and the relevant CTest output; do not upload copyrighted files. Documentation corrections and hardware reference links are welcome.

**License notice:** The maintainer has not yet chosen a public redistribution license. Submitting a proposal does not imply that the current source is open-source licensed. Contact the maintainer before making copyright-dependent use of the project.
