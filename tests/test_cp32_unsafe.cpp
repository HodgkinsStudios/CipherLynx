#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
    Machine m; auto& b=m.debugBus();
    b.write(0xfc08,0x12); assert(!(b.read(0xfc92)&4));
    b.write(0xfc91,1); assert(!(b.read(0xfc92)&4));
    (void)b.read(0xfc08); assert(b.read(0xfc92)&4);
    b.write(0xfc92,4); assert(!(b.read(0xfc92)&4));
    b.write(0xfc83,0); assert(b.read(0xfc92)&4);
    b.write(0xfc91,0); assert(b.read(0xfc92)&4);
    b.write(0xfc92,4); assert(!(b.read(0xfc92)&4));
    b.write(0xfc52,2); b.write(0xfc54,3); b.write(0xfc55,0);
    assert(b.read(0xfc92)&0x80); (void)b.read(0xfc88); assert(!(b.read(0xfc92)&4));
    b.write(0xfff9,1); b.write(0xfc08,0x77); assert(b.read(0xfc08)==0x77);
    b.write(0xfff9,0); assert(!(b.read(0xfc92)&4));
    (void)b.read(0xfc08); assert(b.read(0xfc92)&4);
    m.debugAdvanceMasterTicks(44); assert(!(b.read(0xfc92)&0x80));
    b.write(0xfc92,4); assert(!(b.read(0xfc92)&4));
    m.reset();assert(!(b.read(0xfc92)&4));
}
