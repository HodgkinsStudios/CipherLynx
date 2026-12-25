# CipherLynx — Core API — C ABI v1

[Documentation index](README.md) · [Project README](../README.md)

**HodgkinsStudios CipherLynx** | **v0.3.1 experimental frontend update**

The standalone C++17 emulation core exposes a **stable C ABI** for native consumers. It is independent of GTK3 and SDL2, with `zlib` as a runtime dependency for ZIP loading. See `include/cipherlynx/core_api.h` for the normative signature and structure definitions.

## Binary contract

| Attribute | Contract |
|---|---|
| Shared library | `libCipherLynxCore.so.1` (Linux), `SOVERSION 1` |
| Public ABI | `CL_CORE_ABI_VERSION == 1` |
| Public exported functions | 46 functions with `cl_` prefix (38 inherited + 8 additive) (not additional C++ symbols) |
| Object lifetime | Opaque `cl_machine*`, create and destroy via C functions |
| Calls | Synchronous, not reentrant for a single machine; caller owns concurrency coordination |
| Screen | 160 × 102, 32-bit ARGB pixels |
| Audio | 48,000 Hz, independent mono and interleaved stereo signed 16-bit PCM queues; approximate audio hardware model |
| Cartridge input | `.lnx`, `.lyx`, `.rom`, `.bin`, `.o`, `.bll`, `.zip` (exactly one ROM in ZIP) |
| BIOS | Separate, user-supplied, uncompressed 512-byte file; optional for validated BS93 RAM executables only |

## API groups

| Purpose | Functions |
|---|---|
| Version, lifetime | `cl_core_abi_version`, `cl_core_version`, `cl_machine_create`, `cl_machine_destroy` |
| File / configuration paths | `cl_machine_load_bios`, `cl_machine_load_cartridge`, `cl_install_bios`, `cl_persisted_bios_path`, `cl_input_config_path` |
| Machine state / inputs | `cl_machine_reset`, `cl_machine_set_model`, `cl_machine_get_model`, `cl_machine_has_bios`, `cl_machine_has_cartridge`, `cl_machine_set_paused`, `cl_machine_is_paused`, `cl_machine_set_button`, `cl_machine_button_held` |
| Presentation | `cl_machine_frame`, `cl_machine_copy_framebuffer` |
| CPU and memory diagnostics | `cl_machine_debug_step_cpu`, `cl_machine_debug_cpu_state`, `cl_machine_debug_read`, `cl_machine_debug_write`, `cl_machine_debug_peek_ram`, `cl_machine_debug_run_instructions` |
| Hardware diagnostics | `cl_machine_debug_mikey_irq`, `cl_machine_debug_capture_4bpp`, `cl_machine_debug_paint_sprites`, `cl_machine_debug_video_status`, `cl_machine_debug_sprite_dma_status`, `cl_machine_debug_vblank_count`, `cl_machine_debug_advance_cycles`, `cl_machine_debug_run_budget` |
| Audio | `cl_machine_audio_available`, `cl_machine_audio_read`, `cl_machine_audio_stereo_available`, `cl_machine_audio_stereo_read` |

## Minimal C usage

```c
#include "cipherlynx/core_api.h"

int main(void) {
    if (cl_core_abi_version() != CL_CORE_ABI_VERSION) return 1;
    cl_machine *machine = cl_machine_create();
    if (!machine) return 2;
    /* User supplies a cartridge path; ordinary carts also require BIOS. */
    cl_machine_destroy(machine);
    return 0;
}
```

The library does not ship copyrighted BIOS or cartridges. Link a consumer using the public header and shared core from `docs/BUILDING.md`. `cl_machine_frame()` returns an emulation-timeslice/presentation indication and **must not** be interpreted as certified, cycle-accurate game playback. The `cl_machine_debug_*` family is a diagnostic interface, not a realtime/accuracy guarantee.

## Model selection and stereo (additive ABI v1)

`cl_machine_set_model(machine, CL_MODEL_LYNX_I)` or `CL_MODEL_LYNX_II` selects CPU and audio revision behavior. The default is Lynx II. A changed model resets the machine but preserves loaded BIOS and cartridge. An identical model request is a no-op; invalid arguments are rejected. Model selection is exposed by Configure → Lynx Hardware.

`cl_machine_audio_stereo_available` reports available stereo frames. `cl_machine_audio_stereo_read` consumes frames in L,R order; allocate two signed 16-bit elements per requested frame. Both mono and stereo queues are independently bounded to 48,000 frames/samples. The original mono API is unchanged; use either or both queues. Analog fidelity is not certified.

## ZIP cartridge support

`cl_machine_load_cartridge()` reads supported single-game `.zip` archives without any additional ABI export. Accepted methods are Store and Deflate. It checks archive integrity (including CRC-32) and size/format restrictions; invalid ZIPs leave the previously loaded cartridge intact. The compressed archive is not extracted to a file on disk. Encrypted, ZIP64, split ZIP and multi-recognized-ROM archives are not supported.

## BIOS-optional development executable launch

A valid BS93 RAM executable can be passed to `cl_machine_load_cartridge()` without first loading firmware. The machine initializes the development launch state and transfers control to the executable's declared RAM entry point. Without BIOS, the boot-ROM and interrupt-vector overlays start disabled, permitting the program to install RAM vectors. `cl_machine_has_bios()` remains false, while `cl_machine_has_cartridge()` and `cl_machine_frame()==CL_FRAME_READY` report the loaded/running program. This works for supported ZIPs as well as individual files; reset reloads the same RAM image. Normal LNX/raw images still require the real BIOS. Rejecting invalid or BIOS-required loads preserves the previously loaded image. There is no new ABI export, embedded firmware, HLE bootstrap or bypass for ordinary cartridge images.

## Compatibility policy

Do not change exported signatures, symbol names or ABI major 1 during a housekeeping pass. New platform and hardware work must be tested against `tests/test_abi.c` and an exported-symbol list. The release version is 0.3.1; the ABI major remains 1.

## v0.3 state and host controls (eight additive ABI v1 functions)

- `cl_machine_state_size` returns the current encoded size, or zero if unavailable. `cl_machine_save_state` writes the complete versioned state into caller-owned storage and returns bytes written (zero on failure). A loaded cartridge is required.
- `cl_machine_load_state` validates format, length, CRC, media identity and model before committing. Load the matching ROM and BIOS first. Invalid or mismatched state loads do not replace the existing machine. Use trusted local states; checksum is not authentication. State format v1 does not promise cross-release compatibility.
- `cl_machine_set_output_mask` and `cl_machine_get_output_mask` control four host stereo mix bits (bit 0–3; default 15). They do not stop hardware channel timing or change the legacy mono API. This host preference is not part of a snapshot.
- `cl_machine_has_eeprom` exposes EEPROM presence; `cl_machine_cartridge_rotation` exposes the LNX rotation metadata (0 none, 1 left, 2 right).
- `cl_machine_poke_ram` writes physical RAM without peripheral side effects; intended for explicitly enabled host RAM cheats. No automatic game patches are introduced.

Snapshots include volatile EEPROM cells but not persistence paths. Restore does not roll back disk files. Rewind and TAS are disabled for EEPROM cartridges in the desktop.
