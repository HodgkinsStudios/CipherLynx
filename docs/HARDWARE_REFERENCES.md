# CipherLynx — Atari Lynx Hardware References

These independent materials inform future CPU/Mikey/Suzy accuracy work. **Citing a reference does not mean a behavior is already implemented, measured or verified in CipherLynx.** The present emulator has no claim of cycle-exact or game-complete hardware compatibility.

## Main hardware specification

- [Atari Lynx Hardware Reference (Epyx Handy specification, reorganized)](https://github.com/asterick/atari-lynx-hardware-reference) — consolidated CPU, system bus, memory map/registers, timers, LCD, Suzy sprite engine/math, audio, ComLynx UART and cartridge behavior.
- [System architecture and 16 MHz master clock](https://github.com/asterick/atari-lynx-hardware-reference/blob/main/docs/01-system-overview.md)
- [System bus arbitration and shared-memory ownership](https://github.com/asterick/atari-lynx-hardware-reference/blob/main/docs/04-system-bus.md)
- [LCD scanout, palette and display DMA](https://github.com/asterick/atari-lynx-hardware-reference/blob/main/docs/06-display.md)
- [Suzy sprite engine/SCB and collisions](https://github.com/asterick/atari-lynx-hardware-reference/blob/main/docs/07-sprite-engine.md)
- [Audio oscillators and PWM output](https://github.com/asterick/atari-lynx-hardware-reference/blob/main/docs/09-audio.md)

## Independent programming and cross-checking material

- [Atari Lynx Developer — timer programming](https://atarilynxdeveloper.wordpress.com/2013/10/24/programming-tutorial-part-14timers/)
- [Atari Lynx Developer — cartridge interface](https://atarilynxdeveloper.wordpress.com/2014/01/02/programming-tutorial-part-16cartridges/)
- [Atari Lynx Programming — interrupts](https://book.atarilynx.dev/040-interrupts.html)
- [Atari Lynx Programming — UART](https://book.atarilynx.dev/010-uart-hardware.html)
- [Atari Lynx Programming — startup](https://book.atarilynx.dev/045-startup.html)
- [cc65 Lynx Suzy register header](https://github.com/cc65/cc65/blob/master/include/_suzy.h)
- [AtariAge Lynx FAQ](https://www.atariage.com/Lynx/faq/index.html)

**Evidence hierarchy:** verified original hardware measurements and controlled hardware test ROMs > cross-checked independent emulators / hardware documentation > internal diagnostic regression suites > speculative implementation-breadth estimates. Current test outcomes and open limitations are in `docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md`.
