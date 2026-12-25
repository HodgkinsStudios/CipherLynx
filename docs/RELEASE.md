# CipherLynx — v0.3.1 release notes

[Documentation index](README.md) · [Project README](../README.md)

An experimental Linux release focused on desktop improvements.

## Highlights

- System, Light and Dark appearance, optional Cairo fonts with bitmap fallback, and original CipherLynx branding.
- Six organized menus, seven-category Preferences, keyboard menu navigation and a shortcut reference.
- Refreshed controller, hardware, About and cheat panels; existing rotation, fullscreen, Lynx I/II, save states, stereo audio, TAS, rewind, fast-forward, cheats and capture preserved.
- Shared application data resolver with default `~/.local/share/HodgkinsStudios/CipherLynx`. Existing save-state, BIOS and EEPROM paths and formats remain compatible.
- Independent core C ABI v1 and all 46 public exports preserved; no hardware execution or state encoding changes.

## Verification

Clean Release and Debug+UBSan regression suites: **71/71 each**. Short startup comparisons against v0.3.0: **119/119** original configuration and **116/116** alternate-BIOS LNX cartridges match. Both-BIOS exact framebuffer, stereo PCM and serialized-state/replay comparisons: **238/238 matched**. An additional 18/18 fixed 20-second comparisons across nine selected images and both BIOSes matched. Historical v0.2 title/equivalent startup compatibility remains 119/119 per BIOS and is not a new v0.3.1 gameplay certification. See [release verification](V031_VERIFICATION.md) and [game compatibility](COMPATIBILITY.md) for methods and limitations.

Virtual X11 desktop checks use synthetic media and dummy audio. Physical controllers, actual audio devices, native window managers/high-DPI and extended gameplay still require testing.

## Installation

Extract the Linux ZIP, keep the `bin/` and `lib/` directories in their original relative layout, and run `./bin/CipherLynx`. Install SDL2, GTK3, zlib, libstdc++ and optional Cairo runtime libraries, or build from source using `./build_emulator.sh`. Import your own legally obtained Lynx BIOS and game images. No BIOS, ROMs or private save data are included. The project is independent and unofficial.
