// Documented unsafe math ports and measured overflow-clear carry preservation.
#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
static void word(MemoryBus& b,unsigned address,unsigned v){b.write(address,v);b.write(address+1,v>>8);}
int main(){
    Machine m;auto& b=m.debugBus();
    for(unsigned r:{0x52,0x53,0x54,0x55,0x56,0x57,0x60,0x61,0x62,0x63,0x6c,0x6d,0x6e,0x6f}){
        b.write(0xfc91,1);b.write(0xfc92,4);(void)b.read(0xfc00+r);assert(b.read(0xfc92)&4);
        b.write(0xfc92,4);assert(!(b.read(0xfc92)&4));b.write(0xfc91,0);
    }
    b.write(0xfc92,0x44);word(b,0xfc6e,0xffff);word(b,0xfc6c,0xfff0);word(b,0xfc52,0x10);word(b,0xfc54,0x10);
    m.debugAdvanceMasterTicks(54);assert((b.read(0xfc92)&0x60)==0x60);assert(b.read(0xfc6c)==0xf0);
    b.write(0xfc6c,0);assert((b.read(0xfc92)&0x60)==0x20);
    // Do not model undefined corruption of operands or unreliable post-math
    // unsafe flags. The original suite's other status expectations remain open.
    b.write(0xfc92,4);word(b,0xfc52,2);word(b,0xfc54,3);(void)b.read(0xfc60);assert(b.read(0xfc92)&4);
    m.debugAdvanceMasterTicks(44);b.write(0xfc92,4);assert(!(b.read(0xfc92)&4));
}
