# Testing CipherLynx v0.1

The project uses CTest-based **internal regression tests**. Test successes are evidence about the checked functionality, **not** proof that commercial Lynx games are fully playable or that hardware timing matches original devices.

## Current recorded baseline

| Environment | Result | Scope |
|---|---:|---|
| v0.1 GitHub preparation (CP18) Release | **30 / 30 passed** | CPU, bus, Suzy, Mikey, DMA, ZIP, ABI and frontend adapter |
| v0.1 GitHub preparation (CP18) Debug + UBSan | **30 / 30 passed** | Same internal regression matrix with undefined-behavior sanitizer |
| Native GTK3/SDL2 GUI | **Not yet validated** | Development packages unavailable in previous headless environment |
| Commercial-game full playthroughs | **Not certified** | No released game is claimed fully playable |

The v0.1 preparation pass independently reran both test suites (30/30 each), confirmed 34 public `cl_*` exports and checked the core-only SDK build. The native GUI remains untested here because GTK3/SDL2 development headers were unavailable. Full logs are retained in the private development checkpoint, not the public source tree.

## Running automated regressions

```bash
./build_all.sh
```

For sanitizer and standalone core commands, see [BUILDING.md](BUILDING.md). Individual tests can be selected with `ctest --test-dir build/developer -R <name> --output-on-failure`. The ABI and ZIP loader are covered by `tests/test_abi.c` and `tests/test_zip_cartridge.cpp`.

## Manual frontend verification

On a real Ubuntu desktop with the required GTK3/SDL2 packages, build with `./build_emulator.sh` and complete [the manual smoke checklist](../tests/MANUAL_SMOKE_CHECKLIST.md). Verify BIOS, ROM and ZIP loading, video, audio, input remapping, controller attach/removal, reset and clean exit. Use only software you are entitled to test. Do not upload firmware or commercial cartridges to issue reports.

## Accuracy tests still needed

- Differential instruction-level 65SC02 and IRQ timing, including invalid/NOP opcodes.
- Suzy FIFO/per-pixel sprite DMA and bus/arbitration traces.
- Mikey LCD fetch timing, timers and audio against independent references.
- Cartridge variants, ComLynx RX/peer tests, long-run boot/playthrough comparisons.

The [completeness and accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) is the canonical system-level limitation report.
