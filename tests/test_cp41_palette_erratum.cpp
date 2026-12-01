#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp41_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true})for(unsigned start:{0xf9u,0xfau,0xfbu}){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x4000);reg(b,0xfc10,0x3000);
        const unsigned second=0x3100+start-15;
        for(unsigned n=0;n<2;++n){unsigned scb=n?second:0x3000;
            b.pokeRam(scb,0xc1);b.pokeRam(scb+1,0x90);b.pokeRam(scb+2,0x20);
            ram(b,scb+3,n?0:second);ram(b,scb+5,0x3500);ram(b,scb+7,n?16:0);ram(b,scb+9,0);ram(b,scb+11,0x100);ram(b,scb+13,0x100);
            for(unsigned i=0;i<8;++i)b.pokeRam(scb+15+i,n?0x55:2*i*16+2*i+1);
        }
        b.pokeRam(0x3500,10);for(unsigned i=0;i<8;++i)b.pokeRam(0x3501+i,2*i*16+2*i+1);b.pokeRam(0x3509,0);b.pokeRam(0x350a,0);
        if(scheduled){b.write(0xfc91,1);b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(3000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);
        for(unsigned i=0;i<8;++i){assert(b.peekRam(0x4000+i)==2*i*16+2*i+1);assert(b.peekRam(0x4008+i)==((start==0xfa&&i>=6)?2*i*16+2*i+1:0x55));}
    }
    fs::remove(path);
}
