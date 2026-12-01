#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void r16(MemoryBus& b,unsigned addr,unsigned v){b.write(addr,static_cast<uint8_t>(v));b.write(addr+1,static_cast<uint8_t>(v>>8));}
static void m16(MemoryBus& b,unsigned addr,unsigned v){b.pokeRam(addr,static_cast<uint8_t>(v));b.pokeRam(addr+1,static_cast<uint8_t>(v>>8));}
int main(){
    auto dir=fs::temp_directory_path()/("cipherlynx_cp08_dma_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1fc]=0;bios[0x1fd]=2;
    {std::ofstream f(dir/"test.img",std::ios::binary);f.write((const char*)bios.data(),bios.size());}
    Machine m;assert(m.loadBios(dir/"test.img").ok);
    auto& b=m.debugBus();
    r16(b,0xFC08,0x4000);r16(b,0xFC10,0x3000);
    b.pokeRam(0x3000,0xC4); // 4bpp normal
    b.pokeRam(0x3001,0x90); // literal and reload sizes
    b.pokeRam(0x3002,0x20); // NOCOLLIDE, two video writes only
    m16(b,0x3003,0);m16(b,0x3005,0x3200);
    m16(b,0x3007,0);m16(b,0x3009,0);
    m16(b,0x300B,0x0100);m16(b,0x300D,0x0100);
    for(unsigned i=0;i<8;++i)b.pokeRam(0x300F+i,static_cast<uint8_t>((i*2<<4)|(i*2+1)));
    b.pokeRam(0x3200,3);b.pokeRam(0x3201,0x12);b.pokeRam(0x3202,0);b.pokeRam(0x3203,0);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
    m.debugAdvanceCycles(1);
    assert(m.debugDmaStatus().active && b.peekRam(0x4000)==0);
    bool intermediate=false,completed=false;
    const auto pc=m.cpu().pc;
    for(unsigned i=0;i<1000 && !completed;++i){
        assert(m.cpu().pc==pc); // bus grant parks CPU
        m.debugAdvanceCycles(1);
        if(b.peekRam(0x4000)==0x10)intermediate=true;
        if(!m.debugDmaStatus().active)completed=true;
    }
    assert(intermediate); // video writes did NOT all land simultaneously
    assert(completed && b.peekRam(0x4000)==0x12);
    assert(!m.debugDmaStatus().cpuSleeping && m.debugDmaStatus().completed==1);
    // Reset abandons queued writes without touching the original content.
    m.reset();r16(b,0xFC08,0x4000);r16(b,0xFC10,0x3000);
    b.pokeRam(0x3000,0xC4);b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,0x20);
    m16(b,0x3003,0);m16(b,0x3005,0x3200);m16(b,0x3007,0);m16(b,0x3009,0);
    m16(b,0x300B,0x0100);m16(b,0x300D,0x0100);
    for(unsigned i=0;i<8;++i)b.pokeRam(0x300F+i,static_cast<uint8_t>((i*2<<4)|(i*2+1)));
    b.pokeRam(0x3200,3);b.pokeRam(0x3201,0x12);b.pokeRam(0x3202,0);b.pokeRam(0x3203,0);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
    m.debugAdvanceCycles(1);m.reset();m.debugAdvanceCycles(5000);
    assert(b.peekRam(0x4000)==0 && m.debugDmaStatus().completed==0);
    fs::remove_all(dir);
    std::cout<<"CP08 staged Suzy video writes / bus sleep / reset cancellation PASS\n";
}
