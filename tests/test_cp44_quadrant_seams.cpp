#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
static unsigned px(MemoryBus& b,unsigned x,unsigned y){auto d=b.peekRam(0x4000+y*80+x/2);return x&1?d&15:d>>4;}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp44_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true})for(unsigned start=0;start<4;start++)for(unsigned flip=0;flip<4;flip++){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x4000);reg(b,0xfc10,0x3000);
        b.pokeRam(0x3000,0xc4|(flip<<4));b.pokeRam(0x3001,0x98|start);b.pokeRam(0x3002,0x20);
        ram(b,0x3003,0);ram(b,0x3005,0x3500);ram(b,0x3007,40);ram(b,0x3009,40);ram(b,0x300b,0x100);ram(b,0x300d,0x100);
        // Each quadrant contributes exactly one differently colored pixel.
        unsigned pos=0x3500;for(unsigned i=1;i<=4;i++){b.pokeRam(pos++,2);b.pokeRam(pos++,i<<4);b.pokeRam(pos++,i==4?0:1);}
        if(scheduled){b.write(0xfc91,1);b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(2000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);
        const int dx=(bool(start&1)!=bool(flip&2))?1:-1,dy=(bool(start&2)!=bool(flip&1))?1:-1;
        assert(px(b,40,40)==1);assert(px(b,40,40+dy)==2 || px(b,40+dx,40)==2);
        unsigned counts[5]={};for(unsigned y=38;y<=42;y++)for(unsigned x=38;x<=42;x++){auto c=px(b,x,y);assert(c<=4);++counts[c];}
        for(unsigned i=1;i<=4;i++)assert(counts[i]==1);
        assert(px(b,40+dx,40+dy)!=0);
    }
    fs::remove(path);
}
