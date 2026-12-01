#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
 Machine m;auto& b=m.debugBus();
 b.write(0xfff9,8);b.pokeRam(0xfffe,0);b.pokeRam(0xffff,3);b.pokeRam(0x300,0xea);
 b.pokeRam(0,0x58);b.pokeRam(1,0xe8);b.pokeRam(2,0xea);b.write(0xfd81,0x40);
 assert(m.debugStep()==2);assert(m.debugStep()==2 && m.cpu().x==1 && m.cpu().sp==0xfd);
 assert(m.debugStep()==9 && m.cpu().pc==0x301 && b.peekRam(0x1fc)==2);
 m.reset();b.write(0xfff9,8);b.pokeRam(0xfffe,0);b.pokeRam(0xffff,3);b.pokeRam(0x300,0xea);
 b.pokeRam(0,0x58);unsigned pos=1;for(unsigned i=0;i<16;i++){b.pokeRam(pos++,i*16+3);b.pokeRam(pos++,i*16+11);}b.pokeRam(pos,0xe8);b.write(0xfd81,0x40);
 m.debugStep();for(unsigned i=1;i<pos;++i)assert(m.debugStep()==1 && m.cpu().sp==0xfd && !m.cpu().waiting && !m.cpu().stopped);
 assert(m.debugStep()==2 && m.cpu().x==1);assert(m.debugStep()==9 && b.peekRam(0x1fc)==pos+1);
 for(bool model:{false,true}){
  m.reset();m.setLynxII(model);b.pokeRam(0x40,0xff);b.pokeRam(0,0x07);b.pokeRam(1,0x40);
  assert(m.debugStep()==(model?5:1));assert(b.peekRam(0x40)==(model?0xfe:0xff));assert(m.cpu().pc==(model?2:1));
  m.reset();b.pokeRam(0,0x0f);b.pokeRam(1,0x40);b.pokeRam(2,0x05);b.pokeRam(0x40,0);
  assert(m.debugStep()==(model?6:1));assert(m.cpu().pc==(model?8:1));
 }
}
