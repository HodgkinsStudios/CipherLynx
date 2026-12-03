#include "cipherlynx/core_api.h"
#include "CipherLynxCore.hpp"
#include <algorithm>
#include <cstring>
#include <new>
#include <string>

struct cl_machine { cipherlynx::Machine machine; };
namespace {
void copyString(const std::string& value,char* dst,size_t capacity) {
    if(!dst||!capacity)return;
    const auto n=std::min(value.size(),capacity-1);
    std::memcpy(dst,value.data(),n);dst[n]='\0';
}
cl_status resultToStatus(const cipherlynx::Result& r,char* error,size_t cap) {
    copyString(r.message,error,cap);return r.ok?CL_OK:CL_ERROR;
}
}
extern "C" {
uint32_t cl_core_abi_version(void){return CL_CORE_ABI_VERSION;}
const char* cl_core_version(void){return "0.3.0";}
cl_machine* cl_machine_create(void){try{return new cl_machine{};}catch(...){return nullptr;}}
void cl_machine_destroy(cl_machine* m){delete m;}
cl_status cl_machine_load_bios(cl_machine* m,const char* p,char* e,size_t n){
    if(!m||!p||!*p)return resultToStatus(cipherlynx::Result::failure("Invalid machine or BIOS path."),e,n),CL_BAD_ARGUMENT;
    try{return resultToStatus(m->machine.loadBios(p),e,n);}catch(const std::exception& x){copyString(x.what(),e,n);return CL_ERROR;}
}
cl_status cl_machine_load_cartridge(cl_machine* m,const char* p,char* e,size_t n){
    if(!m||!p||!*p)return resultToStatus(cipherlynx::Result::failure("Invalid machine or cartridge path."),e,n),CL_BAD_ARGUMENT;
    try{return resultToStatus(m->machine.loadCartridge(p),e,n);}catch(const std::exception& x){copyString(x.what(),e,n);return CL_ERROR;}
}
cl_status cl_install_bios(const char* p,char* e,size_t n){
    if(!p||!*p){copyString("Invalid BIOS source path.",e,n);return CL_BAD_ARGUMENT;}
    try{return resultToStatus(cipherlynx::persistBootRom(p,cipherlynx::persistedBootRomPath()),e,n);}catch(const std::exception& x){copyString(x.what(),e,n);return CL_ERROR;}
}
cl_status cl_persisted_bios_path(char* p,size_t n){try{const auto s=cipherlynx::persistedBootRomPath().string();if(!p||n<=s.size())return CL_BAD_ARGUMENT;copyString(s,p,n);return CL_OK;}catch(...){return CL_ERROR;}}
cl_status cl_input_config_path(char* p,size_t n){try{const auto s=cipherlynx::inputConfigPath().string();if(!p||n<=s.size())return CL_BAD_ARGUMENT;copyString(s,p,n);return CL_OK;}catch(...){return CL_ERROR;}}
void cl_machine_reset(cl_machine* m){if(m)m->machine.reset();}
cl_status cl_machine_set_model(cl_machine* m,cl_model model){
    if(!m||(model!=CL_MODEL_LYNX_I&&model!=CL_MODEL_LYNX_II))return CL_BAD_ARGUMENT;
    bool ii=model==CL_MODEL_LYNX_II;
    if(m->machine.lynxII()!=ii){m->machine.setLynxII(ii);m->machine.reset();}
    return CL_OK;
}
cl_status cl_machine_get_model(const cl_machine* m,cl_model* model){
    if(!m||!model)return CL_BAD_ARGUMENT;
    *model=m->machine.lynxII()?CL_MODEL_LYNX_II:CL_MODEL_LYNX_I;return CL_OK;
}
int cl_machine_has_bios(const cl_machine* m){return m&&m->machine.biosLoaded();}
int cl_machine_has_cartridge(const cl_machine* m){return m&&m->machine.cartridgeLoaded();}
void cl_machine_set_paused(cl_machine* m,int v){if(m)m->machine.setPaused(v!=0);}
int cl_machine_is_paused(const cl_machine* m){return m&&m->machine.paused();}
void cl_machine_set_button(cl_machine* m,unsigned b,int held){if(m&&b<CL_BUTTON_COUNT)m->machine.input().set(static_cast<cipherlynx::Button>(b),held!=0);}
int cl_machine_button_held(const cl_machine* m,unsigned b){return m&&b<CL_BUTTON_COUNT&&m->machine.input().get(static_cast<cipherlynx::Button>(b));}
cl_frame_status cl_machine_frame(cl_machine* m){
    if(!m)return CL_FRAME_NO_BIOS;
    switch(m->machine.frame()){
        case cipherlynx::ExecutionStatus::NoBios:return CL_FRAME_NO_BIOS;
        case cipherlynx::ExecutionStatus::NoCartridge:return CL_FRAME_NO_CARTRIDGE;
        case cipherlynx::ExecutionStatus::Rendered:return CL_FRAME_READY;
        default:return CL_FRAME_NOT_IMPLEMENTED;
    }
}
cl_status cl_machine_copy_framebuffer(const cl_machine* m,uint32_t* dst,size_t pixels){
    if(!m||!dst||pixels<CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT)return CL_BAD_ARGUMENT;
    const auto& fb=m->machine.screen().pixels;
    std::copy(fb.begin(),fb.end(),dst);return CL_OK;
}
unsigned cl_machine_debug_step_cpu(cl_machine* m){return m?m->machine.debugStep():0;}
cl_status cl_machine_debug_cpu_state(const cl_machine* m,cl_cpu_state* s){
    if(!m||!s)return CL_BAD_ARGUMENT;
    const auto& c=m->machine.cpu();
    *s={c.a,c.x,c.y,c.p,c.sp,static_cast<uint8_t>(c.waiting),static_cast<uint8_t>(c.stopped),c.pc,c.ticks};return CL_OK;
}
uint8_t cl_machine_debug_read(const cl_machine* m,uint16_t addr){return m?m->machine.debugBus().read(addr):0;}
void cl_machine_debug_write(cl_machine* m,uint16_t addr,uint8_t v){if(m)m->machine.debugBus().write(addr,v);}
uint8_t cl_machine_debug_peek_ram(const cl_machine* m,uint16_t addr){return m?m->machine.debugBus().peekRam(addr):0;}
cl_status cl_machine_debug_run_instructions(cl_machine* m,uint32_t limit,cl_trace_report* r){
    if(!m||!r)return CL_BAD_ARGUMENT;
    const auto result=m->machine.debugRunInstructions(limit);
    *r={result.executed,result.cycles,result.pc,static_cast<uint8_t>(result.halted),
        m->machine.debugMikey().pending,m->machine.debugPort().block(),
        m->machine.debugPort().offset(),m->machine.debugPort().strobes()};
    return CL_OK;
}
uint8_t cl_machine_debug_mikey_irq(const cl_machine* m){return m?m->machine.debugMikey().pending:0;}
cl_status cl_machine_debug_capture_4bpp(cl_machine* m){
    if(!m)return CL_BAD_ARGUMENT;
    return m->machine.debugCapture4bpp()?CL_OK:CL_ERROR;
}
cl_status cl_machine_debug_paint_sprites(cl_machine* m,cl_sprite_report* r){
    if(!m||!r)return CL_BAD_ARGUMENT;
    const auto result=m->machine.debugRenderSprites();
    *r={result.sprites,result.lines,result.pixels,static_cast<uint8_t>(result.supported)};
    return result.supported?CL_OK:CL_ERROR;
}
cl_status cl_machine_debug_video_status(const cl_machine* m,cl_video_status* s){
    if(!m||!s)return CL_BAD_ARGUMENT;
    const auto state=m->machine.debugVideoStatus();
    *s={state.capturedLines,state.completedFrames,state.currentLine};
    return CL_OK;
}
cl_status cl_machine_debug_sprite_dma_status(const cl_machine* m,cl_sprite_dma_status* s){
    if(!m||!s)return CL_BAD_ARGUMENT;
    const auto state=m->machine.debugDmaStatus();
    *s={state.remaining,state.completed,static_cast<uint8_t>(state.armed),
        static_cast<uint8_t>(state.active),static_cast<uint8_t>(state.cpuSleeping)};
    return CL_OK;
}
size_t cl_machine_audio_available(const cl_machine* m){return m?m->machine.audioAvailable():0;}
size_t cl_machine_audio_read(cl_machine* m,int16_t* destination,size_t capacity){
    return m?m->machine.readAudio(destination,capacity):0;
}
size_t cl_machine_audio_stereo_available(const cl_machine* m){return m?m->machine.stereoAvailable():0;}
size_t cl_machine_audio_stereo_read(cl_machine* m,int16_t* destination,size_t frames){
    return m?m->machine.readStereo(destination,frames):0;
}
uint64_t cl_machine_debug_vblank_count(const cl_machine* m){return m?m->machine.debugVblankCount():0;}
void cl_machine_debug_advance_cycles(cl_machine* m,uint32_t cycles){
    if(m)m->machine.debugAdvanceCycles(cycles);
}
cl_status cl_machine_debug_run_budget(cl_machine* m,uint32_t budget,cl_budget_report* r){
    if(!m||!r)return CL_BAD_ARGUMENT;
    const auto result=m->machine.debugRunBudget(budget);
    *r={result.steps,result.cycles,result.newFrames,result.pc,
        static_cast<uint8_t>(result.cpuStopped)};
    return CL_OK;
}


size_t cl_machine_state_size(cl_machine* m){try{return m?m->machine.saveState().size():0;}catch(...){return 0;}}
size_t cl_machine_save_state(cl_machine* m,void* dest,size_t cap){try{if(!m||!dest)return 0;auto b=m->machine.saveState();if(b.empty()||b.size()>cap)return 0;std::memcpy(dest,b.data(),b.size());return b.size();}catch(...){return 0;}}
cl_status cl_machine_load_state(cl_machine* m,const void* src,size_t n,char* e,size_t cap){try{if(m&&m->machine.loadState(static_cast<const uint8_t*>(src),n)){copyString("",e,cap);return CL_OK;}}catch(...){}copyString("Invalid state or BIOS/cartridge/model mismatch",e,cap);return CL_ERROR;}
void cl_machine_set_output_mask(cl_machine* m,uint8_t mask){if(m)m->machine.setOutputMask(mask);}
uint8_t cl_machine_get_output_mask(const cl_machine* m){return m?m->machine.outputMask():0;}
int cl_machine_has_eeprom(const cl_machine* m){return m&&m->machine.hasEeprom();}
unsigned cl_machine_cartridge_rotation(const cl_machine* m){return m?m->machine.rotation():0;}
void cl_machine_poke_ram(cl_machine* m,uint16_t a,uint8_t v){if(m)m->machine.pokeRam(a,v);}
}
