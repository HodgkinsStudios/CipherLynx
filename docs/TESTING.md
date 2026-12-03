# Testing CipherLynx 0.3

Internal tests establish behavior for checked cases, not full console accuracy. See [compatibility](COMPATIBILITY.md) for the release sweep and [hardware](HARDWARE.md) for physical verification gaps.

## Automated regressions

```bash
./build_all.sh
ctest --test-dir build/developer --output-on-failure
```

Python 3 and developer tools must be enabled for the two Python integration tests. See [build instructions](BUILDING.md) for Debug+UBSan. `tests/test_abi.c` and the Linux export map preserve the public ABI; test sources include CPU, Mikey, Suzy, cartridges, audio, BS93, DMA, frontend adapter and reference sprite workloads.

The v0.3 `v03_state_history_movie_capture` case adds state round-trip/replay and corrupt/mismatched state rejection, rewind/stereo sample order, movie encoding, raw RAM/mix controls, PNG and AVI checks. The v0.3 directional test covers standard SDL controller buttons, raw joystick hats, diagonal input, digital priority, analog fallback, all display rotations and gamepad-only inversion. Physical gamepads still require testing. Historical v0.2 compatibility results remain in the original chart.

## Reproduce the compatibility sweep

Extract the user-supplied collection into a private flat directory; keep the 512-byte BIOS dumps outside the repository. Run:

```bash
python3 tools/bios_compatibility_sweep.py \
  --probe build/developer/cipherlynx_rom_matrix_probe \
  --bios original=/private/lynxboot.img \
  --bios alternate=/private/alternate.bin \
  --rom-dir /private/roms --output-dir /private/results \
  --capture-ticks 32000000,80000000,160000000,320000000
```

The runner starts a fresh machine for every ROM/mode, isolates EEPROM state, captures frames at 2/5/10/20 emulated seconds, records checksums and cumulative stereo statistics, and includes additional developer-only checks. The public compatibility chart reports only the original and alternate BIOS results; firmware-free development executable checks are separate from that chart. A completed time budget alone is not a title-screen pass: review snapshots or compare against previously visually verified frames. Increase the budget for slow startup, use `--include` to select names, and `--input-plan` for sorted `time_ms,button,0-or-1` rows. Example: `12000,A,1` followed by `12200,A,0`. Keep commercial ROMs, BIOS, captures, audio and private saves outside the repository.

## Native frontend validation

Build using `./build_emulator.sh` on Ubuntu with GTK3/SDL2 and complete [manual smoke checklist](../tests/MANUAL_SMOKE_CHECKLIST.md). Check video, audio, input remapping, controller attach/removal, load dialogs, reset, installation and clean exit. Headless adapter tests do not substitute for this.
