# CipherLynx — Hardware implementation and limitations

[Documentation index](README.md) · [Project README](../README.md)

This subsystem assessment originates from v0.2; v0.3.1 retained hardware execution behavior. CipherLynx is an experimental low-level emulator. See [hardware accuracy](ACCURACY.md) for current recorded verification. Startup compatibility is not a measurement of cycle accuracy or full gameplay. Hardware implementation status below reflects the current source; no arbitrary completeness percentage is assigned.

| Subsystem | Implemented | Remaining limitations |
|---|---|---|
| 65SC02 CPU | All opcode values decoded, CMOS arithmetic and IRQs, Lynx I/II instruction differences, page-mode fetch timing, read-modify-write bus reads, access-edge scheduling | Exact dummy reads, variable DTACK, physical bus and refresh timing |
| Memory | 64 KiB RAM, MAPCTL overlays, 16 MHz master clock, BIOS startup | Full shared-bus arbitration and DRAM refresh |
| Suzy | Sprite SCBs, packed/literal decoding, scaling, tilt, stretch, palettes, collision and staged DMA; shared math registers, busy/unsafe flags and signed arithmetic quirks | Physical FIFO and per-pixel DMA timing, exact math carry/division/unsafe quirks |
| Mikey timers and IRQ | Linked timers, prescaler, IRQ acknowledgement, CPU sleep/SDONE handshake; isolated Timer 6 selector 7 | Physical confirmation of selector-7 128 µs timing and edge cases |
| LCD | 160 × 102, timed DMA fetch groups and live palette sampling | Exact contention: approximate experimental LCD stalls disabled by default after visual regressions |
| Audio | Four channels, LFSR, signed integrating DAC, stereo attenuation and routing | Analog response, exact sample fidelity |
| Cartridge | Real BIOS boot, BS93 direct launch, ZIP, AUDIN bank selection, Microwire EEPROM and persistent saves | Special formats and physical EEPROM validation |
| ComLynx | Local TX/RX, echo, parity/framing/overrun, break, IRQs, turbo clock | External peers, cable/transport and physical serial timing |
| Controls / models | Button registers, LEFTHAND and core Lynx I/II selection | Native desktop hotplug testing; model selector not exposed in GUI |

## Independent accuracy evidence

The regression suite reconstructs 40 hardware-measured sprite workloads, checking published video and collision CRCs in both the direct and scheduled DMA renderers (80 renderer-path comparisons). Original external hardware test ROM execution and timing are not certified. The Timer 6 correction is cross-checked against Handy and resolves the observed T-Tris timeout; its exact silicon timing is not independently measured. No game-specific workarounds were introduced.

## Development priorities

1. Validate against physical Lynx and independently compiled hardware test programs.
2. Complete CPU/Suzy/LCD shared bus arbitration, DRAM refresh and sprite DMA/FIFO timing.
3. Resolve remaining math, audio, cartridge and model differences.
4. Implement and verify external ComLynx transport.
5. Validate interactive desktop and long gameplay sessions.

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

**Evidence hierarchy:** verified original hardware measurements and controlled hardware test ROMs > cross-checked independent emulators / hardware documentation > internal diagnostic regression suites > speculative implementation-breadth estimates. See the implementation table above for current limitations.

## Hardware-reference verification

- [Hardware-measured Lynx tests](https://github.com/drhelius/lynx-tests) — `sprites1` through `sprites5` expected video/collision CRCs and shared semantic buffer configuration; `math/tests.s` accumulator flag sequence. Reconstructed internal workloads only, not original ROM execution or timing tests.
- [Suzy math register specification](https://github.com/asterick/atari-lynx-hardware-reference/blob/main/docs/08-math.md) — unsafe ports, arithmetic and flags.
- [Handy emulator](https://github.com/libretro/libretro-handy) — independent cross-check for sprite geometry and collision semantics, not physical hardware measurement.
