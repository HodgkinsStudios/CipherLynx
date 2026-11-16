#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
int main(){
    const auto dir=std::filesystem::temp_directory_path()/("cipherlynx_cp09_display_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream f(dir/"bios.img",std::ios::binary);f.write((const char*)bios.data(),bios.size());}
    Machine m;assert(m.loadBios(dir/"bios.img").ok);
    auto& b=m.debugBus();
    // 2bpp is a real 40-byte-per-line display format, not an invalid mode.
    b.write(0xFD92,0x09);b.write(0xFD94,0);b.write(0xFD95,0x20);
    b.write(0xFDA1,0x0F);b.write(0xFDB1,0);     // green
    b.write(0xFDA2,0);b.write(0xFDB2,0x0F);     // red
    b.write(0xFDA3,0);b.write(0xFDB3,0xF0);     // blue
    b.pokeRam(0x2000,0x1B);                      // pens 0,1,2,3
    b.write(0xFD00,0);b.write(0xFD02,0);b.write(0xFD01,0x18);
    m.debugAdvanceCycles(4);
    assert(m.screen().pixels[0]==0xFF000000u);
    assert(m.screen().pixels[1]==0xFF00FF00u);
    assert(m.screen().pixels[2]==0xFFFF0000u);
    assert(m.screen().pixels[3]==0xFF0000FFu);
    // Flipped DMA takes its address from the final aligned 4-byte group.
    m.reset();b.write(0xFD92,0x0F);b.write(0xFD94,0x04);b.write(0xFD95,0x20);
    b.write(0xFDA1,15);b.write(0xFDB1,0);
    b.write(0xFDA2,0);b.write(0xFDB2,15);
    b.pokeRam(0x2007,0x12);                      // low nibble is first
    b.write(0xFD00,0);b.write(0xFD02,0);b.write(0xFD01,0x18);
    m.debugAdvanceCycles(4);
    assert(m.screen().pixels[0]==0xFFFF0000u);
    assert(m.screen().pixels[1]==0xFF00FF00u);
    // DISPADR is latched, not resampled between every scanline.
    m.reset();b.write(0xFD92,0x0D);b.write(0xFD94,0);b.write(0xFD95,0x20);
    b.write(0xFDA1,15);b.write(0xFDB1,0);
    b.write(0xFDA2,0);b.write(0xFDB2,15);
    b.pokeRam(0x2000,0x11);b.pokeRam(0x2000+80,0x11);
    b.pokeRam(0x3000,0x22);b.pokeRam(0x3000+80,0x22);
    b.write(0xFD08,104);b.write(0xFD0A,104);b.write(0xFD09,0x1F);
    b.write(0xFD00,0);b.write(0xFD02,0);b.write(0xFD01,0x18);
    m.debugAdvanceCycles(4);
    assert(m.screen().pixels[0]==0xFF00FF00u);
    b.write(0xFD94,0);b.write(0xFD95,0x30);
    m.debugAdvanceCycles(4);
    assert(m.screen().pixels[160]==0xFF00FF00u); // old address until vblank
    m.debugAdvanceCycles(103*4);
    assert(m.debugVideoStatus().completedFrames==1);
    m.debugAdvanceCycles(4);
    assert(m.screen().pixels[0]==0xFFFF0000u); // new address next frame
    std::filesystem::remove_all(dir);
    std::cout<<"CP09 2bpp / flip / DISPADR latch PASS\n";
}
