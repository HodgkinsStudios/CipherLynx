#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
static unsigned get(MemoryBus& b,unsigned a){return b.read(a)|(unsigned(b.read(a+1))<<8);}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp42_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true})for(bool skip:{false,true}){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x4000);reg(b,0xfc10,0x3000);reg(b,0xfc12,0xaaaa);reg(b,0xfc14,0xbbbb);reg(b,0xfc16,0xcccc);reg(b,0xfc18,0x4444);reg(b,0xfc1a,0x5555);reg(b,0xfc1c,0x6666);reg(b,0xfc1e,0x7777);
        b.pokeRam(0x3000,0xc1);b.pokeRam(0x3001,skip?0xbc:0xb8);b.pokeRam(0x3002,0x20);
        ram(b,0x3003,0x00ff);ram(b,0x3005,0x3500);ram(b,0x3007,0x0012);ram(b,0x3009,0x0034);ram(b,0x300b,0x100);ram(b,0x300d,0x100);ram(b,0x300f,0x0123);ram(b,0x3011,0x0456);b.pokeRam(0x3500,0);
        if(scheduled){b.write(0xfc91,1);b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(1000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);
        assert(get(b,0xfc10)==0x00ff);assert(get(b,0xfc2c)==0x3000);
        assert(get(b,0xfc12)==(skip?0xaaaa:0x3500));assert(get(b,0xfc14)==(skip?0xbbbb:0x12));assert(get(b,0xfc16)==(skip?0xcccc:0x34));
        assert(get(b,0xfc18)==(skip?0x4444:0x100));assert(get(b,0xfc1a)==(skip?0x5555:0x100));assert(get(b,0xfc1c)==(skip?0x6666:0x123));assert(get(b,0xfc1e)==(skip?0x7777:0x456));
        assert(get(b,0xfc52)==get(b,0xfc12));assert(get(b,0xfc54)==get(b,0xfc14));assert((b.read(0xfc92)&0x80)==0);
    }
    fs::remove(path);
}
