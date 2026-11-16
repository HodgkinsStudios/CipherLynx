# CipherLynx Core SDK — Public C ABI v1

**HodgkinsStudios CipherLynx** | **v0.1 experimental developer preview**

The standalone C++17 emulation core exposes a **stable C ABI** for native consumers. It is independent of GTK3 and SDL2, with `zlib` as a runtime dependency for ZIP loading. See `include/cipherlynx/core_api.h` for the normative signature and structure definitions.

## Binary contract

| Attribute | Contract |
|---|---|
| Shared library | `libCipherLynxCore.so.1` (Linux), `SOVERSION 1` |
| Public ABI | `CL_CORE_ABI_VERSION == 1` |
| Public exported functions | 34 functions with `cl_` prefix (not additional C++ symbols) |
| Object lifetime | Opaque `cl_machine*`, create and destroy via C functions |
| Calls | Synchronous, not reentrant for a single machine; caller owns concurrency coordination |
| Screen | 160 × 102, 32-bit ARGB pixels |
| Audio | 48,000 Hz, mono, signed 16-bit PCM queue; approximate audio hardware model |
| Cartridge input | `.lnx`, `.lyx`, `.rom`, `.bin`, `.o`, `.zip` (exactly one ROM in ZIP) |
| BIOS | Separate, user-supplied, uncompressed 512-byte file |

## API groups

| Purpose | Functions |
|---|---|
| Version, lifetime | `cl_core_abi_version`, `cl_core_version`, `cl_machine_create`, `cl_machine_destroy` |
| File / configuration paths | `cl_machine_load_bios`, `cl_machine_load_cartridge`, `cl_install_bios`, `cl_persisted_bios_path`, `cl_input_config_path` |
| Machine state / inputs | `cl_machine_reset`, `cl_machine_has_bios`, `cl_machine_has_cartridge`, `cl_machine_set_paused`, `cl_machine_is_paused`, `cl_machine_set_button`, `cl_machine_button_held` |
| Presentation | `cl_machine_frame`, `cl_machine_copy_framebuffer` |
| CPU and memory diagnostics | `cl_machine_debug_step_cpu`, `cl_machine_debug_cpu_state`, `cl_machine_debug_read`, `cl_machine_debug_write`, `cl_machine_debug_peek_ram`, `cl_machine_debug_run_instructions` |
| Hardware diagnostics | `cl_machine_debug_mikey_irq`, `cl_machine_debug_capture_4bpp`, `cl_machine_debug_paint_sprites`, `cl_machine_debug_video_status`, `cl_machine_debug_sprite_dma_status`, `cl_machine_debug_vblank_count`, `cl_machine_debug_advance_cycles`, `cl_machine_debug_run_budget` |
| Audio | `cl_machine_audio_available`, `cl_machine_audio_read` |

## Minimal C usage

```c
#include "cipherlynx/core_api.h"

int main(void) {
    if (cl_core_abi_version() != CL_CORE_ABI_VERSION) return 1;
    cl_machine *machine = cl_machine_create();
    if (!machine) return 2;
    /* User supplies BIOS and cartridge paths before requesting frames. */
    cl_machine_destroy(machine);
    return 0;
}
```

The library does not ship copyrighted BIOS or cartridges. Link a consumer using the public header and shared core from `docs/BUILDING.md`. `cl_machine_frame()` returns an emulation-timeslice/presentation indication and **must not** be interpreted as certified, cycle-accurate game playback. The `cl_machine_debug_*` family is a diagnostic interface, not a realtime/accuracy guarantee.

## ZIP cartridge support

`cl_machine_load_cartridge()` reads supported single-game `.zip` archives without any additional ABI export. Accepted methods are Store and Deflate. It checks archive integrity (including CRC-32) and size/format restrictions; invalid ZIPs leave the previously loaded cartridge intact. The compressed archive is not extracted to a file on disk. Encrypted, ZIP64, split ZIP and multi-recognized-ROM archives are not supported.

## Compatibility policy

Do not change exported signatures, symbol names or ABI major 1 during a housekeeping pass. New platform and hardware work must be tested against `tests/test_abi.c` and an exported-symbol list. The v0.1 GitHub preparation updates the presentation version and documentation, **not** the ABI or hardware algorithms.
