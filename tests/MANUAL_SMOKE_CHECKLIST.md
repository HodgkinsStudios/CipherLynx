# v0.3.1 native desktop checklist

On Ubuntu with SDL2 and GTK3 runtime libraries:

- Check System, Light and Dark appearance, theme/status persistence, Cairo/bitmap fallback, all seven Preferences tabs, menu keyboard navigation and keyboard shortcuts.
- Launch empty, open and cancel BIOS/ROM dialogs; load valid BIOS and normal ROM, reject invalid files; load a BS93 executable without BIOS; load single-ROM ZIP and drag/drop.
- Verify aspect-preserving fullscreen, stretched fullscreen, ESC cycling, F11, window resizing, automatic/manual rotation and display-relative directions.
- Test all nine Lynx buttons, keyboard remapping, raw and mapped gamepads, hotplug, unassign/default/save, restart persistence, focus loss and pause while editing settings.
- Check Lynx I/II switch resets but preserves loaded media, stereo audio, four Mikey output toggles, mute and speed; verify actual speaker and gamepad behavior.
- Test five slots, mismatch/corruption rejection, rewind, fast-forward, PNG, AVI with stereo PCM, folder selection, timer/toast and TAS recording/playback. Verify disabled rewind/TAS on EEPROM cartridges, safe EEPROM persistence and explicit RAM cheats.
- Open About; quit using menu/window close, including after native dialog cancellation. Verify no orphan process.

Virtual desktop smoke and synthetic tests are separate from physical-device validation; record actual observations before marking native tests passed.
