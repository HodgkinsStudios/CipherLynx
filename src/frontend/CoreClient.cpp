#include "CoreClient.hpp"
#include <new>
namespace cipherlynx {
const char* buttonName(Button b){
    static constexpr const char* names[]={"Up","Down","Left","Right","A","B","Option 1","Option 2","Pause"};
    unsigned i=static_cast<unsigned>(b);return i<kButtonCount?names[i]:"Unknown";
}
Machine::Machine():handle_(cl_machine_create()){if(!handle_)throw std::bad_alloc();}
Machine::~Machine(){cl_machine_destroy(handle_);}
Result Machine::loadBios(const std::filesystem::path& p){
    char err[1024]={};auto ret=cl_machine_load_bios(handle_,p.string().c_str(),err,sizeof(err));
    return {ret==CL_OK,err};
}
Result Machine::loadCartridge(const std::filesystem::path& p){
    char err[1024]={};auto ret=cl_machine_load_cartridge(handle_,p.string().c_str(),err,sizeof(err));
    return {ret==CL_OK,err};
}
void Machine::reset(){cl_machine_reset(handle_);input_.clear();}
bool Machine::biosLoaded()const{return cl_machine_has_bios(handle_)!=0;}
bool Machine::cartridgeLoaded()const{return cl_machine_has_cartridge(handle_)!=0;}
void Machine::setPaused(bool v){cl_machine_set_paused(handle_,v);}
bool Machine::paused()const{return cl_machine_is_paused(handle_)!=0;}
bool Machine::frame(){return cl_machine_frame(handle_)==CL_FRAME_READY;}
bool Machine::copyFrame(std::array<uint32_t,CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT>& output)const{
    return cl_machine_copy_framebuffer(handle_,output.data(),output.size())==CL_OK;
}
std::size_t Machine::readAudio(int16_t* output,std::size_t samples){
    return cl_machine_audio_read(handle_,output,samples);
}
std::size_t Machine::readStereo(int16_t* output,std::size_t frames){
    return cl_machine_audio_stereo_read(handle_,output,frames);
}
void Machine::syncInput(){for(unsigned i=0;i<kButtonCount;++i)cl_machine_set_button(handle_,i,input_.held[i]);}
std::filesystem::path persistedBootRomPath(){char p[4096]={};return cl_persisted_bios_path(p,sizeof(p))==CL_OK?p:std::string{};}
std::filesystem::path inputConfigPath(){char p[4096]={};return cl_input_config_path(p,sizeof(p))==CL_OK?p:std::string{};}
Result persistBootRom(const std::filesystem::path& source,const std::filesystem::path& destination){
    if(destination!=persistedBootRomPath())return Result::failure("BIOS must be installed at the configured application path.");
    char err[1024]={};auto r=cl_install_bios(source.string().c_str(),err,sizeof(err));
    return {r==CL_OK,err};
}
}
