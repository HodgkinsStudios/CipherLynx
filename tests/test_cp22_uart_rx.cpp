#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
 Mikey m;m.reset();m.write(0x8c,0x51);m.write(0x10,0);m.write(0x11,0x18);m.write(0x8d,0x33);
 m.advanceMasterTicks(128);m.write(0x8d,0x55);m.write(0x8d,0x77);m.advanceMasterTicks(23*128);
 assert((m.read(0x8c)&0x48)==0x48 && (m.pending&0x10));assert(m.read(0x8d)==0x77);assert(!(m.read(0x8c)&0x40) && !(m.pending&0x10));
 m.write(0x8c,0x59);assert(!(m.read(0x8c)&0x1c));
 m.write(0x8c,0x53);m.write(0x8d,0x42);m.advanceMasterTicks(24*128);assert(m.read(0x8c)&2);assert(m.read(0x8c)&4);assert(m.uartHoldingFull);
 m.write(0x8c,0x59);m.advanceMasterTicks(13*128);assert(!(m.read(0x8c)&2));assert(m.read(0x8d)==0x42);
 // Another open-collector driver can introduce a framing or parity error.
 m.reset();m.write(0x8c,0x51);m.write(0x10,0);m.write(0x11,0x18);
 auto bit=[&](bool high){m.uartExternalLineHigh=high;m.advanceMasterTicks(128);};
 bit(false);for(unsigned i=0;i<8;i++)bit(i==0);bit(false);bit(true);
 assert((m.read(0x8c)&0x50)==0x50);assert(m.read(0x8d)==1);m.write(0x8c,0x59);assert(!(m.read(0x8c)&0x10));
}
