#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
static void setReg16(MemoryBus& b,unsigned a,unsigned v){b.write(a,v&255);b.write(a+1,v>>8);}
static void setRam16(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v&255);b.pokeRam(a+1,v>>8);}
static unsigned nibble(MemoryBus& b,unsigned video,unsigned x,unsigned y){
    auto value=b.peekRam(static_cast<uint16_t>(video+y*80+x/2));
    return x&1?value&15:value>>4;
}
int main(){
    auto dir=std::filesystem::temp_directory_path()/
        ("cipherlynx_cp10_geom_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream f(dir/"bios.img",std::ios::binary);f.write((char*)bios.data(),bios.size());}
    Machine m;assert(m.loadBios(dir/"bios.img").ok);
    auto& b=m.debugBus();
    setReg16(b,0xFC08,0x4000);setReg16(b,0xFC10,0x3000);
    b.pokeRam(0x3000,0xC4); // 4bpp normal sprite
    b.pokeRam(0x3001,0xB0); // literal, reload h/v/stretch/tilt
    b.pokeRam(0x3002,0x20); // no collision
    setRam16(b,0x3003,0);setRam16(b,0x3005,0x3200);
    setRam16(b,0x3007,10);setRam16(b,0x3009,10);
    setRam16(b,0x300B,0x100);setRam16(b,0x300D,0x100);
    setRam16(b,0x300F,0);setRam16(b,0x3011,0x100);
    for(unsigned i=0;i<8;++i)b.pokeRam(0x3013+i,static_cast<uint8_t>(i*0x22+1));
    // Palette entry #1 = 1 (packed 0x01); three 2-pixel literal rows.
    b.pokeRam(0x3200,2);b.pokeRam(0x3201,0x10);
    b.pokeRam(0x3202,2);b.pokeRam(0x3203,0x10);
    b.pokeRam(0x3204,2);b.pokeRam(0x3205,0x10);b.pokeRam(0x3206,0);
    auto result=m.debugRenderSprites();assert(result.supported&&result.sprites==1);
    assert(nibble(b,0x4000,10,10)==1);
    assert(nibble(b,0x4000,11,11)==1);
    assert(nibble(b,0x4000,12,12)==1); // constant +1 tilt: +0,+1,+2
    assert(nibble(b,0x4000,13,12)==0);
    // Horizontal fraction: 0x7F bias + 3*0x50 reaches one drawn pixel.
    m.reset();setReg16(b,0xFC08,0x4000);setReg16(b,0xFC10,0x3000);
    setReg16(b,0xFC28,0x007F); // HSIZOFF
    b.pokeRam(0x3000,0xC4);b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,0x20);
    setRam16(b,0x3003,0);setRam16(b,0x3005,0x3200);
    setRam16(b,0x3007,20);setRam16(b,0x3009,20);
    setRam16(b,0x300B,0x50);setRam16(b,0x300D,0x100);
    for(unsigned i=0;i<8;++i)b.pokeRam(0x300F+i,static_cast<uint8_t>(i*0x22+1));
    b.pokeRam(0x3200,3);b.pokeRam(0x3201,0x11);b.pokeRam(0x3202,0x10);b.pokeRam(0x3203,0);
    assert(m.debugRenderSprites().supported);
    assert(nibble(b,0x4000,20,20)==1);
    std::filesystem::remove_all(dir);
    std::cout<<"CP10 Suzy fractional rightward sizing and cumulative tilt PASS\n";
}
