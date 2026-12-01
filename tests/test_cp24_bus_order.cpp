#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <vector>
using namespace cipherlynx;
int main(){
 Machine m;auto& b=m.debugBus();
 // LDA timer count reaches the shared divider edge during its data cycle.
 b.pokeRam(0,0xad);b.pokeRam(1,0x1a);b.pokeRam(2,0xfd);
 b.write(0xfd1a,5);b.write(0xfd19,0x08);
 assert(m.debugStep()==4 && m.cpu().a==4 && m.debugMasterTicks()==18);
 // Enabling a timer at the final write cycle cannot retroactively count
 // the timer edges that elapsed during that instruction's opcode fetches.
 m.reset();b.pokeRam(0,0xa9);b.pokeRam(1,8);b.pokeRam(2,0x8d);b.pokeRam(3,0x19);b.pokeRam(4,0xfd);b.write(0xfd1a,5);
 m.debugStep();m.debugStep();assert(b.read(0xfd1a)==5 && m.debugMasterTicks()==26);
 m.debugAdvanceMasterTicks(6);assert(b.read(0xfd1a)==4);
 // Ordered callback for all instructions: no hidden elapsed-time loss.
 MemoryBus bus;bus.reset();Cpu65SC02 c;
 for(unsigned op=0;op<256;op++){
   bus.reset();c.reset(bus);bus.pokeRam(0,op);unsigned count=0,sum=0;
   struct T{unsigned* c,*s;} t{&count,&sum};
   const unsigned cycles=c.step(bus,[](void* ptr,unsigned n){auto&t=*static_cast<T*>(ptr);++*t.c;*t.s+=n;},&t);
   assert(cycles==count && sum==c.lastMasterTicks);
 }
}
