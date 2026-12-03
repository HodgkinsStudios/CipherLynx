# v0.3 frontend port — CipherSMS reference

The supplied CipherSMS source was the actual visual and interaction reference, not a screenshot-only recreation. Its desktop rendering primitives, bitmap text, controller helpers and runtime GTK chooser were adapted. Original CipherLynx branding, core and hardware profiles were retained.

| SMS frontend capability | Lynx adaptation |
|---|---|
| Dark custom SDL menu/panels, logo, toast, status | Reused with Lynx labels, image and dimensions |
| ROM/ZIP, native file selection | Existing Lynx loader, added dedicated BIOS picker |
| Input config, controllers, port enable | Single local handheld control set, nine buttons, raw/mapped gamepad |
| Fullscreen/stretched/windowed, speed, pause | Same interaction; rotation metadata and manual override |
| Save state slots, rewind, input movie | New state format, frontend-managed slots/history/TAS |
| Screenshot, AVI and recording preferences | Native Lynx output with stereo 48 kHz PCM |
| Audio channel controls | Four Mikey channels instead of SMS PSG/FM |
| Cheat manager | Explicit physical RAM address/value writes; no SMS code formats |
| Hardware options | Lynx I/II, BIOS status, rotation rather than SMS region/VDP/FM options |

Not ported: SMS-only region/TV modes, VDP/FM settings, second controller port, SMS-specific card/expansion slots, mapper overrides, Light Phaser/paddle/sports pad/mouse peripherals, SMS pause/reset peripherals, or SMS cheat formats and Game Genie encoder/decoder. Local ComLynx emulation is unchanged; no network multiplayer frontend was added. State encoding, output mask, EEPROM/rotation queries and RAM poke are the only new core-facing feature requirements. No new CPU/sprite/timer accuracy changes were intended. The new desktop does not load the legacy GTK main window or input editor.

Verification: the supplied 121 ROM entries each ran 15 startup timeslices with both 512-byte BIOS variants, then were saved/restored and checked for identical one-frame replay (242/242 cases). This is a state-integrity check, not a new title-screen compatibility claim. The original 119/119 per-BIOS milestone matrix remains documented separately. GUI checks used Xvfb and dummy audio with a synthetic BS93 program. Physical hardware/controller testing, real sound devices, long-session performance and all-game gameplay remain outstanding. The new state files are version-specific, not compatible with CipherSMS.

The virtual desktop exercise confirmed save/load hotkeys, PNG and AVI output, input remap save, TAS recording, one native ROM chooser cancellation and normal exit. A repeated chooser sequence was not conclusively verified under Xvfb. TAS movie encoding and deterministic replay were regression-tested; GUI selection/playback, BIOS chooser selection, physical gamepad input and all other manual scenarios still require the native checklist. Code::Blocks metadata was updated, but the IDE itself was not available for a build test.
