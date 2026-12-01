// CP15: Suzy collision depository observes collision-buffer values when the
// staged bus read/modify/write happens, not during earlier source-row decode.
#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void reg16(MemoryBus& b,unsigned a,unsigned v){b.write(uint16_t(a),uint8_t(v));b.write(uint16_t(a+1),uint8_t(v>>8));}
static void ram16(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(uint16_t(a),uint8_t(v));b.pokeRam(uint16_t(a+1),uint8_t(v>>8));}
static void setup(Machine& m){
    auto& b=m.debugBus();
    reg16(b,0xFC08,0x4000);reg16(b,0xFC0A,0x5000);
    reg16(b,0xFC24,0x30);reg16(b,0xFC10,0x3000);
    b.pokeRam(0x3000,0xC4);b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,0x03);
    ram16(b,0x3003,0);ram16(b,0x3005,0x3300);
    ram16(b,0x3007,0);ram16(b,0x3009,0);
    ram16(b,0x300B,0x100);ram16(b,0x300D,0x100);
    for(unsigned j=0;j<8;++j)b.pokeRam(uint16_t(0x300F+j),uint8_t((j*2<<4)|(j*2+1)));
    b.pokeRam(0x3300,2);b.pokeRam(0x3301,0x50);
    b.pokeRam(0x3302,2);b.pokeRam(0x3303,0x60);
    b.pokeRam(0x3304,0);
    b.pokeRam(0x5000,0x41);
    b.pokeRam(0x5050,0x91);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
}
int main(){
    const auto dir=fs::temp_directory_path()/("cipherlynx_cp15_coll_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream out(dir/"bios.img",std::ios::binary);out.write((const char*)bios.data(),bios.size());}
    Machine m;
    assert(m.loadBios(dir/"bios.img").ok);
    setup(m);
    // CPU has relinquished bus, first row is decoded and its collision RAM
    // write has been queued. A debug-side RAM mutation models a later bus
    // writer. The colliding pixel must see B, not the earlier 4.
    m.debugAdvanceCycles(24);
    m.debugBus().pokeRam(0x5000,0xBC);
    m.debugAdvanceCycles(500);
    assert(m.debugBus().peekRam(0x5000)==0x3C);
    assert(m.debugBus().peekRam(0x5050)==0x31);
    assert(m.debugBus().peekRam(0x3030)==0x0B);
    assert(m.debugDmaStatus().completed==1);
    // A fresh run must reset the accumulated collision maximum.
    m.reset();setup(m);
    m.debugAdvanceCycles(500);
    assert(m.debugBus().peekRam(0x3030)==0x09);
    fs::remove_all(dir);
    std::cout<<"CP15 live collision read/depository max at committed DMA bus edge PASS\n";
}
