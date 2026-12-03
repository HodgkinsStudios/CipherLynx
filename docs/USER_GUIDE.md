# CipherLynx v0.3 — Desktop guide

Build and launch using `./build_emulator.sh` and `./build/emulator/CipherLynx`. The SDL2-rendered desktop follows CipherSMS, using native GTK3 file/folder dialogs. It is a Linux desktop application.

## Menus

| Menu | Functions |
|---|---|
| File | Load ROM, Load Lynx BIOS, Reset, Quit |
| Input | Connect/disconnect local controls, open controller settings |
| Configure | Controller Input, Lynx Hardware, windowed/fullscreen/stretched, 100/50/25% speed, automatic/manual rotation |
| System | Host pause, save/load state, select one of five slots |
| Record | AVI start/stop, PNG screenshot, timer/toast, choose or reset video directory |
| Audio | Mute, four Mikey output channels |
| TAS | Record/stop inputs, play/stop recorded inputs, optional reset before recording |
| Cheats | Configure physical RAM address/value entries, enable cheats |
| Help | About, with original CipherLynx logo |

Normal cartridges need genuine user-provided 512-byte firmware. BS93 RAM executables can run without BIOS. ROMs can be opened from the file menu, command line or by drag/drop. Single-ROM ZIP files use the existing core loader. Lynx I/II model changes reset the machine. Automatic rotation reads cartridge metadata; choose 0/90/180/270 degrees manually when needed. Host directions follow display rotation; the original emulated orientation register remains core-side.

## Default controls

| Action | Keyboard | Default mapped gamepad |
|---|---|---|
| Direction | Arrows | D-pad / left stick |
| A / B | Z / X | A / B |
| Option 1 / Option 2 | 1 / 2 | Left / right shoulder |
| Lynx Pause button | Enter | Start |
| Save / load slot | F5 / F8 | Unassigned |
| Next slot | F6 | Unassigned |
| Screenshot | F9 | Unassigned |
| Start / stop AVI | F10 / F12 | Unassigned |
| Rewind / fast-forward (hold) | R / T | Unassigned |
| Cycle display modes | Esc | — |
| Toggle fullscreen | F11 | — |
| Open ROM | Ctrl+O | — |

The Input menu includes **Invert Gamepad Directions**. Enable it if your controller moves in the opposite direction on both axes; it is saved across restarts, affects only gameplay directions from the gamepad, and leaves keyboard, action buttons and hotkeys unchanged. The standard D-pad takes priority over the analog stick when pressed. For one reversed axis, use individual gamepad bindings with inversion off.

Controller settings allow keyboard/gamepad capture, unassign, reset defaults, save and return. Use a controller's mapped buttons or raw joystick buttons/axes/hats; the assignment selector cycles available devices. Gameplay pauses in menus and panels and on focus loss. The handheld Pause button is distinct from the host pause command. ESC first dismisses open panels or menus.

## Local storage and constraints

Under `$XDG_DATA_HOME/HodgkinsStudios/CipherLynx` (default `~/.local/share/HodgkinsStudios/CipherLynx`), the frontend uses `config/desktop.ini`, `SaveState/`, `Screenshots/`, `Videos/`, `TAS/` and per-ROM cheat files. Existing core BIOS and EEPROM paths are preserved. Common legacy keyboard bindings are migrated if no new configuration is present. Gamepad bindings from the old config may need remapping.

Save states require matching media, firmware and model. Rewind uses compressed snapshots with a 600-entry/64 MiB cap; duration varies by state size. It is disabled during AVI capture and for EEPROM cartridges. Save states include EEPROM volatile state, but loading a state does not roll back persistent save files. TAS saves an initial state and frame-by-frame handheld button masks, not a video. Load the same media and model before playback. TAS requires cheats disabled, all four audio channels enabled and a cartridge without EEPROM; AVI capture and TAS cannot run together. RAM cheats are hexadecimal 16-bit addresses and 8-bit values, not SMS Game Genie/PAR codes. They are off by default.

AVI contains uncompressed native-resolution video and stereo PCM, using nominal 60 Hz / 48 kHz output; recording ends near the 1.9 GB limit. PNG and AVI follow display rotation. The emulator is experimental; exact real-hardware frame cadence, analog audio and full gameplay compatibility are not certified.
