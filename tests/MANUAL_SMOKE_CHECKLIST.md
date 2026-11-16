# CipherLynx v0.1 — Ubuntu Desktop GUI / Hotplug Smoke Checklist (NOT YET RUN)

Install GTK3 and SDL2 dev packages, build with `./build_emulator.sh` on Ubuntu, then verify:

- Launch frontend with missing BIOS: black window, File/Config menu, status shows BIOS missing, loading ROM shows an error.
- Load invalid/non-512-byte BIOS: error and no persistent copy; valid 512-byte BIOS: copied under XDG/HodgkinsStudios/CipherLynx and auto-discovered after restart.
- Load `.lnx`/`.lyx` and single-ROM Store/Deflate `.zip` after BIOS: parses, shows status but does **not** pretend the game is playable; Reset works.
- Config > Input: changes pause state, keyboard capture, SDL2 button and axis capture, Reset defaults, Save persists, Return applies unsaved and resumes previous pause state.
- Plug in compatible controller during runtime: status changes to Gamepad; remove during runtime: status changes to Keyboard; controller directions mapped correctly.
- Run frontend from another working directory and through Code::Blocks: shared `libCipherLynxCore.so.1` found via rpath or correct `LD_LIBRARY_PATH`.
- `ldd build/emulator/CipherLynx` confirms shared library dependency and no accidental static C++ core linkage.

These are **manual verification tasks**. Do not mark them passed without running on a desktop.

- Check real-time video frames, audio playback/noise, resume/pause, menu/input, and clean program exit with a legally owned ROM. Keep private BIOS/ROM/captures outside source/checkpoints.
