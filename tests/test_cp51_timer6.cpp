#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    Mikey m; m.reset();
    // Selector 7 on isolated Timer 6 follows the direct 128us divider.
    // The other timers continue to use their ordinary source/link chains.
    m.advanceMasterTicks(1500);
    m.write(0x18,1); m.write(0x1a,1); m.write(0x19,0x9f);
    m.write(0x0e,2); m.write(0x0d,0x1f); // linked Timer 3, no predecessor clock
    m.write(0x16,0); m.write(0x15,0x9e); // Timer 5 direct 64us
    m.advanceMasterTicks(547);
    assert(m.read(0x1a)==1 && m.timerUnderflows[6]==0);
    m.advanceMasterTicks(1);
    assert(m.read(0x1a)==0 && m.timerUnderflows[6]==0);
    assert(m.read(0x0e)==2 && m.timerUnderflows[5]==1);
    m.advanceMasterTicks(2047);
    assert(m.read(0x1a)==0 && !(m.pending&0x40));
    m.advanceMasterTicks(1);
    assert(m.read(0x1a)==1 && m.timerUnderflows[6]==1 && (m.pending&0x40));
    m.write(0x80,0x40); m.advanceMasterTicks(4096);
    assert(m.timerUnderflows[6]==2 && (m.pending&0x40));
    // One-shot stops at DONE, and acknowledgement does not clear DONE.
    m.reset();m.write(0x19,0x8f);m.advanceMasterTicks(2048);
    assert(m.timerUnderflows[6]==1 && (m.pending&0x40) && (m.read(0x1b)&8));
    m.write(0x80,0x40);m.advanceMasterTicks(8192);
    assert(m.timerUnderflows[6]==1 && !(m.pending&0x40));
    m.write(0x1b,0);m.advanceMasterTicks(2048);
    assert(m.timerUnderflows[6]==2 && (m.pending&0x40));
    // Match the timeout sequence used by software (90 -> underflow).
    m.reset();m.write(0x1a,90);m.write(0x19,0x9f);
    m.advanceMasterTicks(91*2048-1);assert(!(m.pending&0x40));
    m.advanceMasterTicks(1);assert(m.pending&0x40);
    std::cout<<"CP51 Timer 6 selector 7 direct clock, shared phase, reload and IRQ PASS\n";
}
