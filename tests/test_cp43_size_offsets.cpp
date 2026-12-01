#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
static unsigned px(MemoryBus& b,unsigned x,unsigned y){auto d=b.peekRam(0x4000+y*80+x/2);return x&1?d&15:d>>4;}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp43_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true})for(unsigned quad=0;quad<4;quad++)for(unsigned flip=0;flip<4;++flip)for(unsigned offset:{0x0080u,0x0180u,0xff80u}){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x4000);reg(b,0xfc10,0x3000);reg(b,0xfc28,offset);reg(b,0xfc2a,offset);
        b.pokeRam(0x3000,0xc4|(flip<<4));b.pokeRam(0x3001,0x98|quad);b.pokeRam(0x3002,0x20);
        ram(b,0x3003,0);ram(b,0x3005,0x3500);ram(b,0x3007,40);ram(b,0x3009,40);ram(b,0x300b,0x0180);ram(b,0x300d,0x0180);
        b.pokeRam(0x3500,2);b.pokeRam(0x3501,0x10);b.pokeRam(0x3502,0);
        if(scheduled){b.write(0xfc91,1);b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(2000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);
        const bool left=bool(quad&1)!=bool(flip&2),up=bool(quad&2)!=bool(flip&1);
        const unsigned width=uint16_t(offset+0x0180)>>8,height=uint16_t((up?0:offset)+0x0180)>>8;
        for(int y=36;y<=44;++y)for(int x=36;x<=44;++x){int dx=(x-40)*(left?-1:1),dy=(y-40)*(up?-1:1);assert(px(b,x,y)==(dx>=0&&dy>=0&&unsigned(dx)<width&&unsigned(dy)<height?1:0));}
    }
    fs::remove(path);
}
