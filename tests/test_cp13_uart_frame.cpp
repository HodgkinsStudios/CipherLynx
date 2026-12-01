#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
static void frame(unsigned ctl,unsigned byte,unsigned expected){
 Mikey m;m.reset();m.write(0x8c,0x80|ctl);m.write(0x8d,byte);
 m.write(0x10,0);m.write(0x12,0);m.write(0x11,0x18);
 m.advanceMasterTicks(128);assert(m.uartLineHigh && m.uartBitsRemaining==11);
 for(unsigned i=0;i<11;i++){
   m.advanceMasterTicks(127);assert(m.uartBitClocks==i+1);m.advanceMasterTicks(1);assert(m.uartBitClocks==i+2);
   bool high=i==0?false:i<=8?bool((byte>>(i-1))&1):i==9?bool(expected):true;
   assert(m.uartLineHigh==high);
 }
 assert((m.read(0x8c)&0xe0)==0xc0);assert((m.read(0x8c)&1)==expected);assert(m.read(0x8d)==byte);
 m.advanceMasterTicks(128);assert(m.uartTransmittedBytes==1 && !m.uartTransmitActive && (m.read(0x8c)&0xe0)==0xa0);
}
int main(){frame(0x11,0xa5,0);frame(0x10,0xa5,1);frame(1,0xa5,1);frame(0,0xa5,0);frame(0x11,1,1);frame(0x10,1,0);}
