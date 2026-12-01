// CP14: staged per-SCB writes preserve collision/read-after-write ordering
// and DMA remains deterministic across bulk versus 1-cycle callers.
#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void r16(MemoryBus& b,uint16_t a,uint16_t v){b.write(a,uint8_t(v));b.write(a+1,uint8_t(v>>8));}
static void m16(MemoryBus& b,uint16_t a,uint16_t v){b.pokeRam(a,uint8_t(v));b.pokeRam(a+1,uint8_t(v>>8));}
static void sprite(MemoryBus& b,uint16_t a,uint16_t next,uint16_t src,uint8_t collision,uint8_t pen){
    b.pokeRam(a,0xC4);b.pokeRam(a+1,0x90);b.pokeRam(a+2,collision);
    m16(b,a+3,next);m16(b,a+5,src);m16(b,a+7,0);m16(b,a+9,0);
    m16(b,a+11,0x100);m16(b,a+13,0x100);
    for(unsigned j=0;j<8;++j)b.pokeRam(a+15+j,uint8_t((2*j<<4)|(2*j+1)));
    b.pokeRam(src,2);b.pokeRam(src+1,uint8_t(pen<<4));b.pokeRam(src+2,0);
}
static void prepare(Machine& m){
    auto& b=m.debugBus();
    r16(b,0xFC08,0x4000);r16(b,0xFC0A,0x5000);r16(b,0xFC24,0x30);
    r16(b,0xFC10,0x3000);
    sprite(b,0x3000,0x3100,0x3300,3,5);
    sprite(b,0x3100,0x0000,0x3310,7,6);
}
static void start(Machine& m){
    auto& b=m.debugBus();b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
}
int main(){
    const auto dir=fs::temp_directory_path()/("cipherlynx_cp14_consistency_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream f(dir/"test.img",std::ios::binary);f.write((const char*)bios.data(),bios.size());}
    Machine direct,bulk,small;
    assert(direct.loadBios(dir/"test.img").ok);
    assert(bulk.loadBios(dir/"test.img").ok);
    assert(small.loadBios(dir/"test.img").ok);
    prepare(direct);prepare(bulk);prepare(small);
    const auto report=direct.debugRenderSprites();
    assert(report.supported && report.sprites==2 && report.pixels==2);
    start(bulk);start(small);
    bulk.debugAdvanceCycles(400);
    for(unsigned i=0;i<400;++i)small.debugAdvanceCycles(1);
    for(unsigned addr: {0x4000u,0x5000u,0x3030u,0x3130u}){
        const uint8_t expected=direct.debugBus().peekRam(uint16_t(addr));
        assert(expected==bulk.debugBus().peekRam(uint16_t(addr)));
        assert(expected==small.debugBus().peekRam(uint16_t(addr)));
    }
    assert(direct.debugBus().peekRam(0x4000)==0x60);
    assert(direct.debugBus().peekRam(0x5000)==0x70);
    assert(direct.debugBus().peekRam(0x3130)==3);
    assert(bulk.debugDmaStatus().completed==1 && small.debugDmaStatus().completed==1);
    fs::remove_all(dir);
    std::cout<<"CP14 collision staging / SCB read-after-write / bulk stepping PASS\n";
}
