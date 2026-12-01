#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <array>
#include <iostream>
using namespace cipherlynx;

static int16_t sampleAfterSettle(Mikey& m){
    m.advanceCpuCycles(4'000);
    std::array<int16_t,48> a{};
    assert(m.readAudio(a.data(),a.size())==a.size());
    return a.back();
}
int main(){
    // DONE is writable, BORROW_IN injects one clock; dynamic flags settle.
    Mikey m;m.reset();m.write(0x04,0);m.write(0x06,1);m.write(0x05,0x98);
    m.write(0x07,0x08);
    assert(m.read(0x07)==8);
    m.write(0x07,0);assert(m.read(0x07)==0);
    m.advanceCpuCycles(3);assert((m.read(0x07)&0x07)==0);
    m.advanceCpuCycles(1);assert((m.read(0x07)&0x07)==6);
    m.advanceCpuCycles(1);assert((m.read(0x07)&0x07)==0);
    m.advanceCpuCycles(3);assert((m.read(0x07)&0x0F)==0x0F);
    assert(m.pending==2);
    m.write(0x80,0x02);assert(m.pending==0);
    m.advanceCpuCycles(1);assert((m.read(0x07)&0x0F)==8);
    m.write(0x05,0xD8);assert(!(m.read(0x07)&8));

    // The same pulse status semantics apply to audio channel counters.
    Mikey audio;audio.reset();audio.write(0x24,0);
    audio.write(0x26,1);audio.write(0x25,0x18);
    audio.advanceCpuCycles(4);assert((audio.read(0x27)&7)==6);
    audio.advanceCpuCycles(4);assert((audio.read(0x27)&7)==7);

    // Lynx-II register attenuation and channel-mute routing fold down through
    // mono without modifying the default output of original Lynx games.
    Mikey stereo;stereo.reset();stereo.write(0x22,40);
    const auto all=sampleAfterSettle(stereo);assert(all>0);
    stereo.write(0x50,0x11); // disable channel 0 on both ears
    const auto muted=sampleAfterSettle(stereo);assert(muted==0);
    stereo.write(0x50,0x01); // disable channel 0 on right only
    const auto leftOnly=sampleAfterSettle(stereo);assert(leftOnly>0 && leftOnly<all);
    stereo.write(0x50,0x00);
    stereo.write(0x40,0x33);stereo.write(0x44,0x11);
    const auto attenuated=sampleAfterSettle(stereo);
    assert(attenuated>0 && attenuated<all);
    std::cout<<"CP12 timer/audio CTLB clock/borrow pulse and stereo fold-down PASS\n";
}
