#ifndef CIPHERLYNX_CORE_API_H
#define CIPHERLYNX_CORE_API_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32)
# if defined(CIPHERLYNX_EXPORTS)
#  define CL_API __declspec(dllexport)
# else
#  define CL_API __declspec(dllimport)
# endif
#elif defined(__GNUC__)
# define CL_API __attribute__((visibility("default")))
#else
# define CL_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define CL_CORE_ABI_VERSION 1u
#define CL_SCREEN_WIDTH 160
#define CL_SCREEN_HEIGHT 102
#define CL_BUTTON_COUNT 9
/* All functions are synchronous, non-reentrant per machine. Machine owns resources.
   Each machine is independent; callers manage synchronization across threads.
   No C++ classes, STL allocations, or compiler-specific ABI cross this boundary. */
typedef struct cl_machine cl_machine;
typedef enum cl_status {CL_OK=0,CL_ERROR=1,CL_BAD_ARGUMENT=2} cl_status;
typedef enum cl_frame_status {CL_FRAME_NO_BIOS=0,CL_FRAME_NO_CARTRIDGE=1,CL_FRAME_NOT_IMPLEMENTED=2,CL_FRAME_READY=3} cl_frame_status;
typedef struct cl_cpu_state {
    uint8_t a,x,y,p,sp,waiting,stopped;
    uint16_t pc;
    uint64_t instruction_cycles;
} cl_cpu_state;
CL_API uint32_t cl_core_abi_version(void);
CL_API const char* cl_core_version(void);
CL_API cl_machine* cl_machine_create(void); /* null on out-of-memory */
CL_API void cl_machine_destroy(cl_machine* machine); /* accepts null */
CL_API cl_status cl_machine_load_bios(cl_machine*,const char* path,char* error,size_t capacity);
CL_API cl_status cl_machine_load_cartridge(cl_machine*,const char* path,char* error,size_t capacity);
CL_API cl_status cl_install_bios(const char* source,char* error,size_t capacity);
CL_API cl_status cl_persisted_bios_path(char* path,size_t capacity);
CL_API cl_status cl_input_config_path(char* path,size_t capacity);
CL_API void cl_machine_reset(cl_machine*);
/* Model changes reset the machine while preserving BIOS and cartridge.
   Same-model requests are no-ops. Default is Lynx II. */
typedef enum cl_model {CL_MODEL_LYNX_I=1, CL_MODEL_LYNX_II=2} cl_model;
CL_API cl_status cl_machine_set_model(cl_machine*,cl_model);
CL_API cl_status cl_machine_get_model(const cl_machine*,cl_model*);
CL_API int cl_machine_has_bios(const cl_machine*);
CL_API int cl_machine_has_cartridge(const cl_machine*);
CL_API void cl_machine_set_paused(cl_machine*,int);
CL_API int cl_machine_is_paused(const cl_machine*);
CL_API void cl_machine_set_button(cl_machine*,unsigned button,int held);
CL_API int cl_machine_button_held(const cl_machine*,unsigned button);
/* Experimental time-sliced frontend frame; not 100% accurate/verified playable.
   CL_FRAME_READY means an emulation timeslice ran, not a certified LCD frame.
   All existing enum values and exported functions remain ABI-compatible. */
CL_API cl_frame_status cl_machine_frame(cl_machine*);
CL_API cl_status cl_machine_copy_framebuffer(const cl_machine*,uint32_t* dst,size_t pixels);
/* Diagnostic CPU/bus API: does not run cartridge boot and is not a realtime scheduler. */
CL_API unsigned cl_machine_debug_step_cpu(cl_machine*);
CL_API cl_status cl_machine_debug_cpu_state(const cl_machine*,cl_cpu_state*);
CL_API uint8_t cl_machine_debug_read(const cl_machine*,uint16_t address);
CL_API void cl_machine_debug_write(cl_machine*,uint16_t address,uint8_t value);
CL_API uint8_t cl_machine_debug_peek_ram(const cl_machine*,uint16_t address);
/* ABI v1 extensions: diagnostic, not gameplay APIs. */
typedef struct cl_trace_report {
    uint64_t executed_instructions;
    uint64_t nominal_cpu_cycles;
    uint16_t last_pc;
    uint8_t halted; /* CPU STP/WAI, not "game finished" */
    uint8_t irq_pending;
    uint8_t cart_block;
    uint16_t cart_offset;
    uint64_t cart_strobes;
} cl_trace_report;
CL_API cl_status cl_machine_debug_run_instructions(cl_machine*,uint32_t limit,cl_trace_report* report);
CL_API uint8_t cl_machine_debug_mikey_irq(const cl_machine*);
/* Copies a single raw 4bpp RAM-backed LCD image into cl_machine_copy_framebuffer.
   Does not emulate display DMA, sprite rendering, scanline timing or audio. */
