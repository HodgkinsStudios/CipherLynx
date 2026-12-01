#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    Machine m;auto& b=m.debugBus();
    b.write(0xfd92,0x0d);b.write(0xfd95,0x20);
    b.write(0xfda1,15);b.write(0xfdb2,15);b.write(0xfdb3,0xf0);
    for(unsigned i=0;i<160;++i)b.pokeRam(0x2000+i,0x11);
    b.write(0xfd08,104);b.write(0xfd0a,103);b.write(0xfd09,0x1f);
    b.write(0xfd00,158);b.write(0xfd02,0);b.write(0xfd01,0x18);
    m.debugAdvanceMasterTicks(16); // final blank: address latch, count=102
    b.write(0xfd95,0x30);
    m.debugAdvanceMasterTicks(2544); // row 0, count=101: first group fetched
    b.pokeRam(0x2000,0x22);
    m.debugAdvanceMasterTicks(624); // pixel 0
    assert(m.screen().pixels[0]==0xff00ff00);
    b.pokeRam(0x2008,0x22);
    m.debugAdvanceMasterTicks(10); // group 1 fetched
    b.pokeRam(0x2008,0x33);
    b.write(0xfda1,0);b.write(0xfdb1,0xf0);
    m.debugAdvanceMasterTicks(2); // pixel 1 uses new palette
    assert(m.screen().pixels[1]==0xff0000ff);
    m.debugAdvanceMasterTicks(180); // pixel 16
    assert(m.screen().pixels[16]==0xffff0000);
    m.debugAdvanceMasterTicks(1546); // next row group prefetched
    b.pokeRam(0x2050,0x22);
    m.debugAdvanceMasterTicks(182); // next line starts
    m.debugAdvanceMasterTicks(624); // next line pixel 0
    assert(m.screen().pixels[160]==0xff0000ff);
    assert(m.debugVideoStatus().capturedLines==1);
    m.debugAdvanceMasterTicks(105ull*2544);
    assert(m.screen().pixels[160]==0xff000000);
    assert(m.debugVideoStatus().completedFrames==1);
    std::cout<<"CP25 LCD DMA group fetch, palette raster, prefetch and address latch PASS\n";
}
