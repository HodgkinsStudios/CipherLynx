#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace cipherlynx;

// Independent scalar reference: compute XOR directly over each selected
// hardware feedback tap and shift *toward* bit 11. No reuse of emulator parity.
static uint16_t referenceStep(uint16_t state,uint8_t fb,uint8_t ctl){
    unsigned x=1;
    const unsigned positions[8]={0,1,2,3,4,5,10,11};
    for(unsigned bit=0;bit<8;++bit){
        if((fb>>bit)&1)x^=(state>>positions[bit])&1u;
    }
    if(ctl&0x80)x^=(state>>7)&1u;
    return static_cast<uint16_t>(((state*2u)&0x0ffeu)|x);
}
int main(){
    const uint8_t feedbacks[]={0,1,0x3f,0x40,0x80,0xc3,0xff};
    const uint16_t seeds[]={0,1,0x805,0xfff,0x07c};
    for(unsigned ch=0;ch<4;++ch){
        const unsigned base=0x20+ch*8;
        for(const uint8_t fb:feedbacks){
            for(const auto seed:seeds){
                Mikey m;m.reset();
                const uint8_t ctl=static_cast<uint8_t>(0x98|(fb&0x20?0x80:0));
                m.write(base+0,9);m.write(base+1,fb);
                m.write(base+3,static_cast<uint8_t>(seed));
                m.write(base+7,static_cast<uint8_t>((seed>>8)<<4));
                m.write(base+4,0);m.write(base+6,0);
                m.write(base+5,ctl);
                uint16_t ref=seed;
                for(int n=0;n<36;++n){
                    ref=referenceStep(ref,fb,ctl);
                    m.advanceCpuCycles(4);
                    const uint16_t got=static_cast<uint16_t>(m.read(base+3)|((m.read(base+7)&0xF0u)<<4));
                    assert(got==ref);
                    const auto signedOutput=(ref&1u)?9:-9;
                    assert(m.read(base+2)==static_cast<uint8_t>(signedOutput));
                    assert(m.audioShiftClocks[ch]==static_cast<uint64_t>(n+1));
                }
            }
        }
    }
    // Explicit regression for CP11's reversed shifter direction: seed 0
    // produces 0x001, 0x002, 0x005 under feedback tap 0.
    Mikey m;m.reset();m.write(0x20,9);m.write(0x21,1);
    m.write(0x24,0);m.write(0x26,0);m.write(0x25,0x18);
    m.advanceCpuCycles(4);assert(m.read(0x23)==1 && m.read(0x22)==9);
    m.advanceCpuCycles(4);assert(m.read(0x23)==2 && m.read(0x22)==static_cast<uint8_t>(-9));
    m.advanceCpuCycles(4);assert(m.read(0x23)==5 && m.read(0x22)==9);
    std::cout<<"CP12 independent 12-bit polynomial/taps/normal DAC reference PASS\n";
}
