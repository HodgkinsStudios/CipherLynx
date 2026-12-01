#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp45_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true})for(unsigned zero=1;zero<=3;zero++){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x4000);reg(b,0xfc10,0x3000);reg(b,0xfc24,0x30);
        for(unsigned n=0;n<2;n++){unsigned scb=0x3000+n*0x100;
            b.pokeRam(scb,0xc4);b.pokeRam(scb+1,0x98);b.pokeRam(scb+2,0x20);
            ram(b,scb+3,n?0:0x3100);ram(b,scb+5,0x3500);ram(b,scb+7,n?2:0);ram(b,scb+9,0);ram(b,scb+11,n||!(zero&1)?0x100:0);ram(b,scb+13,n||!(zero&2)?0x100:0);
        }
        b.pokeRam(0x3500,3);b.pokeRam(0x3501,0x12);b.pokeRam(0x3502,0);b.pokeRam(0x3503,0);
        if(scheduled){b.write(0xfc91,5);b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(2000);assert(m.debugDmaStatus().completed==1);}else{b.write(0xfc91,5);auto r=m.debugRenderSprites();assert(r.supported&&r.sprites==2);}
        assert(b.peekRam(0x4000)==0);assert(b.peekRam(0x4001)==0x12);
        assert(b.peekRam(0x3030)&0x80);assert(!(b.peekRam(0x3130)&0x80));
    }
    fs::remove(path);
}
