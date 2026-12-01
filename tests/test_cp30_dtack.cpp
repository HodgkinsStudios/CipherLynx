#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
 Machine m;auto& b=m.debugBus();
 // LDA JOYSTICK: three instruction stream fetches then a Suzy read.
 b.pokeRam(0,0xad);b.pokeRam(1,0xb0);b.pokeRam(2,0xfc);
 m.input().set(Button::A,true);
 assert(m.debugStep()==4 && m.cpu().a==1 && m.cpu().lastMasterTicks==22);
 // Blind writes still use ordinary five-tick access.
 b.pokeRam(3,0x8d);b.pokeRam(4,0x00);b.pokeRam(5,0xfc);
 assert(m.debugStep()==4 && m.cpu().lastMasterTicks==18);
 // Disable Suzy overlay: the same address is ordinary DRAM.
 b.write(0xfff9,1);b.pokeRam(0xfcb0,0x72);
 b.pokeRam(6,0xad);b.pokeRam(7,0xb0);b.pokeRam(8,0xfc);
 assert(m.debugStep()==4 && m.cpu().a==0x72 && m.cpu().lastMasterTicks==18);
 assert(m.debugMasterTicks()==58);
}
