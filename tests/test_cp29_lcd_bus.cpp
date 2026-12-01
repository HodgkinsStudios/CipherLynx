#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
static void start(Machine& m){auto& b=m.debugBus();b.write(0xfd92,0x0d);b.write(0xfd95,0x20);
    b.write(0xfd08,104);b.write(0xfd0a,102);b.write(0xfd09,0x1f);
    b.write(0xfd00,158);b.write(0xfd02,0);b.write(0xfd01,0x18);
    m.debugAdvanceMasterTicks(16); // first visible line's initial fetch
}
int main(){
    Machine m;auto& b=m.debugBus();m.debugEnableLcdBusContention(true);start(m);b.pokeRam(0,0xea);b.pokeRam(1,0xea);
    auto before=m.debugMasterTicks();assert(m.debugStep()==2);
    assert(m.debugMasterTicks()-before==38 && m.debugLcdCpuWaitTicks()==28);
    assert(m.cpu().ticks==2 && m.cpu().pc==1);
    // Mid-instruction fetch stalls CPU while master clock advances normally.
    m.debugAdvanceMasterTicks(16+624+8-m.debugMasterTicks());
    before=m.debugMasterTicks();assert(m.debugStep()==2);
    assert(m.debugMasterTicks()-before==38 && m.debugLcdCpuWaitTicks()==56);
    // Independent timer advances during both LCD ownership intervals.
    assert(m.debugMikey().prescalerPhase==(m.debugMasterTicks()&2047));
    m.reset();start(m);b.write(0xfc90,1);b.write(0xfc91,1);b.write(0xfd90,0);b.write(0xfd91,0);
    m.debugAdvanceMasterTicks(28);assert(m.debugDmaStatus().remaining==24 && m.debugLcdSpriteWaitTicks()==28);
    m.debugAdvanceMasterTicks(4);assert(m.debugDmaStatus().remaining==23);
    // LCD off / compressed diagnostic timings must not add phantom stalls.
    m.reset();b.pokeRam(0,0xea);assert(m.debugStep()==2 && m.debugMasterTicks()==10 && m.debugLcdCpuWaitTicks()==0);
    std::cout<<"CP29 LCD RAM arbitration delays CPU and Suzy while timers continue PASS\n";
}
