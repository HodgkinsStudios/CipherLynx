#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <cstdio>
using namespace cipherlynx;
static uint8_t bcd(int number){return uint8_t((number/10)*16+number%10);}
int main(){
    MemoryBus bus;bus.reset();
    Cpu65SC02 cpu;
    for(int sub=0;sub<2;++sub)for(int carry=0;carry<2;++carry)
    for(int left=0;left<100;++left)for(int right=0;right<100;++right){
        const int computed=sub?left-right-(carry?0:1):left+right+carry;
        const bool expectedCarry=sub?computed>=0:computed>=100;
        const int normalized=(computed%100+100)%100;
        const uint8_t expected=bcd(normalized);
        cpu.pc=0x0200;cpu.a=bcd(left);
        cpu.p=static_cast<uint8_t>(0x20|0x08|(carry?0x01:0));
        bus.pokeRam(0x0200,sub?0xE9:0x69);
        bus.pokeRam(0x0201,bcd(right));
        const auto cycles=cpu.step(bus);
        if(cpu.a!=expected || ((cpu.p&1)!=0)!=expectedCarry || ((cpu.p&2)!=0)!=(expected==0) || ((cpu.p&0x80)!=0)!=((expected&0x80)!=0) || cycles!=3) {
            std::fprintf(stderr,"decimal mismatch sub=%d c=%d left=%d right=%d -> a=%02x p=%02x cycles=%u expected=%02x carry=%d\n",
                sub,carry,left,right,cpu.a,cpu.p,cycles,expected,expectedCarry);
            return 1;
        }
    }
    std::puts("CP03 PASS: 40,000 valid-BCD ADC/SBC combinations with carry, flags and CMOS decimal cycle");
    return 0;
}
