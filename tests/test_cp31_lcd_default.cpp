#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
 Machine m; auto& b=m.debugBus();
 b.write(0xfd92,0x0d); b.write(0xfd95,0x20); b.write(0xfd08,104);
 b.write(0xfd0a,102); b.write(0xfd09,0x1f); b.write(0xfd00,158);b.write(0xfd02,0);b.write(0xfd01,0x18);
 m.debugAdvanceMasterTicks(16); b.pokeRam(0,0xea);
 auto before=m.debugMasterTicks(); assert(m.debugStep()==2);
 assert(m.debugMasterTicks()-before==10 && m.debugLcdCpuWaitTicks()==0);
 m.debugAdvanceMasterTicks(4000);assert(m.debugVideoStatus().capturedLines>0);
}
