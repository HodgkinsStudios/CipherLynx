// CP15: Source lines and compressed bytes are fetched at each DMA row boundary.
#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void r16(MemoryBus& b,unsigned a,unsigned v){b.write(uint16_t(a),uint8_t(v));b.write(uint16_t(a+1),uint8_t(v>>8));}
static void m16(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(uint16_t(a),uint8_t(v));b.pokeRam(uint16_t(a+1),uint8_t(v>>8));}
static void makeSprite(MemoryBus& b,unsigned scb,unsigned src,unsigned next,unsigned x=0){
    b.pokeRam(uint16_t(scb),0xC4);b.pokeRam(uint16_t(scb+1),0x90);
    b.pokeRam(uint16_t(scb+2),0x20);
    m16(b,scb+3,next);m16(b,scb+5,src);m16(b,scb+7,x);
    m16(b,scb+9,0);m16(b,scb+11,0x100);m16(b,scb+13,0x100);
    for(unsigned j=0;j<8;++j)b.pokeRam(uint16_t(scb+15+j),uint8_t((j*2<<4)|(j*2+1)));
}
static void setup(Machine& m,bool second=false){
    auto& b=m.debugBus();r16(b,0xFC08,0x4000);r16(b,0xFC10,0x3000);
    makeSprite(b,0x3000,0x3300,second?0x3100:0);
    if(second){
        makeSprite(b,0x3100,0x3310,0,2);
        b.pokeRam(0x3310,2);b.pokeRam(0x3311,0x90);b.pokeRam(0x3312,0);
    }
    // Two output rows followed by the zero-length terminator.
    b.pokeRam(0x3300,2);b.pokeRam(0x3301,0x50);
    b.pokeRam(0x3302,2);b.pokeRam(0x3303,0x60);b.pokeRam(0x3304,0);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
}
int main(){
    const auto dir=fs::temp_directory_path()/("cipherlynx_cp15_rows_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream out(dir/"bios.img",std::ios::binary);out.write((const char*)bios.data(),bios.size());}
    // An uninterrupted render is identical to the original whole-SCB painter.
    {
        Machine direct,scheduled;
        assert(direct.loadBios(dir/"bios.img").ok);
        assert(scheduled.loadBios(dir/"bios.img").ok);
        setup(direct);setup(scheduled);
        const auto r=direct.debugRenderSprites();
        assert(r.supported && r.sprites==1 && r.lines==2 && r.pixels==2);
        scheduled.debugAdvanceCycles(500);
        for(unsigned a:{0x4000u,0x4050u})
            assert(direct.debugBus().peekRam(uint16_t(a))==scheduled.debugBus().peekRam(uint16_t(a)));
        assert(scheduled.debugBus().peekRam(0x4000)==0x50);
        assert(scheduled.debugBus().peekRam(0x4050)==0x60);
    }
    // Late fetch: the second line's compressed bytes can be changed while
    // the first line is being transferred. Previously they were preplanned.
    {
        Machine m;assert(m.loadBios(dir/"bios.img").ok);setup(m);
        m.debugAdvanceCycles(24);
        m.debugBus().pokeRam(0x3303,0x70);
        m.debugAdvanceCycles(500);
        assert(m.debugBus().peekRam(0x4000)==0x50);
        assert(m.debugBus().peekRam(0x4050)==0x70);
        assert(m.debugDmaStatus().completed==1);
    }
    // The same row read/paint sequence must be deterministic across a large
    // peripheral-advance call and advances of one nominal CPU cycle each.
    {
        Machine bulk,small;
        assert(bulk.loadBios(dir/"bios.img").ok);
        assert(small.loadBios(dir/"bios.img").ok);
        setup(bulk);setup(small);
        bulk.debugAdvanceCycles(500);
        for(unsigned i=0;i<500;++i)small.debugAdvanceCycles(1);
        assert(bulk.debugBus().peekRam(0x4000)==small.debugBus().peekRam(0x4000));
        assert(bulk.debugBus().peekRam(0x4050)==small.debugBus().peekRam(0x4050));
        assert(bulk.debugDmaStatus().completed==small.debugDmaStatus().completed);
    }
    // SPRSYS stop remains a sprite-boundary operation, not a line-boundary
    // operation: line 2 of sprite 1 paints; sprite 2 does not start.
    {
        Machine m;assert(m.loadBios(dir/"bios.img").ok);setup(m,true);
        m.debugAdvanceCycles(24);
        m.debugBus().write(0xFC92,0x02);
        m.debugAdvanceCycles(500);
        assert(m.debugBus().peekRam(0x4000)==0x50);
        assert(m.debugBus().peekRam(0x4050)==0x60);
        assert(m.debugBus().peekRam(0x4001)==0);
        assert(m.debugDmaStatus().completed==1 && !m.debugDmaStatus().active);
    }
    fs::remove_all(dir);
    std::cout<<"CP15 source-row delayed reads, bulk/split determinism, boundary stop PASS\n";
}
