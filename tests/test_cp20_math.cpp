#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
static void w(Suzy&s,unsigned a,unsigned v){s.write(a,v);s.write(a+1,v>>8);}
static unsigned d(Suzy&s,unsigned a){unsigned v=0;for(unsigned i=0;i<4;++i)v|=unsigned(s.read(a+i))<<(8*i);return v;}
int main(){
 Suzy s;s.reset();
 for(unsigned i=0;i<0x30;i++){s.write(i,i^0x5a);assert(s.read(i+0x40)==(i^0x5a));}
 s.write(0x48,0xA5);assert(s.read(8)==0xA5);
 s.write(0x92,0x80);w(s,0x52,0xfffe);assert(s.read(0x52)==2 && s.read(0x53)==0);
 w(s,0x54,3);s.advanceMasterTicks(53);assert(s.read(0x92)&0x80);s.advanceMasterTicks(1);assert(d(s,0x60)==0xfffffffa);
 w(s,0x52,0x8000);w(s,0x54,2);s.advanceMasterTicks(54);assert(d(s,0x60)==65536);
 w(s,0x52,0);w(s,0x54,1);s.advanceMasterTicks(54);s.write(0x52,4);w(s,0x54,2);s.advanceMasterTicks(54);assert(d(s,0x60)==0xfffffff8);
 s.write(0x92,0x40);w(s,0x6c,0xffff);w(s,0x6e,0xffff);w(s,0x52,2);w(s,0x54,3);s.advanceMasterTicks(44);assert(s.read(0x92)&0x80);s.advanceMasterTicks(10);assert(d(s,0x6c)==5 && (s.read(0x92)&0x40));s.write(0x6c,0);assert(!(s.read(0x92)&0x40));
 s.write(0x92,0);w(s,0x56,0);w(s,0x60,17);w(s,0x62,0);s.advanceMasterTicks(399);assert(s.read(0x92)&0x80);s.advanceMasterTicks(1);assert(d(s,0x52)==0xffffffff && (s.read(0x92)&0x40));
}
