#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
namespace fs = std::filesystem;
static void reg16(MemoryBus& b,uint16_t a,uint16_t v){b.write(a,static_cast<uint8_t>(v));b.write(a+1,static_cast<uint8_t>(v>>8));}
static void ram16(MemoryBus& b,uint16_t a,uint16_t v){b.pokeRam(a,static_cast<uint8_t>(v));b.pokeRam(static_cast<uint16_t>(a+1),static_cast<uint8_t>(v>>8));}
static uint8_t nib(const MemoryBus& b,uint16_t start,int x,int y){
    const uint8_t v=b.peekRam(static_cast<uint16_t>(start+y*80+x/2));
    return (x&1)?(v&15):(v>>4);
}
static void scb(MemoryBus& b,uint16_t at,uint16_t next,uint16_t data,int x,int y,uint8_t type,
                uint8_t collision, uint8_t pen,uint8_t extraCtl=0){
    b.pokeRam(at,static_cast<uint8_t>(0xC0|type));
    b.pokeRam(at+1,static_cast<uint8_t>(0x90|extraCtl)); // literal, reload both sizes
    b.pokeRam(at+2,collision);
    ram16(b,at+3,next);ram16(b,at+5,data);
    ram16(b,at+7,static_cast<uint16_t>(x));ram16(b,at+9,static_cast<uint16_t>(y));
    ram16(b,at+11,0x0100);ram16(b,at+13,0x0100);
    for(unsigned i=0;i<8;++i)b.pokeRam(at+15+i,static_cast<uint8_t>((2*i<<4)|(2*i+1)));
    b.pokeRam(data,2);b.pokeRam(data+1,static_cast<uint8_t>(pen<<4));b.pokeRam(data+2,0);
}
int main(){
    auto dir=fs::temp_directory_path()/("cipherlynx_cp07_collision_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try{
        std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
        {std::ofstream f(dir/"bios.img",std::ios::binary);f.write((const char*)bios.data(),bios.size());}
        Machine m;assert(m.loadBios(dir/"bios.img").ok);auto& b=m.debugBus();
        const uint16_t video=0x4000,collision=0x8000;
        reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        // Normal overlapping sprites: second receives the first sprite's
        // collision number in its depository, then replaces collision buffer.
        scb(b,0x3000,0x3100,0x3500,4,6,4,3,5);
        scb(b,0x3100,0x0000,0x3510,4,6,4,9,7);
        reg16(b,0xFC10,0x3000);
        auto r=m.debugRenderSprites();
        assert(r.supported && r.sprites==2 && r.pixels==2);
        assert(nib(b,video,4,6)==7 && nib(b,collision,4,6)==9);
        assert(b.peekRam(0x3030)==0 && b.peekRam(0x3130)==3);
        // Transparent normal pen 0 changes neither buffer nor collision result.
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        b.pokeRam(video+6*80+2,0xA0);b.pokeRam(collision+6*80+2,0xB0);
        scb(b,0x3000,0,0x3500,4,6,4,7,0);
        reg16(b,0xFC10,0x3000);r=m.debugRenderSprites();
        assert(r.supported && r.pixels==0 && nib(b,video,4,6)==10 && nib(b,collision,4,6)==11);
        assert(b.peekRam(0x3030)==0);
        // XOR-shadow combines source pen and existing video pen, while
        // preserving collision semantics and depository writes.
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        b.pokeRam(video+6*80+2,0xA0);b.pokeRam(collision+6*80+2,0xB0);
        scb(b,0x3000,0,0x3500,4,6,6,5,3);
        reg16(b,0xFC10,0x3000);r=m.debugRenderSprites();
        assert(r.supported && nib(b,video,4,6)==(10^3));
        assert(nib(b,collision,4,6)==5 && b.peekRam(0x3030)==11);
        // Boundary type: pen F collides but is invisible.
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        b.pokeRam(video+6*80+2,0x20);b.pokeRam(collision+6*80+2,0x60);
        scb(b,0x3000,0,0x3500,4,6,3,7,15);reg16(b,0xFC10,0x3000);
        r=m.debugRenderSprites();
        assert(r.supported && nib(b,video,4,6)==2 && nib(b,collision,4,6)==7);
        assert(b.peekRam(0x3030)==6);
        // Offscreen Everon sets bit 7 of depository.
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        scb(b,0x3000,0,0x3500,200,170,4,6,5);reg16(b,0xFC10,0x3000);
        b.write(0xFC91,5);r=m.debugRenderSprites();
        assert(r.supported && b.peekRam(0x3030)==0x80);
        // Hardware NOCOLLIDE disables both reads and writes to collision RAM.
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        scb(b,0x3000,0,0x3500,4,6,4,2,6);reg16(b,0xFC10,0x3000);
        b.pokeRam(collision+6*80+2,0xB0);b.pokeRam(0x3030,0x44);
        b.write(0xFC92,0x20);r=m.debugRenderSprites();
        assert(r.supported && nib(b,video,4,6)==6 && nib(b,collision,4,6)==11);
        assert(b.peekRam(0x3030)==0x44);
        // Horizontal mirror and fixed-point stretch/tilt: line 2 must draw
        // farther right using the enlarged size and +1 target-X offset.
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        scb(b,0x3000,0,0x3500,4,6,4,2,5);
        b.pokeRam(0x3000,0xE4); // HFLIP + 4bpp normal
        b.pokeRam(0x3500,3);b.pokeRam(0x3501,0x56);b.pokeRam(0x3502,0);b.pokeRam(0x3503,0); // two pens plus padding
        reg16(b,0xFC10,0x3000);r=m.debugRenderSprites();
        assert(r.supported && nib(b,video,4,6)==5 && nib(b,video,3,6)==6);
        m.reset();reg16(b,0xFC08,video);reg16(b,0xFC0A,collision);reg16(b,0xFC24,0x30);
        scb(b,0x3000,0,0x3500,4,6,4,2,5);
        b.pokeRam(0x3001,0xB0); // reload H/V, stretch, tilt
        ram16(b,0x300F,0x0100); // stretch x size by 1.0 per line
        ram16(b,0x3011,0x0100); // tilt target x by 1 per line
        for(unsigned i=0;i<8;++i)
            b.pokeRam(0x3013+i,static_cast<uint8_t>((2*i<<4)|(2*i+1)));
        b.pokeRam(0x3500,2);b.pokeRam(0x3501,0x50);
        b.pokeRam(0x3502,2);b.pokeRam(0x3503,0x50);
        b.pokeRam(0x3504,0);
        reg16(b,0xFC10,0x3000);r=m.debugRenderSprites();
        assert(r.supported && nib(b,video,4,6)==5 && nib(b,video,5,7)==5 && nib(b,video,6,7)==5);
        fs::remove_all(dir);
        std::cout<<"CP07 sprite collision, XOR, transparency, flip, stretch, tilt PASS\n";
    }catch(...){fs::remove_all(dir);throw;}
}
