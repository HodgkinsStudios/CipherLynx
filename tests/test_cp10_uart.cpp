#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
 Mikey m;m.reset();assert(m.read(0x8c)==0xa0);
 m.write(0x8c,0x81);assert(m.pending&0x10);m.write(0x80,0x10);assert(!(m.pending&0x10));m.advanceMasterTicks(1);assert(m.pending&0x10);
 m.write(0x8d,0xa5);assert(!(m.pending&0x10));
 m.write(0x10,0);m.write(0x12,0);m.write(0x11,0x18);
 m.advanceMasterTicks(126);assert(!m.uartTransmitActive);m.advanceMasterTicks(1);assert(m.uartTransmitActive && m.uartBitsRemaining==11 && (m.pending&0x10));
 m.write(0x8d,0x5a);m.advanceMasterTicks(11*128);assert(m.uartTransmitActive && m.uartHoldingFull && (m.read(0x8c)&0x40));assert(m.read(0x8d)==0xa5);
 m.advanceMasterTicks(128);assert(!m.uartHoldingFull && m.uartTransmittedBytes==1);
 m.advanceMasterTicks(10*128);assert(m.read(0x8c)&0x40);assert(m.read(0x8d)==0x5a);
 m.advanceMasterTicks(128);assert(m.uartTransmittedBytes==2 && (m.read(0x8c)&0xe0)==0xa0);
 m.reset();m.write(0x10,0);m.write(0x12,0);m.write(0x11,0x98);m.advanceCpuCycles(100);assert(!(m.pending&0x10));
}
