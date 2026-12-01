#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <vector>
using namespace cipherlynx;

static void start(Mikey& m){
    m.reset();
    m.write(0x20,11);m.write(0x21,1);m.write(0x23,1);
    m.write(0x24,0);m.write(0x26,0);m.write(0x25,0x18);
}
int main(){
    Mikey shot;shot.reset();
    shot.write(0x20,8);shot.write(0x21,1);shot.write(0x23,1);
    shot.write(0x24,0);shot.write(0x26,0);shot.write(0x25,0x08); // one-shot
    shot.advanceCpuCycles(4);
    const uint8_t shift=shot.read(0x23), high=shot.read(0x27), dac=shot.read(0x22);
    assert(high&8);
    shot.advanceCpuCycles(400);
    // CP12 models transient clock/borrow bits (MISC bits 2..0), which
    // settle after the oscillator stops; the shifter MSBs and DONE persist.
    assert(shot.read(0x23)==shift && (shot.read(0x27)&0xF8)==(high&0xF8) && shot.read(0x22)==dac);
    shot.write(0x25,0x48); // hold RESETDONE
    assert(!(shot.read(0x27)&8));
    shot.advanceCpuCycles(4);
    assert(!(shot.read(0x27)&8)); // held reset suppresses latch
    shot.write(0x25,0x08); // release reset
    shot.advanceCpuCycles(4);
    assert(shot.read(0x27)&8);

    // Grouping a clock advance may never alter synthesized sample content.
    // CP10 clocked a 1ms oscillator then emitted 48 copies of *final* DAC.
    Mikey bulk, stepped; start(bulk);start(stepped);
    bulk.advanceCpuCycles(4000);
    for(unsigned c=0;c<4000;++c)stepped.advanceCpuCycles(1);
    assert(bulk.pendingAudio()==48 && stepped.pendingAudio()==48);
    std::array<int16_t,48> a{},b{};
    assert(bulk.readAudio(a.data(),a.size())==a.size());
    assert(stepped.readAudio(b.data(),b.size())==b.size());
    assert(a==b);
    assert(bulk.read(0x23)==stepped.read(0x23));
    assert(bulk.read(0x22)==stepped.read(0x22));
    // The waveform must not have collapsed to the final DAC throughout.
    bool variation=false;
    for(std::size_t i=1;i<a.size();++i)variation |= (a[i]!=a[0]);
    assert(variation);

    // Audio prescalers survive nonclocking changes to AUDCTL, but change of
    // source or count-enable restarts the relevant phase.
    Mikey phase;phase.reset();
    phase.write(0x20,5);phase.write(0x21,1);phase.write(0x23,1);
    phase.write(0x24,0);phase.write(0x26,0);phase.write(0x25,0x19); // 2us -> 8 cycles
    phase.advanceCpuCycles(6);
    phase.write(0x25,0x39); // integrate bit only
    phase.advanceCpuCycles(2);
    assert(phase.read(0x27)&8);

    // Four independent channels continue contributing their signed DACs.
    Mikey direct;direct.reset();
    direct.write(0x22,5);direct.write(0x2A,0xF9);direct.write(0x32,11);direct.write(0x3A,0xFE);
    direct.advanceCpuCycles(84);
    int16_t sample=0;
    assert(direct.readAudio(&sample,1)==1 && sample>0 && sample<7*64);
    direct.advanceCpuCycles(84*12); // converge on DC through analog RC
    std::array<int16_t,12> tail{};
    assert(direct.readAudio(tail.data(),tail.size())==tail.size());
    assert(tail.back()>sample && tail.back()<=7*64);
    direct.write(0x22,0);direct.write(0x2A,0);direct.write(0x32,0);direct.write(0x3A,0);
    direct.advanceCpuCycles(84);
    assert(direct.readAudio(&sample,1)==1 && sample>0 && sample<tail.back());
    std::cout<<"CP11 Mikey 4ch LFSR one-shot/split-clock PCM chronology PASS\n";
}
