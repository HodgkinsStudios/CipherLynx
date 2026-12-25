# CipherLynx — Hardware accuracy

[Documentation index](README.md) · [Project README](../README.md)

## Recorded v0.3.1 verification

| Check | Result |
|---|---:|
| Release regression suite | 71 / 71 |
| Debug + UBSan regression suite | 71 / 71 |
| Reconstructed sprite workloads | 40 workloads / 80 renderer-path comparisons |
| Public C ABI exports | 46 / 46 preserved |
| State, framebuffer, PCM and restore/replay comparisons | 238 / 238 matched |
| Selected 20-second comparisons | 18 / 18 matched |

The regression suites cover selected CPU, Mikey, Suzy, cartridge, rendering and state behavior. The two build configurations exercise overlapping tests.

## Diagnostic sources and evidence

- [Lynx hardware tests](https://github.com/drhelius/lynx-tests): published video and collision CRCs used in reconstructed sprite workloads. These are internal reconstructions, not executions of the original external test ROMs.
- [Atari Lynx Hardware Reference](https://github.com/asterick/atari-lynx-hardware-reference): hardware specifications.
- [Hardware implementation](HARDWARE.md): subsystem details and remaining limitations.
- [v0.3.1 verification](V031_VERIFICATION.md): exact comparison scope, firmware hashes and recorded evidence.
- [Testing and reproduction](TESTING.md): commands and regression methodology.

A comprehensive scored external diagnostic ROM register has not been established. The deterministic comparisons establish agreement with the earlier emulator build, not physical hardware.

## Limitations

Exact CPU bus timing, shared-bus arbitration, DRAM refresh, Suzy DMA/FIFO, LCD contention, analog audio and physical peripheral behavior remain incomplete or unverified. The recorded results do not establish a universal hardware accuracy percentage.

Historical startup results are documented separately in [game compatibility](COMPATIBILITY.md).
