// CP14: prove SCBs are fetched at their own DMA boundary, not all at start.
#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void reg16(MemoryBus& b,uint16_t a,uint16_t v){b.write(a,uint8_t(v));b.write(a+1,uint8_t(v>>8));}
static void ram16(MemoryBus& b,uint16_t a,uint16_t v){b.pokeRam(a,uint8_t(v));b.pokeRam(a+1,uint8_t(v>>8));}
static void sprite(MemoryBus& b,uint16_t at,uint16_t next,uint16_t src,uint16_t x,uint8_t pen){
    b.pokeRam(at,0xC4);b.pokeRam(at+1,0x90);b.pokeRam(at+2,0x20);
    ram16(b,at+3,next);ram16(b,at+5,src);ram16(b,at+7,x);ram16(b,at+9,0);
    ram16(b,at+11,0x100);ram16(b,at+13,0x100);
    for(unsigned i=0;i<8;++i)b.pokeRam(at+15+i,uint8_t((2*i<<4)|(2*i+1)));
    b.pokeRam(src,2);b.pokeRam(src+1,uint8_t(pen<<4));b.pokeRam(src+2,0);
}
static void setup(Machine& m){
    auto& b=m.debugBus();
    reg16(b,0xFC08,0x4000);reg16(b,0xFC10,0x3000);
    sprite(b,0x3000,0x3100,0x3300,0,1);
    sprite(b,0x3100,0,0x3310,2,2);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
    m.debugAdvanceCycles(1);
    assert(m.debugDmaStatus().active);
}
int main(){
    const auto dir=fs::temp_directory_path()/("cipherlynx_cp14_scb_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream f(dir/"test.img",std::ios::binary);f.write(reinterpret_cast<const char*>(bios.data()),bios.size());}
    Machine m;assert(m.loadBios(dir/"test.img").ok);auto& b=m.debugBus();
    setup(m);
    // Change a later sprite's source after Suzy started (while the CPU is
    // sleeping). Old eager whole-list staging would have already decoded 2.
    b.pokeRam(0x3311,0x50);
    m.debugAdvanceCycles(300);
    assert(!m.debugDmaStatus().active);
    assert(m.debugDmaStatus().completed==1);
    assert(b.peekRam(0x4000)==0x10);
    assert(b.peekRam(0x4001)==0x50);

    // DMA must honour stop after current SCB, retaining its first writes.
    m.reset();setup(m);
    b.write(0xFC92,0x02); // SPRITESTOP
    m.debugAdvanceCycles(300);
    assert(!m.debugDmaStatus().active && m.debugDmaStatus().completed==1);
    assert(b.peekRam(0x4000)==0x10 && b.peekRam(0x4001)==0);

    // Pausing SUZYBUSEN must freeze the SCB and its write progress; restoring
    // the grant resumes at the same SCB, with no loss of queued transactions.
    m.reset();setup(m);
    b.write(0xFC90,0); // pause
    const auto remaining=m.debugDmaStatus().remaining;
    m.debugAdvanceCycles(200);
    assert(m.debugDmaStatus().remaining==remaining);
    assert(b.peekRam(0x4000)==0 && b.peekRam(0x4001)==0);
    b.write(0xFC90,1);b.write(0xFD91,0);m.debugAdvanceCycles(300);
    assert(m.debugDmaStatus().completed==1 && b.peekRam(0x4000)==0x10 && b.peekRam(0x4001)==0x20);

    // A cyclic SCB list is bounded and must release the CPU bus rather than hang.
    m.reset();setup(m);
    ram16(b,0x3103,0x3000); // back-edge, only discovered at later SCB fetch
    m.debugAdvanceCycles(1000);
    assert(!m.debugDmaStatus().active && !m.debugDmaStatus().cpuSleeping);
    fs::remove_all(dir);
    std::cout<<"CP14 per-SCB late fetch / boundary stop / bus pause / cycle bound PASS\n";
}
