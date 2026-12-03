#include "HostFeatures.hpp"
#include "DesktopUi.hpp"
#include <cassert>
#include <chrono>
#include <memory>
using namespace lynxui;
int main(){
    const auto dir=fs::temp_directory_path()/ ("cl03-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    const Bytes program={0x80,8,0x20,0,0,5,'B','S','9','3',0xee,0x40,0,0x80,0xfb};
    assert(atomicWrite(dir/"test.bll",program));
    std::unique_ptr<cl_machine,decltype(&cl_machine_destroy)> m(cl_machine_create(),cl_machine_destroy);
    assert(m);char err[512]{};assert(cl_machine_load_cartridge(m.get(),(dir/"test.bll").c_str(),err,sizeof err)==CL_OK);
    assert(cl_machine_get_output_mask(m.get())==15);cl_machine_set_output_mask(m.get(),5);assert(cl_machine_get_output_mask(m.get())==5);cl_machine_set_output_mask(m.get(),15);
    assert(!cl_machine_has_eeprom(m.get()));cl_machine_poke_ram(m.get(),0x4000,0xa5);assert(cl_machine_debug_peek_ram(m.get(),0x4000)==0xa5);
    assert(cl_machine_frame(m.get())==CL_FRAME_READY);auto first=snapshot(m.get());assert(!first.empty());assert(cl_machine_state_size(m.get())==first.size());
    History h;h.push(m.get(),{1,2,3,4},0);cl_machine_set_button(m.get(),4,1);assert(cl_machine_frame(m.get())==CL_FRAME_READY);auto second=snapshot(m.get());assert(first!=second);h.push(m.get(),{5,6,7,8},1);
    size_t cursor=99;std::vector<int16_t> pcm;assert(h.pop(m.get(),cursor,pcm));assert(cursor==0&&pcm==std::vector<int16_t>({7,8,5,6}));assert(snapshot(m.get())==first);
    cl_machine_set_button(m.get(),4,1);assert(cl_machine_frame(m.get())==CL_FRAME_READY);assert(snapshot(m.get())==second);
    std::string e;auto bad=first;bad[20]^=1;assert(!restore(m.get(),bad,e));assert(snapshot(m.get())==second);
    assert(cl_machine_set_model(m.get(),CL_MODEL_LYNX_I)==CL_OK);auto otherModel=snapshot(m.get());assert(!restore(m.get(),first,e));assert(snapshot(m.get())==otherModel);
    assert(cl_machine_set_model(m.get(),CL_MODEL_LYNX_II)==CL_OK);assert(restore(m.get(),first,e));
    auto alt=program;alt[12]=1;assert(atomicWrite(dir/"other.bll",alt));assert(cl_machine_load_cartridge(m.get(),(dir/"other.bll").c_str(),err,sizeof err)==CL_OK);auto otherMedia=snapshot(m.get());assert(!restore(m.get(),first,e));assert(snapshot(m.get())==otherMedia);
    Movie movie{first,{0,1,256,511}},decoded;auto encoded=encodeMovie(movie);assert(decodeMovie(encoded,decoded));assert(decoded.start==first&&decoded.frames==movie.frames);encoded.back()^=1;assert(!decodeMovie(encoded,decoded));
    std::vector<uint32_t> pixels(160*102,0xff0055aa);assert(desktop::writePng((dir/"frame.png").string(),pixels.data(),160,102));auto png=read(dir/"frame.png");assert(png.size()>32&&png[0]==137&&png[1]=='P');
    desktop::AviWriter avi;assert(avi.open((dir/"test.avi").string(),160,102,60,48000));avi.addFrame(pixels.data());std::vector<int16_t> audio(1600,0);avi.addAudio(audio.data(),audio.size());assert(avi.healthy());avi.close();auto video=read(dir/"test.avi");assert(video.size()>pixels.size()*4&&std::string(video.begin(),video.begin()+4)=="RIFF");
    fs::remove_all(dir);
}
