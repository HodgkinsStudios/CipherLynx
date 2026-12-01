#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
static unsigned px(MemoryBus& b,unsigned x,unsigned y){auto d=b.peekRam(0x4000+y*80+x/2);return x&1?d&15:d>>4;}
static void setup(Machine& m,uint16_t tilt,uint16_t stretch,uint16_t y,uint8_t ctl){
    auto& b=m.debugBus();reg(b,0xfc08,0x4000);reg(b,0xfc10,0x3000);reg(b,0xfc1c,stretch);reg(b,0xfc1e,tilt);
    b.pokeRam(0x3000,0xc4);b.pokeRam(0x3001,ctl);b.pokeRam(0x3002,0x20);
    ram(b,0x3003,0);ram(b,0x3005,0x3200);ram(b,0x3007,20);ram(b,0x3009,y);
    ram(b,0x300b,0x100);ram(b,0x300d,0x100);
    unsigned off=15;const unsigned reload=(ctl>>4)&3;
    if(reload>=2){ram(b,0x3000+off,stretch);off+=2;}
    if(reload>=3){ram(b,0x3000+off,tilt);off+=2;}
    for(unsigned i=0;i<8;++i)b.pokeRam(0x3000+off+i,2*i*16+2*i+1);
    for(unsigned i=0;i<6;++i){b.pokeRam(0x3200+i*2,2);b.pokeRam(0x3201+i*2,0x10);}b.pokeRam(0x320c,0);
}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp39_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true}){
        auto run=[&](uint16_t tilt,uint16_t stretch,uint16_t y,uint8_t ctl,auto check){Machine m;assert(m.loadBios(path).ok);setup(m,tilt,stretch,y,ctl);auto& b=m.debugBus();if(scheduled){b.write(0xfc90,1);b.write(0xfc91,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(2000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);check(b);};
        run(0x80,0,0,0xb0,[](auto& b){for(unsigned y=0;y<6;y++)assert(px(b,20+y/2,y)==1);});
        run(0xff80,0,0,0xb0,[](auto& b){for(unsigned y=0;y<6;y++)assert(px(b,20-(y+1)/2,y)==1);});
        run(0x100,0x100,0xfffe,0xb0,[](auto& b){assert(px(b,21,0)==0);assert(px(b,22,0)==1);assert(px(b,23,0)==1);assert(px(b,24,0)==1);assert(px(b,25,0)==0);});
        run(0x100,0x100,0,0x90,[](auto& b){for(unsigned y=0;y<6;y++){assert(px(b,20,y)==1);assert(px(b,21,y)==0);}});
    }
    fs::remove(path);
}
