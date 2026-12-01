#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    // Independent register-level vectors derived from observed hardware results
    // in drhelius/lynx-tests audio/main.c and its documented configurations.
    Mikey m;m.reset();m.write(0x26,0x40);m.write(0x27,0x0a);
    assert(m.read(0x27)==8 && m.read(0x26)==0x3f);
    m.write(0x27,0);assert(m.read(0x27)==0);
    m.reset();m.write(0x20,0x7f);m.write(0x23,1);m.write(0x27,0x10);
    m.write(0x24,0xf0);m.write(0x26,0xf0);m.write(0x25,0x0e);
    m.advanceMasterTicks(241ull*1024);assert((m.read(0x27)&8)==8 && m.read(0x26)==0 && m.read(0x22)==0x7f);
    m.reset();m.write(0x20,0xff);m.write(0x23,1);m.write(0x27,0x10);
    m.write(0x24,0xf0);m.write(0x26,0xf0);m.write(0x25,0x3e);
    for(unsigned i=1;i<=3;++i){m.advanceMasterTicks(241ull*1024);assert(m.read(0x22)==256-i);m.write(0x25,0x7e);assert(!(m.read(0x27)&8));m.write(0x25,0x3e);}
    assert(m.read(0x23)==0x0f && (m.read(0x27)&0xf0)==0x80);
    // Nontrivial 48-expiration vector with measured final shifter and DAC.
    m.reset();m.write(0x20,0x7f);m.write(0x21,0x95);m.write(0x23,0xb3);m.write(0x27,0xa0);
    m.write(0x24,4);m.write(0x26,4);m.write(0x25,0x1e);m.advanceMasterTicks(48ull*5*1024);
    assert(m.read(0x23)==0xed && (m.read(0x27)&0xf0)==0x10 && m.read(0x22)==0x7f);
    m.reset();m.write(0x20,31);m.write(0x25,0x38);m.advanceMasterTicks(16*20);assert(m.read(0x22)==0x7f);
    m.write(0x21,1);for(int i=0;i<20;++i){m.write(0x23,1);m.advanceMasterTicks(16);}assert(m.read(0x22)==0x80);
    m.write(0x21,0);m.advanceMasterTicks(16);assert(m.read(0x22)==0x9f); // recover from negative rail
    // Dense 4096-expiration reference vector including feedback tap seven.
    m.reset();m.write(0x20,0x3f);m.write(0x21,0x95);m.write(0x23,0x3a);m.write(0x27,0xd0);m.write(0x25,0x9e);
    m.advanceMasterTicks(4096ull*1024);assert(m.read(0x23)==0xeb && (m.read(0x27)&0xf0)==0x40 && m.read(0x22)==0x3f && m.read(0x26)==0);
    // RESET_DONE held through multiple expirations keeps DONE low, but does
    // not stop the waveform generation; software borrows work when stopped.
    m.reset();m.write(0x25,0x58);m.advanceMasterTicks(64);assert(!(m.read(0x27)&8) && m.audioShiftClocks[0]==4);
    m.write(0x25,0);m.write(0x26,1);m.write(0x27,0x02);assert(m.read(0x26)==0);m.write(0x27,2);assert(m.audioShiftClocks[0]==5 && (m.read(0x27)&8));
    std::cout<<"CP28 audio register vectors, 48/4096 LFSR clocks, signed saturation, software borrow and reset level PASS\n";
}
