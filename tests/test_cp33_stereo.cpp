#include "../src/core/CipherLynxCore.hpp"
#include "cipherlynx/core_api.h"
#include <array>
#include <cassert>
using namespace cipherlynx;
static std::array<int16_t,2> settled(Mikey& m){
    for(unsigned i=0;i<200;i++)m.pushAudioSample();
    std::array<int16_t,400> v{};assert(m.readStereo(v.data(),200)==200);
    return {v[398],v[399]};
}
int main(){
    Mikey m;m.reset();m.write(0x22,60);auto a=settled(m);assert(a[0]==a[1] && a[0]>0);
    m.write(0x50,0x01);auto b=settled(m);assert(b[0]==a[0] && b[1]==0);
    m.write(0x50,0x10);auto c=settled(m);assert(c[0]==0 && c[1]==a[1]);
    m.write(0x50,0);m.write(0x40,0x3c);m.write(0x44,0x11);
    auto d=settled(m);assert(d[0]>0 && d[0]<d[1] && d[1]<a[1]);
    m.stereoHardware=false;auto e=settled(m);assert(e==a);
    assert(m.pendingAudio()==1000); // legacy queue independent of stereo reads
    m.reset();assert(!m.stereoHardware && m.stereoPcm.empty() && !m.pendingAudio());
    for(unsigned i=0;i<Mikey::kMaxAudioSamples+2;i++)m.pushAudioSample();
    assert(m.stereoPcm.size()==Mikey::kMaxAudioSamples && m.pendingAudio()==Mikey::kMaxAudioSamples);
    assert(m.readStereo(nullptr,1)==0 && m.stereoPcm.size()==Mikey::kMaxAudioSamples);
    cl_machine* h=cl_machine_create();assert(h);
    cl_machine_debug_write(h,0xfd22,40);cl_machine_debug_write(h,0xfd50,1);
    cl_machine_debug_advance_cycles(h,1000);
    assert(cl_machine_audio_stereo_available(h)==12 && cl_machine_audio_available(h)==12);
    std::array<int16_t,8> pcm{};assert(cl_machine_audio_stereo_read(h,pcm.data(),4)==4);
    assert(pcm[0]>0 && pcm[1]==0 && pcm[2]>0 && pcm[3]==0);
    assert(cl_machine_audio_stereo_available(h)==8 && cl_machine_audio_available(h)==12);
    assert(cl_machine_audio_stereo_read(nullptr,pcm.data(),4)==0);
    assert(cl_machine_audio_stereo_read(h,nullptr,4)==0);
    cl_machine_destroy(h);
}
