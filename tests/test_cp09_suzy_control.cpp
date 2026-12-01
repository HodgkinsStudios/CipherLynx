#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
static void w16(MemoryBus& b,unsigned a,unsigned v){b.write(a,v&255);b.write(a+1,(v>>8)&255);}
static void p16(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v&255);b.pokeRam(a+1,(v>>8)&255);}
int main(){
    auto dir=std::filesystem::temp_directory_path()/("cipherlynx_cp09_control_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream f(dir/"bios.img",std::ios::binary);f.write((char*)bios.data(),bios.size());}
    Machine m;assert(m.loadBios(dir/"bios.img").ok);
    auto& b=m.debugBus();
    w16(b,0xFC08,0x4000);w16(b,0xFC10,0x3000);
    b.pokeRam(0x3000,0xC4);b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,0x20);
    p16(b,0x3003,0);p16(b,0x3005,0x3200);p16(b,0x3007,0);p16(b,0x3009,0);
    p16(b,0x300B,0x100);p16(b,0x300D,0x100);
    for(unsigned i=0;i<8;++i)b.pokeRam(0x300F+i,static_cast<uint8_t>((i*2<<4)|(i*2+1)));
    b.pokeRam(0x3200,2);b.pokeRam(0x3201,0x12);b.pokeRam(0x3202,0);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
    m.debugAdvanceCycles(1);
    assert(m.debugDmaStatus().active);
    b.write(0xFC90,0);
    const auto remaining=m.debugDmaStatus().remaining;
    m.debugAdvanceCycles(500);
    assert(m.debugDmaStatus().active && m.debugDmaStatus().remaining==remaining);
    assert(b.peekRam(0x4000)==0);
    b.write(0xFC90,1);b.write(0xFD91,0); // explicit re-grant after BUSEN loss
    m.debugAdvanceCycles(40);
    assert(m.debugDmaStatus().remaining<remaining);
    b.write(0xFC91,0); // abort before all writes are committed
    m.debugAdvanceCycles(400);
    assert(!m.debugDmaStatus().active && !m.debugDmaStatus().cpuSleeping);
    assert(!m.debugDmaStatus().armed && m.debugDmaStatus().completed==0);
    const auto saved=b.peekRam(0x4000);
    m.debugAdvanceCycles(400);assert(b.peekRam(0x4000)==saved);
    std::filesystem::remove_all(dir);
    std::cout<<"CP09 SUZYBUSEN pause / SPRGO stop / CPU wake PASS\n";
}
