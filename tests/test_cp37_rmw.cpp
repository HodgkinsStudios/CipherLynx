#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
    // The CMOS RMW data sequence is read, read, write, preserving the
    // first operand. Every access to RCART advances the shared counter.
    const uint8_t ops[]={0xee,0xce,0x0e,0x4e,0x2e,0x6e,0x0c,0x1c};
    for(auto op:ops){Machine m;auto& b=m.debugBus();
        b.pokeRam(0,op);b.pokeRam(1,0xb2);b.pokeRam(2,0xfc);
        assert(m.debugPort().strobes()==0);assert(m.debugStep()==6);
        assert(m.debugPort().strobes()==3);assert(m.cpu().lastMasterTicks==36);
    }
    Machine m;auto& b=m.debugBus();
    b.write(0xfff9,1);b.pokeRam(0,0xee);b.pokeRam(1,0xb2);b.pokeRam(2,0xfc);b.pokeRam(0xfcb2,0x7f);
    assert(m.debugStep()==6);assert(b.peekRam(0xfcb2)==0x80);assert(m.debugPort().strobes()==0);assert(m.cpu().lastMasterTicks==28);
}
