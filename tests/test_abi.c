#include "cipherlynx/core_api.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
    assert(cl_core_abi_version()==1);
    assert(strcmp(cl_core_version(),"0.2.0")==0);
    cl_machine* a=cl_machine_create();cl_machine* b=cl_machine_create();
    assert(a&&b&&a!=b);
    assert(cl_machine_frame(a)==CL_FRAME_NO_BIOS);
    char err[128];
    assert(cl_machine_load_cartridge(a,"/nonexistent.lnx",err,sizeof(err))==CL_ERROR);
    assert(strstr(err,"BIOS")!=NULL);
    cl_machine_set_button(a,0,1);assert(cl_machine_button_held(a,0));
    assert(cl_machine_debug_read(a,0xFCB0)==0x80);
    cl_machine_set_button(a,4,1);
    assert(cl_machine_debug_read(a,0xFCB0)==0x81);
    cl_machine_debug_write(a,0xFFF9,1);
    assert(cl_machine_debug_read(a,0xFCB0)==0);
    cl_machine_debug_write(a,0xFFF9,0);
    assert(!cl_machine_button_held(b,0));
    cl_machine_debug_write(a,0x0033,0x7E);
    assert(cl_machine_debug_read(a,0x0033)==0x7E);
    assert(cl_machine_debug_read(b,0x0033)==0);
    cl_trace_report trace={0};
    assert(cl_machine_debug_run_instructions(a,1,&trace)==CL_OK);
    assert(trace.executed_instructions==1 && trace.nominal_cpu_cycles>0);
    assert(cl_machine_debug_run_instructions(NULL,1,&trace)==CL_BAD_ARGUMENT);
    assert(cl_machine_debug_run_instructions(a,1,NULL)==CL_BAD_ARGUMENT);
    assert(cl_machine_debug_mikey_irq(a)==0);
    cl_machine_debug_write(a,0xFD81,0x08);
    assert(cl_machine_debug_mikey_irq(a)==0x08);
    cl_machine_debug_write(a,0xFD80,0x08);
    assert(cl_machine_debug_mikey_irq(a)==0);
    assert(cl_machine_debug_capture_4bpp(a)==CL_ERROR);
    cl_machine_debug_write(a,0xFD92,0x0D);
    assert(cl_machine_debug_capture_4bpp(a)==CL_OK);
    cl_sprite_report sprites={0};
    assert(cl_machine_debug_paint_sprites(a,&sprites)==CL_ERROR);
    assert(sprites.supported==0); /* no BIOS, cannot paint */
    assert(cl_machine_debug_paint_sprites(NULL,&sprites)==CL_BAD_ARGUMENT);
    assert(cl_machine_debug_paint_sprites(a,NULL)==CL_BAD_ARGUMENT);
    cl_video_status video={0};cl_sprite_dma_status dma={0};
    assert(cl_machine_debug_video_status(a,&video)==CL_OK);
    assert(cl_machine_debug_sprite_dma_status(a,&dma)==CL_OK);
    assert(video.completed_frames==0 && dma.completed_jobs==0);
    assert(cl_machine_debug_video_status(NULL,&video)==CL_BAD_ARGUMENT);
    assert(cl_machine_debug_sprite_dma_status(a,NULL)==CL_BAD_ARGUMENT);
    assert(CL_AUDIO_RATE==48000u);
    assert(cl_machine_audio_available(a)==0);
    cl_machine_debug_write(a,0xFD22,4);
    cl_machine_debug_advance_cycles(a,400);
    assert(cl_machine_audio_available(a)==4);
    int16_t pcm[4]={0};
    assert(cl_machine_audio_read(a,pcm,4)==4);
    assert(pcm[0]>0 && pcm[0]<256 && cl_machine_audio_available(a)==0);
    assert(cl_machine_audio_read(a,NULL,4)==0);
    assert(cl_machine_debug_vblank_count(a)==0);
    cl_budget_report budget={0};
    assert(cl_machine_debug_run_budget(a,100,&budget)==CL_OK);
    assert(budget.nominal_cpu_cycles>=100 && budget.steps>0);
    assert(cl_machine_debug_run_budget(NULL,100,&budget)==CL_BAD_ARGUMENT);
    assert(cl_machine_debug_run_budget(a,100,NULL)==CL_BAD_ARGUMENT);
    cl_machine_set_paused(a,1);
    assert(cl_machine_debug_run_budget(a,50,&budget)==CL_OK && budget.steps==0);
    cl_machine_set_paused(a,0);

    cl_machine_debug_advance_cycles(a,1024);
    cl_machine_reset(a);assert(!cl_machine_button_held(a,0));
    cl_cpu_state state;assert(cl_machine_debug_cpu_state(a,&state)==CL_OK);
    assert(state.sp==0xFD && state.p==0x24);
    uint32_t fb[CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT];
    assert(cl_machine_copy_framebuffer(a,fb,CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT)==CL_OK);
    assert(fb[0]==0xFF000000u);
    assert(cl_machine_copy_framebuffer(a,fb,2)==CL_BAD_ARGUMENT);
    char path[4096];assert(cl_persisted_bios_path(path,sizeof(path))==CL_OK);
    assert(strstr(path,"HodgkinsStudios/CipherLynx/lynxboot.img")!=NULL);
    assert(cl_persisted_bios_path(path,1)==CL_BAD_ARGUMENT);
    cl_machine_destroy(a);cl_machine_destroy(b);cl_machine_destroy(NULL);
    puts("CP06 PASS: independent C11 ABI clients, diagnostic trace, LCD, guards, framebuffer");
    return 0;
}
