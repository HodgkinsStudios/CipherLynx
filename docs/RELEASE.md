# CipherLynx v0.3.0 — UI / Frontend update

Experimental pre-release for Ubuntu Linux. The release replaces the old desktop with a CipherSMS-style SDL2 frontend, adapting the controls and system options to Atari Lynx. See [frontend port](FRONTEND_PORT.md), [user guide](USER_GUIDE.md), [building](BUILDING.md) and [compatibility](COMPATIBILITY.md).

Release scope: preserve prior hardware emulation, original branding, genuine BIOS requirements and ABI major 1; add eight host-facing C API functions and versioned state snapshots. This is not an accuracy or full-game compatibility release. Native desktop validation on the user's actual hardware is still required.

Distribution: full source and an optional Linux x86-64 build, with existing build scripts, source assets, regression tests, local GitHub metadata and scoped frontend notices. No commercial ROMs, BIOS images, private saves, game captures or build caches are distributed. The guarded GitHub Actions release job runs only for a main-branch push explicitly marked `[publish-v0.3]`, after the normal CI suite succeeds. It creates a pre-release without replacing existing tags.

Verification of this source: Release build and 70/70 CTest cases passed; 46 C ABI exports confirmed; 242/242 short startup state replays passed in the preceding v0.3 build (no core changes in the direction correction) with supplied private media. AVI inspected with ffprobe: 160×102 raw video and 48 kHz two-channel PCM.

Gamepad direction correction: digital D-pad input takes priority over analog stick input. If both axes are still reversed on a particular controller, enable **Input → Invert Gamepad Directions**; the preference persists without affecting keyboard input. Physical controller verification is still outstanding.
