#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace cipherlynx;
namespace fs=std::filesystem;
static uint32_t dword(const MemoryBus& bus,unsigned start){
    uint32_t result=0;
    for(unsigned i=0;i<4;++i)result|=uint32_t(bus.read(static_cast<uint16_t>(start+i)))<<(8*i);
    return result;
}
static void put16(MemoryBus& bus,uint16_t addr,uint16_t v){
    bus.write(addr,static_cast<uint8_t>(v));bus.write(static_cast<uint16_t>(addr+1),static_cast<uint8_t>(v>>8));
}
static void poke16(MemoryBus& bus,uint16_t addr,uint16_t v){
    bus.pokeRam(addr,static_cast<uint8_t>(v));bus.pokeRam(static_cast<uint16_t>(addr+1),static_cast<uint8_t>(v>>8));
}
int main(){
    const auto dir=fs::temp_directory_path()/ ("cl_suzy_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try{
        std::vector<uint8_t> bios(512,0xEA);bios[0x1FC]=0x00;bios[0x1FD]=0x02;
        {std::ofstream f(dir/"bios.img",std::ios::binary);f.write(reinterpret_cast<const char*>(bios.data()),512);}
        Machine m;m.debugEnableWaitStop(true);assert(m.loadBios(dir/"bios.img").ok);
        auto& b=m.debugBus();
        // Verify register pair high-byte clearing and deferred unsigned multiply.
        b.write(0xFC53,0xAA);b.write(0xFC52,0x34);
        assert(b.read(0xFC53)==0);
        b.write(0xFC53,0x12);
        b.write(0xFC54,0x78);b.write(0xFC55,0x56);
        assert((b.read(0xFC92)&0x80)!=0);
        assert(dword(b,0xFC60)==0);
        m.debugAdvanceCycles(10);assert((b.read(0xFC92)&0x80)!=0);
        m.debugAdvanceCycles(1);assert((b.read(0xFC92)&0x80)==0);
        assert(dword(b,0xFC60)==0x06260060u);
        // Signed math, negative input; verify result and busy duration.
        b.write(0xFC92,0x80);
        put16(b,0xFC52,0xFFFE);
        put16(b,0xFC54,0x0007);
        assert((b.read(0xFC92)&0x80)!=0);
        m.debugAdvanceCycles(13);assert((b.read(0xFC92)&0x80)!=0);
        m.debugAdvanceCycles(1);assert(dword(b,0xFC60)==0xFFFFFFF2u);
        // Accumulate across operations; arithmetic is modulo 2^32.
        b.write(0xFC92,0x40);
        for(unsigned i=0;i<4;++i)b.write(static_cast<uint16_t>(0xFC6C+i),0);
        put16(b,0xFC52,3);put16(b,0xFC54,4);m.debugAdvanceCycles(14);
        assert(dword(b,0xFC6C)==12);
        put16(b,0xFC54,5);m.debugAdvanceCycles(14);
        assert(dword(b,0xFC6C)==27);
        // Divide: dividend from $FC60..63, divisor $FC56..57, write $FC63.
        b.write(0xFC92,0);
        put16(b,0xFC56,17);
        b.write(0xFC60,0xE8);b.write(0xFC61,0x03);b.write(0xFC62,0);b.write(0xFC63,0);
        assert((b.read(0xFC92)&0x80)!=0);
        m.debugAdvanceCycles(100);
        assert(dword(b,0xFC52)==58u);
        assert(dword(b,0xFC6C)==14u);
        // Zero divisor signals warning; still completes.
        put16(b,0xFC56,0);
        b.write(0xFC62,0);b.write(0xFC63,0);
        m.debugAdvanceCycles(100);
        assert(b.read(0xFC92)&0x40);
        // WAI with masked IRQ wakes but does not take vector or push stack.
        m.reset();
        b.pokeRam(0x0200,0xCB); // WAI, I flag remains set after reset
        b.pokeRam(0x0201,0xEA); // NOP
        assert(m.debugStep()>0 && m.cpu().waiting && m.cpu().pc==0x0201);
        const auto parkedPc=m.cpu().pc;
        assert(m.debugStep()==4 && m.cpu().waiting && m.cpu().pc==parkedPc);
        b.write(0xFD81,0x02);
        const auto startSp=m.cpu().sp;
        assert(m.debugStep()==2);
        assert(!m.cpu().waiting && m.cpu().sp==startSp && m.cpu().pc==0x0202);
        b.write(0xFD80,0xFF);
        // Sprite diagnostics: build 2-SCB chain; first draws a literal 4bpp line.
        m.reset();
        put16(b,0xFC08,0x4000); // VIDBASE in RAM
        put16(b,0xFC10,0x3000); // first SCB
        auto put=[&](uint16_t addr,uint8_t value){b.pokeRam(addr,value);};
        put(0x3000,0xC4); // 4bpp, normal type
        put(0x3001,0x90); // literal, reload size
        put(0x3002,0x00);
        poke16(b,0x3003,0x3100); // next
        poke16(b,0x3005,0x3200); // data
        poke16(b,0x3007,10);poke16(b,0x3009,20);
        poke16(b,0x300B,0x0100);poke16(b,0x300D,0x0100);
        for(unsigned i=0;i<8;++i)put(static_cast<uint16_t>(0x300F+i),static_cast<uint8_t>((2*i<<4)|(2*i+1)));
        put(0x3200,3);put(0x3201,0x12);put(0x3202,0x30);put(0x3203,0);
        // Second SCB is skipped; should not touch data/palette.
        put(0x3100,0xC4);put(0x3101,0x94);put(0x3102,0);
        poke16(b,0x3103,0); // end of list
        auto stats=m.debugRenderSprites();
        assert(stats.supported && stats.sprites==2 && stats.lines==1 && stats.pixels==3);
        assert(b.peekRam(0x4000+20*80+5)==0x12);
        assert(b.peekRam(0x4000+20*80+6)==0x30);
        assert(b.peekRam(0x4000+20*80+4)==0);
        // Packed line of 4 x colour 2; zero fill terminator.
        m.reset();put16(b,0xFC08,0x4000);put16(b,0xFC10,0x3000);
        put(0x3000,0x44); // 2bpp normal
        put(0x3001,0x10); // packed with sizes
        poke16(b,0x3003,0);
        poke16(b,0x3005,0x3200);poke16(b,0x3007,0);poke16(b,0x3009,0);
        poke16(b,0x300B,0x0100);poke16(b,0x300D,0x0100);
        for(unsigned i=0;i<8;++i)put(static_cast<uint16_t>(0x300F+i),static_cast<uint8_t>((2*i<<4)|(2*i+1)));
        put(0x3200,3);put(0x3201,0x1C);put(0x3202,0);put(0x3203,0);
        auto packed=m.debugRenderSprites();
        assert(packed.supported && packed.sprites==1 && packed.pixels==4);
        assert(b.peekRam(0x4000)==0x22 && b.peekRam(0x4001)==0x22);
        // Malformed linked SCBs cannot hang us; report failure.
        put16(b,0xFC10,0x3000); // SCBNEXT is consumed by the preceding DMA run.
        poke16(b,0x3003,0x3000);
        auto invalid=m.debugRenderSprites();assert(!invalid.supported);
        fs::remove_all(dir);
        std::cout<<"CP04 PASS: Suzy async signed/unsigned/accumulate/divide, SCB literal/packed, clipping and list bounds\n";
    }catch(...){fs::remove_all(dir);throw;}
}
