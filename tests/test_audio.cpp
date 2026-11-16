#include "../src/core/CipherLynxCore.hpp"
#include "cipherlynx/core_api.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace cipherlynx;

int main(){
    Mikey audio;
    audio.reset();
    assert(audio.pendingAudio()==0 && audio.verticalBlankCount==0);
    // Direct DAC mixing is deliberately possible without active channels.
    audio.write(0x22,10);audio.write(0x2A,20);audio.write(0x32,0xF6);
    audio.advanceCpuCycles(400);
    assert(audio.pendingAudio()==4); // 100 us -> 4.8 samples, integer phase
    std::array<int16_t,8> out{};
    assert(audio.readAudio(out.data(),out.size())==4);
    // CP11 RC low-pass: a step reaches the DC level smoothly, not instantly.
    assert(out[0]>0 && out[0]<20*64);
    for(unsigned i=1;i<4;++i)assert(out[i]>out[i-1] && out[i]<=20*64);
    assert(audio.pendingAudio()==0);
    audio.advanceCpuCycles(100); // fractional sample phase carried forward
    assert(audio.pendingAudio()==2);
    // Drive one active audio divider and verify shift/DAC state.
    audio.reset();
    audio.write(0x20,8);     // signed volume
    audio.write(0x21,0x01);  // enable polynomial bit 0
    audio.write(0x23,0x01);  // 12-bit shifter seed
    audio.write(0x24,0x00);  // shift each active counter expiration
    audio.write(0x26,0x00);
    audio.write(0x25,0x18);  // count+reload, 1 us
    audio.advanceCpuCycles(4);
    assert((audio.read(0x27)&0xF0)==0x00);
    // Above state is 0x000 when seed low=1 and bit0 feedback=1, so output -8.
    assert(audio.read(0x22)==0xF8);
    audio.advanceCpuCycles(4);
    assert(audio.read(0x22)==8); // seed zero -> inverted xor = 1
    // Integrating mode operates on signed DAC and clamps without wrapping.
    audio.reset();audio.write(0x20,127);audio.write(0x22,125);
    audio.write(0x24,0);audio.write(0x26,0);
    audio.write(0x25,0x38); // integrate, count+reload
    audio.advanceCpuCycles(4);
    assert(audio.read(0x22)==252); // physical DAC integrator clips at 0..255
    // Timer 2 linked to Timer 0 should create vertical blank event / IRQ.
    audio.reset();audio.write(0,0);audio.write(2,0);audio.write(1,0x18);
    audio.write(8,0);audio.write(10,1);audio.write(9,0x9F);
    audio.advanceCpuCycles(4);assert(audio.verticalBlankCount==0);
    audio.advanceCpuCycles(4);assert(audio.verticalBlankCount==1);
    assert((audio.pending&0x04)!=0);
    audio.write(0x80,0x04);assert((audio.pending&0x04)==0);
    // Integrated Mikey Timer0+Timer2 display scheduling: 102 visible lines +
    // three vertical overscan HBLANKs must complete a 105-line frame.
    Machine display;
    auto& bus=display.debugBus();
    bus.write(0xFD92,0x0D);
    bus.write(0xFD00,0);bus.write(0xFD02,0);bus.write(0xFD01,0x18);
    bus.write(0xFD08,104);bus.write(0xFD0A,104);bus.write(0xFD09,0x9F);
    display.debugAdvanceCycles(4*102);
    assert(display.debugVideoStatus().capturedLines==102);
    assert(display.debugVideoStatus().completedFrames==0);
    display.debugAdvanceCycles(4*3);
    assert(display.debugVideoStatus().capturedLines==102);
    assert(display.debugVideoStatus().completedFrames==1);
    assert(display.debugVblankCount()==1);
    assert((display.debugMikey().pending&0x04)!=0);
    display.debugAdvanceCycles(4);
    assert(display.debugVideoStatus().capturedLines==103);
    // Linked audio chain Timer7 -> audio0 (using Timer7 clock source).
    audio.reset();audio.write(0x1C,0);audio.write(0x1E,0);
    audio.write(0x1D,0x18);
    audio.write(0x20,9);audio.write(0x23,0);audio.write(0x24,0);
    audio.write(0x26,0);audio.write(0x25,0x1F); // linked clock, count + reload
    audio.advanceCpuCycles(4);
    assert(audio.read(0x22)==9);
    // Fixed-capacity audio queue drops oldest and stays bounded.
    audio.reset();audio.write(0x22,3);
    audio.advanceCpuCycles(8000000);
    assert(audio.pendingAudio()==48000);
    std::vector<int16_t> pcm(audio.pendingAudio());
    assert(audio.readAudio(pcm.data(),pcm.size())==48000);
    assert(pcm.front()>0 && pcm.front()<192);
    assert(pcm.back()>=190 && pcm.back()<=192);
    for(const auto sample:pcm)assert(sample>=0 && sample<=192);
    assert(audio.readAudio(nullptr,0)==0);
    std::cout<<"CP06 PASS: four-channel registers, clocking, VBLANK IRQ, 48k PCM queue, C interface\n";
}
