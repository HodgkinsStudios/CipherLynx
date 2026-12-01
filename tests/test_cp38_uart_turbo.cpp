#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
    for(bool ii:{false,true}){
        Mikey m;m.stereoHardware=ii;m.reset();m.write(0x8c,0x51);m.write(0x8d,0x42);
        m.advanceMasterTicks(160);assert(m.uartBitClocks==0 && m.uartHoldingFull);
        m.write(0x9c,0x10);m.advanceMasterTicks(15);assert(m.uartBitClocks==0);
        m.advanceMasterTicks(1);assert(m.uartBitClocks==1 && !m.uartHoldingFull);
        m.advanceMasterTicks(11*16);assert(m.uartBitClocks==12 && m.read(0x8c)&0x40);
        assert(m.read(0x8d)==0x42);m.advanceMasterTicks(16);assert(m.uartTransmittedBytes==1);
        m.write(0x10,0);m.write(0x11,0x18);auto clocks=m.uartBitClocks;
        m.advanceMasterTicks(128);assert(m.uartBitClocks==clocks+8);
        m.write(0x9c,0);clocks=m.uartBitClocks;m.advanceMasterTicks(127);assert(m.uartBitClocks==clocks);
        m.advanceMasterTicks(1);assert(m.uartBitClocks==clocks+1);
    }
}
