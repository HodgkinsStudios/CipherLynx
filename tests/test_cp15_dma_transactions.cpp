// CP15: timed first SCB access and masked/XOR pixel/collision transactions.
#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void word(MemoryBus& b,unsigned a,unsigned v){b.write(uint16_t(a),uint8_t(v));b.write(uint16_t(a+1),uint8_t(v>>8));}
static void ramWord(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(uint16_t(a),uint8_t(v));b.pokeRam(uint16_t(a+1),uint8_t(v>>8));}
static void setup(Machine& m,unsigned type=4){
    auto& b=m.debugBus();
    word(b,0xFC08,0x4000);word(b,0xFC0A,0x5000);word(b,0xFC24,0x30);
    word(b,0xFC10,0x3000);
    b.pokeRam(0x3000,uint8_t(0xC0|type));b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,3);
    ramWord(b,0x3003,0);ramWord(b,0x3005,0x3300);
    ramWord(b,0x3007,0);ramWord(b,0x3009,0);
    ramWord(b,0x300B,0x100);ramWord(b,0x300D,0x100);
    for(unsigned j=0;j<8;++j)b.pokeRam(uint16_t(0x300F+j),uint8_t((j*2<<4)|(j*2+1)));
    b.pokeRam(0x3300,2);b.pokeRam(0x3301,0x50);b.pokeRam(0x3302,0);
    b.pokeRam(0x4000,0x21);b.pokeRam(0x5000,0x41);
    b.write(0xFC90,1);b.write(0xFC91,1);b.write(0xFD90,0);b.write(0xFD91,0);
}
int main(){
    const auto dir=fs::temp_directory_path()/("cipherlynx_cp15_tx_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream out(dir/"bios.img",std::ios::binary);out.write((const char*)bios.data(),bios.size());}
    // Direct transactions preserve the untouched nibble at commit time.
    {
        MemoryBus bus;bus.reset();bus.pokeRam(0x5000,0x29);
        bus.beginStagedWrites();
        bus.pokeRamMasked(0x5000,0xF0,0x40);
        bus.pokeRamMasked(0x5000,0x0F,0x0A);
        bus.pokeRamMasked(0x5000,0xF0,0xF0,true);
        bool overflow=false;
        const auto writes=bus.endStagedWrites(overflow);
        assert(!overflow && writes.size()==3 && bus.peekRam(0x5000)==0x29);
        bus.pokeRam(0x5000,0x7D);
        bus.commitRamWrite(writes[0]);assert(bus.peekRam(0x5000)==0x4D);
        bus.commitRamWrite(writes[1]);assert(bus.peekRam(0x5000)==0x4A);
        bus.commitRamWrite(writes[2]);assert(bus.peekRam(0x5000)==0xBA);
    }
    // The first SCB's data is not captured before the bus settling interval.
    {
        Machine m;assert(m.loadBios(dir/"bios.img").ok);setup(m);
        m.debugAdvanceCycles(1);assert(m.debugDmaStatus().active);
        assert(m.debugDmaStatus().remaining==23);
        m.debugBus().pokeRam(0x3301,0x60); // change before first SCB fetch
        m.debugAdvanceCycles(23); // fetch begins at boundary
        m.debugBus().pokeRam(0x3301,0x70); // too late for this SCB
        m.debugAdvanceCycles(300);
        assert(!m.debugDmaStatus().active && m.debugDmaStatus().completed==1);
        assert(m.debugBus().peekRam(0x4000)==0x61);
    }
    // Staged high-nibble writes must not overwrite the neighbor as RAM
    // changes while DMA is running; collision buffer follows same rule.
    {
        Machine m;assert(m.loadBios(dir/"bios.img").ok);setup(m);
        m.debugAdvanceCycles(24); // first SCB decoded
        m.debugBus().pokeRam(0x4000,0x2B);
        m.debugBus().pokeRam(0x5000,0x4C);
        m.debugAdvanceCycles(300);
        assert(m.debugBus().peekRam(0x4000)==0x5B);
        assert(m.debugBus().peekRam(0x5000)==0x3C);
    }
    // XOR combines with the nibble that exists when the DMA write commits,
    // not the value present during early per-SCB decoding.
    {
        Machine m;assert(m.loadBios(dir/"bios.img").ok);setup(m,6);
        m.debugAdvanceCycles(24);
        m.debugBus().pokeRam(0x4000,0xB7);
        m.debugAdvanceCycles(300);
        assert(m.debugBus().peekRam(0x4000)==0xE7);
    }
    // Early cancel must also abandon the startup phase and release CPUSLEEP.
    {
        Machine m;assert(m.loadBios(dir/"bios.img").ok);setup(m);
        m.debugAdvanceCycles(2);
        m.debugBus().write(0xFC91,0);
        m.debugAdvanceCycles(50);
        assert(!m.debugDmaStatus().active);
        assert(!m.debugDmaStatus().cpuSleeping);
        assert(m.debugDmaStatus().completed==0);
        assert(m.debugBus().peekRam(0x4000)==0x21);
    }
    fs::remove_all(dir);
    std::cout<<"CP15 deferred SCB, masked nibble RMW, scheduled XOR and startup cancel PASS\n";
}
