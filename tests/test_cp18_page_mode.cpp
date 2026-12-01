#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    Machine m;auto& b=m.debugBus();
    // First fetch normal; next 15 eligible one-byte NOPs; 16-byte boundary normal.
    for(unsigned i=0;i<32;++i)b.pokeRam(i,0x03);
    assert(m.debugStep()==1 && m.debugMasterTicks()==5);
    for(int i=0;i<15;++i)assert(m.debugStep()==1 && m.cpu().lastMasterTicks==4);
    assert(m.debugStep()==1 && m.cpu().lastMasterTicks==5 && m.debugMasterTicks()==70);
    b.write(0xFFF9,0x80);assert(m.debugStep()==1 && m.cpu().lastMasterTicks==5);
    m.reset();b.pokeRam(0,0xA2);b.pokeRam(1,0x42);b.pokeRam(2,0xA2);b.pokeRam(3,0x19);
    b.pokeRam(4,0xAD);b.pokeRam(5,0x22);b.pokeRam(6,0x20);b.pokeRam(0x2022,0xA6);
    b.pokeRam(7,0xAD);b.pokeRam(8,0x22);b.pokeRam(9,0x20);
    assert(m.debugStep()==2 && m.cpu().lastMasterTicks==9 && m.cpu().x==0x42);
    assert(m.debugStep()==2 && m.cpu().lastMasterTicks==8 && m.cpu().x==0x19);
    assert(m.debugStep()==4 && m.cpu().lastMasterTicks==17 && m.cpu().a==0xA6);
    assert(m.debugStep()==4 && m.cpu().lastMasterTicks==18);
    assert(m.debugMasterTicks()==52 && m.cpu().masterTicks==52);
    // Distinguish written timing bit from Lynx II inverted readback.
    m.setLynxII(true);b.write(0xFFF9,3);assert(b.read(0xFFF9)==0xF3 && b.mapctl()==3);
    b.write(0xFFF9,0x83);assert(b.read(0xFFF9)==0x73 && b.mapctl()==0x83);
    m.reset();assert(b.read(0xFFF9)==0xF0);
    m.setLynxII(false);assert(b.read(0xFFF9)==0);
    // Decode all 256 opcodes without fallback. WAI and STP decode as reserved NOPs in hardware mode.
    for(unsigned op=0;op<256;++op){m.reset();b.pokeRam(0,op);assert(m.debugStep()>0 && m.cpu().fallbackOpcodes==0);}
    std::cout<<"CP18 page-mode timing / master clock / MAPCTL revisions / opcode coverage PASS\n";
}
