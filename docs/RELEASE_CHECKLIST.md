# CipherLynx v0.1 — GitHub Publication Checklist

This is the public-facing preparation checklist for the **experimental source preview**. Completion of a task is not a claim of hardware accuracy.

## Repository

- [x] Branded README with real project icon and clear experimental warning.
- [x] C++17 shared core, GTK3/SDL2 frontend and Code::Blocks project source preserved.
- [x] Separate normal emulator-only and full developer/test build scripts.
- [x] Accuracy audit, build guide, C ABI guide, testing guide and release notes.
- [x] `.gitignore`, `.gitattributes`, GitHub build/test workflow and issue template.
- [x] Do not include firmware, commercial game ROMs, private test captures, or generated binaries.

## Final decisions / validation still required

- [ ] **Choose a source license** (MIT, GPL, proprietary or another owner-approved policy). No license has been silently granted.
- [ ] Compile and manually test GTK3/SDL2 on an Ubuntu desktop, including video, audio, hotplug and dialogs.
- [ ] Verify optional Linux desktop launcher and app icon after installing the GUI.
- [ ] Publish the repository/release only after the owner approves the destination and release wording.
- [ ] If distributing compiled binaries, rebuild on an appropriate Ubuntu baseline and independently verify runtime dependencies.
- [ ] Record and check release-source ZIP SHA-256 alongside the published artifact.

Do not mark these remaining items complete without actual evidence or the repository owner's decision.
