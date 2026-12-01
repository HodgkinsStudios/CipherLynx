#include "../src/core/CipherLynxCore.hpp"
#include "cipherlynx/core_api.h"
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void word(MemoryBus& b,uint16_t a,uint16_t v){b.write(a,static_cast<uint8_t>(v));b.write(a+1,static_cast<uint8_t>(v>>8));}
static void ramword(MemoryBus& b,uint16_t a,uint16_t v){b.pokeRam(a,static_cast<uint8_t>(v));b.pokeRam(a+1,static_cast<uint8_t>(v>>8));}
int main(){
    auto dir=fs::temp_directory_path()/("cipher_cp05_scheduler_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try{
        std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
        {std::ofstream file(dir/"bios.img",std::ios::binary);file.write((char*)bios.data(),bios.size());}
        Machine m;assert(m.loadBios(dir/"bios.img").ok);
        auto& bus=m.debugBus();
        // LCD is gated by timer0 HBLANK. Each line snapshots RAM and live palette.
        bus.write(0xFD92,0x0D);
        bus.write(0xFD94,0);bus.write(0xFD95,0x20);
        bus.write(0xFDA1,0x0F);bus.write(0xFDB1,0); // green pen1
        bus.write(0xFDA2,0);bus.write(0xFDB2,0x0F); // red pen2
        bus.pokeRam(0x2000,0x12);bus.pokeRam(0x2000+80,0x21);
        assert(m.debugVideoStatus().capturedLines==0);
        m.debugAdvanceCycles(500);
        assert(m.debugVideoStatus().capturedLines==0); // timer 0 disabled
        bus.write(0xFD00,0);bus.write(0xFD02,0);bus.write(0xFD01,0x18);
        m.debugAdvanceCycles(4);
        assert(m.debugVideoStatus().capturedLines==1 && m.debugVideoStatus().currentLine==1);
        assert(m.screen().pixels[0]==0xFF00FF00u);
        assert(m.screen().pixels[1]==0xFFFF0000u);
        // RAM and palette mutate between scanlines, but prior line stays frozen.
        bus.write(0xFDA1,0x00);bus.write(0xFDB1,0xF0); // blue pen1
        m.debugAdvanceCycles(4);
        assert(m.screen().pixels[160]==0xFFFF0000u);
        assert(m.screen().pixels[161]==0xFF0000FFu);
        assert(m.screen().pixels[0]==0xFF00FF00u);
        // DMA sees physical RAM even when CPU overlays are enabled.
        bus.write(0xFFF9,0x0F);
        for(unsigned line=2;line<102;++line)bus.pokeRam(static_cast<uint16_t>(0x2000+80*line),0x11);
        m.debugAdvanceCycles(100*4);
        assert(m.debugVideoStatus().capturedLines==102);
        assert(m.debugVideoStatus().completedFrames==1);
        assert(m.debugVideoStatus().currentLine==0);
        assert(m.screen().pixels[160*101]==0xFF0000FFu);
        bus.write(0xFFF9,0);
        // Disabled display cannot generate new lines and resets scan position.
        bus.write(0xFD92,0);m.debugAdvanceCycles(4);
        assert(m.debugVideoStatus().capturedLines==102 && m.debugVideoStatus().currentLine==0);
        // Suzy transfers may arm with no CPU bus request. No implicit paint.
        m.reset();word(bus,0xFC08,0x4000);word(bus,0xFC10,0x3000);
        bus.pokeRam(0x3000,0xC4);bus.pokeRam(0x3001,0x90);bus.pokeRam(0x3002,0);
        ramword(bus,0x3003,0);ramword(bus,0x3005,0x3200);
        ramword(bus,0x3007,0);ramword(bus,0x3009,0);
        ramword(bus,0x300B,0x0100);ramword(bus,0x300D,0x0100);
        for(unsigned i=0;i<8;++i)bus.pokeRam(0x300F+i,static_cast<uint8_t>((2*i<<4)|(2*i+1)));
        bus.pokeRam(0x3200,2);bus.pokeRam(0x3201,0x10);bus.pokeRam(0x3202,0); // literal two pixel line
        bus.pokeRam(0x0200,0xEA);bus.pokeRam(0x0201,0xEA);
        bus.write(0xFC91,1);
        assert(m.debugDmaStatus().armed && !m.debugDmaStatus().active);
        const auto beforePc=m.cpu().pc;
        m.debugAdvanceCycles(16);
        assert(bus.peekRam(0x4000)==0);
        bus.write(0xFC90,1);m.debugAdvanceCycles(16);
        assert(bus.peekRam(0x4000)==0); // still no CPUSLEEP
        bus.write(0xFD90,0);bus.write(0xFD91,0); // CPUSLEEP is triggered by write even if zero
        m.debugAdvanceCycles(1); // bus grant is dispatched on the next time quantum
        // CPUSLEEP bus grant must block CPU instructions while active.
        assert(m.debugDmaStatus().active && m.debugDmaStatus().cpuSleeping);
        assert(bus.peekRam(0x4000)==0); // CP08: no writes at DMA dispatch
        m.debugAdvanceCycles(44);
        assert(bus.peekRam(0x4000)==0x10); // first byte becomes visible mid-DMA
        assert(m.debugDmaStatus().cpuSleeping);
        assert(m.debugStep()>0 && m.cpu().pc==beforePc);
        unsigned safety=0;
        while(m.debugDmaStatus().cpuSleeping && safety++<10000)m.debugStep();
        assert(safety<10000);
        assert(!m.debugDmaStatus().armed && m.debugDmaStatus().completed==1);
        assert(m.cpu().pc==beforePc);
        assert(m.debugStep()>0 && m.cpu().pc==beforePc+1);
        // Reset also cancels a DMA request.
        bus.write(0xFC91,1);bus.write(0xFD90,0);bus.write(0xFD91,0);m.reset();
        assert(m.debugDmaStatus().completed==0 && !m.debugDmaStatus().active);
        fs::remove_all(dir);
        std::cout<<"CP05 PASS: timer-driven line snapshots, DMA under overlays, Suzy sleep and bus-grant\n";
    }catch(...){fs::remove_all(dir);throw;}
}
