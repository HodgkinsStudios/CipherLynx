# CipherLynx 0.2.0 — Release candidate

Experimental source release prepared locally; no tag, commit, push or GitHub release has been created.

## Changes since v0.1

See [changelog](../CHANGELOG.md) for the release-level summary, [hardware implementation](HARDWARE.md) for limitations, and [compatibility](COMPATIBILITY.md) for the tested collection and BIOS modes. The original 34 core exports remain, plus four additive functions; ABI major and SONAME remain 1.

## Publication checklist

- [x] Preserve project logo, source, tests, build scripts and SDK.
- [x] Replace obsolete v0.1 documentation and CI export-count assertion.
- [x] Set application and public core version to 0.2.0 without changing emulation algorithms.
- [ ] Owner approves publication and version tag.
- [ ] Owner selects a source license if public redistribution is intended; no license has been silently granted.
- [ ] Native Ubuntu GTK3/SDL2 build and interactive smoke test, including audio, gamepad, dialogs, installation and icon.
- [ ] Validate packaged executable and runtime dependencies if distributing binaries.

The candidate is a source-only preparation, not a published or certified binary release. The GitHub workflow is provided as source and has not run on GitHub in this pass.
