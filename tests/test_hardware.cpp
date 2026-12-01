#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void writeBytes(const fs::path& name,const std::vector<uint8_t>& bytes){
    std::ofstream f(name,std::ios::binary);
    f.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    assert(f.good());
}
int main(){
    const auto base=fs::temp_directory_path()/("cipherlynx_hw_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(base);
    try{
        std::vector<uint8_t> bios(512,0xEA);
        bios[0x1FC]=0x00;bios[0x1FD]=0x02;bios[0x1FE]=0x00;bios[0x1FF]=0x03;
        // Four banks of interest: 256 blocks x 512 bytes, plus 256 x 256 bank1.
        std::vector<uint8_t> body(256*512+256*256);
        for(unsigned page=0;page<256;++page) for(unsigned off=0;off<512;++off)
            body[page*512+off]=static_cast<uint8_t>((page*17+off)&255);
        for(unsigned page=0;page<256;++page)for(unsigned off=0;off<256;++off)
            body[256*512+page*256+off]=static_cast<uint8_t>((page+off+0x33)&255);
        std::vector<uint8_t> lnx(64,0);
        lnx[0]='L';lnx[1]='Y';lnx[2]='N';lnx[3]='X';
        lnx[4]=0;lnx[5]=2;lnx[6]=0;lnx[7]=1;lnx[8]=1;
        lnx.insert(lnx.end(),body.begin(),body.end());
        writeBytes(base/"bios.img",bios);writeBytes(base/"cart.lnx",lnx);
        Machine m;assert(m.loadBios(base/"bios.img").ok);
        assert(m.loadCartridge(base/"cart.lnx").ok);
        auto& bus=m.debugBus();
        assert(bus.read(0xFC88)==0x01); // Suzy revision (critical BIOS boot probe)
        bus.write(0xFC88,0x00);
        assert(bus.read(0xFC88)==0x01); // read-only revision
        // Enable cartridge address data output (IODIR bit1), clock byte $83 MSB first.
        bus.write(0xFD8A,0x02);
        auto select=[&](uint8_t block){
            for(int i=7;i>=0;--i){
                bus.write(0xFD8B,static_cast<uint8_t>(((block>>i)&1)<<1));
                bus.write(0xFD87,0x01);bus.write(0xFD87,0x00);
            }
            assert(m.debugPort().block()==block);
            assert(m.debugPort().offset()==0);
        };
        select(0x83);
        assert(bus.read(0xFCB2)==body[0x83*512]);
        assert(bus.read(0xFCB2)==body[0x83*512+1]);
        assert(bus.read(0xFCB3)==body[256*512+0x83*256+2]);
        assert(m.debugPort().offset()==3);
        for(unsigned i=0;i<510;++i)bus.read(0xFCB2);
        assert(bus.read(0xFCB2)==body[0x83*512+(513%512)]);
        // MAPCTL should expose RAM under overlays without changing port state.
        const auto before=m.debugPort().offset();
        bus.write(0xFFF9,0x01);bus.write(0xFCB2,0x99);
        assert(bus.read(0xFCB2)==0x99 && m.debugPort().offset()==before);
        bus.write(0xFFF9,0);
        // Memory mapper isn't the cartridge: never write image bytes by bus write.
        bus.write(0xFCB2,0x22);
        assert(m.debugPort().offset()==before+1);
        select(0x83);
        assert(bus.read(0xFCB2)==body[0x83*512]);
        m.reset();assert(m.debugPort().block()==0 && m.debugPort().offset()==0);
        assert(m.cartridgeLoaded()&&m.biosLoaded());
        // Independent Mikey timers: 4 nominal CPU cycles per microsecond.
        bus.write(0xFD04,0x02); // Timer1 backup 2
        bus.write(0xFD06,0x02); // initial countdown 2
        bus.write(0xFD05,0x98); // irq + reload + count + source 1us
        m.debugBus().pokeRam(0x0200,0xEA);
        m.debugBus().pokeRam(0x0201,0xEA);
        assert(bus.read(0xFD06)==2 && bus.read(0xFD80)==0);
        // Advance directly; explicit clock rates allow deterministic unit testing.
        Mikey timer;timer.reset();timer.write(4,2);timer.write(6,2);timer.write(5,0x98);
        timer.advanceCpuCycles(11);assert(timer.read(6)==0 && timer.pending==0);
        timer.advanceCpuCycles(1);assert(timer.read(6)==2 && timer.pending==0x02);
        assert(timer.read(7)&0x08);
        timer.write(0x80,0x02);assert(timer.read(0x81)==0);
        timer.write(5,0xD8);assert((timer.read(7)&0x08)==0);
        timer.advanceCpuCycles(12);assert(timer.read(0x80)==0x02);
        timer.write(0x81,0x40);assert(timer.read(0x80)==0x42);
        timer.write(0x80,0xFF);assert(timer.read(0x81)==0);
        // One shot countdown cannot re-trigger after done.
        timer.reset();timer.write(6,1);timer.write(5,0x88);
        timer.advanceCpuCycles(100);assert(timer.read(7)&0x08);
        assert(timer.read(6)==0);
        timer.write(0x80,0xFF);timer.advanceCpuCycles(100);
        assert(timer.read(0x80)==0);
        // Linked timer 2 ticks only when timer 0 underflows.
        timer.reset();timer.write(0,0);timer.write(2,0);timer.write(1,0x18);
        timer.write(8,0);timer.write(10,1);timer.write(9,0x9F);
        timer.advanceCpuCycles(4);assert(timer.read(10)==0);
        timer.advanceCpuCycles(4);assert(timer.read(0x81)==0x04);
        // Passive display scanout: high nibble is the left pixel, and palette
        // comes from Mikey Green / BlueRed registers regardless of MAPCTL.
        m.reset();assert(!m.debugCapture4bpp());
        bus.write(0xFD92,0x0D); // display DMA enabled, 4bpp mode
        bus.write(0xFD94,0x00);bus.write(0xFD95,0x20);
        bus.write(0xFDA1,0x0F);bus.write(0xFDB1,0x00); // green
        bus.write(0xFDA2,0x00);bus.write(0xFDB2,0x0F); // red
        bus.pokeRam(0x2000,0x12);
        assert(m.debugCapture4bpp());
        assert(m.screen().pixels[0]==0xFF00FF00u);
        assert(m.screen().pixels[1]==0xFFFF0000u);
        bus.write(0xFFF9,0x02); // Mikey CPU registers hidden, DMA sees RAM.
        assert(m.debugCapture4bpp());
        assert(m.screen().pixels[0]==0xFF00FF00u);
        bus.write(0xFFF9,0);
        // Live CPU I-flag cleared: IRQ delivered through $FFFE vector.
        m.reset();bus.pokeRam(0x0200,0x58); // CLI
        bus.pokeRam(0x0201,0xEA);bus.pokeRam(0x0300,0xEA);
        m.debugStep();assert((m.cpu().p&0x04)==0);
        bus.write(0xFD81,0x02);
        // vector into BIOS may be 0xEAEA; we validate stack and I flag, not PC.
        auto oldSp=m.cpu().sp;
        m.debugStep();assert(m.cpu().sp==oldSp); // CLI defers through following NOP
        m.debugStep();assert(m.cpu().sp==static_cast<uint8_t>(oldSp-3));
        assert((m.cpu().p&4)!=0);
        fs::remove_all(base);
        std::cout<<"CP03 PASS: cartridge streaming, timers/IRQs, passive LCD 4bpp scanout\n";
        return 0;
    }catch(...){fs::remove_all(base);throw;}
}