CL_API cl_status cl_machine_debug_capture_4bpp(cl_machine*);
/* Diagnostic-only sprite painting; framebuffer in RAM can be painted via
   bounded SCB subset. Unsupported types return CL_ERROR with supported=0.
   Partial painting may occur before encountering unsupported data. */
typedef struct cl_sprite_report {
    uint32_t sprites, lines, pixels;
    uint8_t supported;
} cl_sprite_report;
CL_API cl_status cl_machine_debug_paint_sprites(cl_machine*,cl_sprite_report*);
/* ABI-v1 diagnostics: scanline DMA and Suzy sleep/bus handshake.
   All times are nominal CPU cycles, not Lynx-certified cycle timings. */
typedef struct cl_video_status {
    uint64_t captured_lines,completed_frames;
    uint32_t current_line;
} cl_video_status;
typedef struct cl_sprite_dma_status {
    uint64_t remaining_cycles,completed_jobs;
    uint8_t armed,active,cpu_sleeping;
} cl_sprite_dma_status;
CL_API cl_status cl_machine_debug_video_status(const cl_machine*,cl_video_status*);
CL_API cl_status cl_machine_debug_sprite_dma_status(const cl_machine*,cl_sprite_dma_status*);
/* ABI-v1 audio diagnostics: 48kHz mono signed 16-bit PCM from a provisional
   Mikey audio/RC model; silicon and analog accuracy are not certified.
   The SDL frontend queues samples for playback. Read removes queued samples.
   Buffer is bounded to 48000 samples (one second), discarding oldest on overflow. */
#define CL_AUDIO_RATE 48000u
CL_API size_t cl_machine_audio_available(const cl_machine*);
CL_API size_t cl_machine_audio_read(cl_machine*,int16_t* destination,size_t capacity);
/* Additive ABI-v1 stereo output: capacity and result are stereo frames,
   destination must hold 2*capacity int16_t values in L,R order. Independent
   of the legacy mono queue; either or both can be consumed. Bounded to 48000 frames. */
CL_API size_t cl_machine_audio_stereo_available(const cl_machine*);
CL_API size_t cl_machine_audio_stereo_read(cl_machine*,int16_t* destination,size_t frame_capacity);
CL_API uint64_t cl_machine_debug_vblank_count(const cl_machine*);
/* Hardware time progression without CPU execution, for testing math and timers. */
CL_API void cl_machine_debug_advance_cycles(cl_machine*,uint32_t cpu_cycles);
/* ABI-v1 diagnostic: bounded nominal CPU-cycle run for headless testing.
   NOT a production frame scheduler; cycles may overshoot by one instruction.
   When WAI is asserted, peripherals continue ticking in small quanta.
   Does not imply playable games, video or audio accuracy. */
typedef struct cl_budget_report {
    uint64_t steps,nominal_cpu_cycles,completed_frames;
    uint16_t last_pc;
    uint8_t cpu_stopped;
} cl_budget_report;
CL_API cl_status cl_machine_debug_run_budget(cl_machine*,uint32_t nominal_cycles,cl_budget_report*);


/* v0.3 additive state API. State includes volatile hardware and EEPROM cells,
   but no media or host paths. Load requires matching BIOS, cartridge and model.
   Invalid input is rejected without changing the running machine. */
CL_API size_t cl_machine_state_size(cl_machine*);
CL_API size_t cl_machine_save_state(cl_machine*,void* destination,size_t capacity);
CL_API cl_status cl_machine_load_state(cl_machine*,const void* source,size_t size,char* error,size_t capacity);
/* Host presentation controls, independent of emulated hardware registers. */
CL_API void cl_machine_set_output_mask(cl_machine*,uint8_t mask);
CL_API uint8_t cl_machine_get_output_mask(const cl_machine*);
CL_API int cl_machine_has_eeprom(const cl_machine*);
CL_API unsigned cl_machine_cartridge_rotation(const cl_machine*);
/* Explicit physical RAM write, no device or cartridge bus side effects. */
CL_API void cl_machine_poke_ram(cl_machine*,uint16_t address,uint8_t value);

#ifdef __cplusplus
}
#endif
#endif
