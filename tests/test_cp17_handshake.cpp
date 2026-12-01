#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    Machine m; auto& b=m.debugBus();
    // No BIOS necessary for a synthetic RAM program; reset vector is zero.
    b.pokeRam(0,0xEA); b.pokeRam(1,0xEA);
    b.write(0xFD90,0); b.write(0xFD91,0);
    assert(m.debugStep()==2 && m.cpu().pc==1); // idle sleep erratum
    m.reset();
    b.write(0xFC90,1); b.write(0xFC91,1);
    b.write(0xFD91,0); m.debugAdvanceCycles(1);
    assert(!m.debugDmaStatus().active && m.debugMikey().suzyDonePending);
    b.write(0xFD90,0xA5); b.write(0xFD91,0);
    m.debugAdvanceCycles(1); assert(m.debugDmaStatus().active);
    // IRQ masked at CPU still releases bus, without recording a completion.
    b.write(0xFD81,0x40); m.debugAdvanceCycles(1);
    assert(!m.debugDmaStatus().cpuSleeping && m.debugDmaStatus().active);
    assert(!m.debugMikey().suzyDonePending);
    const auto left=m.debugDmaStatus().remaining;
    b.write(0xFD91,0); m.debugAdvanceCycles(100);
    assert(m.debugDmaStatus().remaining==left);
    b.write(0xFD80,0x40); b.write(0xFD91,0); m.debugAdvanceCycles(100);
    assert(m.debugDmaStatus().completed==1 && m.debugMikey().suzyDonePending);
    b.write(0xFC91,1);
    for(int i=0;i<3;++i){b.write(0xFD91,0);m.debugAdvanceCycles(100);assert(!m.debugDmaStatus().active);}
    b.write(0xFD90,1); b.write(0xFC90,0); b.write(0xFD91,0);m.debugAdvanceCycles(1);
    assert(!m.debugDmaStatus().cpuSleeping && m.debugDmaStatus().armed);
    b.write(0xFC90,1);b.write(0xFD91,0);m.debugAdvanceCycles(100);
    assert(m.debugDmaStatus().completed==2);
    b.write(0xFFF8,0xA6);assert(b.read(0xFFF8)==0xA6);
    std::cout<<"CP17 SDONEACK, IRQ resleep, idle sleep, BUSEN and FFF8 PASS\n";
}
