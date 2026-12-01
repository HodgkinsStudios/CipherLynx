#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace cipherlynx;
int main(){
    const auto dir=fs::temp_directory_path()/("cipherlynx_cp07_waitirq_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try{
        std::array<uint8_t,512> rom{};rom.fill(0xEA);
        rom[0x1FC]=0x00;rom[0x1FD]=0x02; // reset $0200
        rom[0x1FE]=0x00;rom[0x1FF]=0x03; // IRQ vector $0300
        {std::ofstream f(dir/"testbios.img",std::ios::binary);f.write(reinterpret_cast<const char*>(rom.data()),rom.size());}
        Machine m;m.debugEnableWaitStop(true);assert(m.loadBios(dir/"testbios.img").ok);auto& b=m.debugBus();
        b.pokeRam(0x0200,0x58); // CLI
        b.pokeRam(0x0201,0xCB); // WAI
        b.pokeRam(0x0202,0xEA); // NOP (not executed before IRQ)
        b.pokeRam(0x0300,0xEA); // IRQ handler first instruction
        assert(m.debugStep()>0 && (m.cpu().p&4)==0);
        assert(m.debugStep()>0 && m.cpu().waiting && m.cpu().pc==0x0202);
        // A waiting CPU MUST NOT freeze peripherals. Timer0 IRQ is delayed
        // until ticks accrue; it then vectors through BIOS $FFFE/$FFFF.
        b.write(0xFD00,0);b.write(0xFD02,0);b.write(0xFD01,0x98);
        assert(m.debugStep()==4 && m.cpu().waiting);
        assert((m.debugMikey().pending&1)!=0);
        const auto beforeSp=m.cpu().sp;
        const auto cycles=m.debugStep();
        assert(cycles>=9 && !m.cpu().waiting && m.cpu().pc==0x0301);
        assert(m.cpu().sp==static_cast<uint8_t>(beforeSp-3));
        // STP, unlike WAI, halts diagnostic stepping.
        m.reset();b.pokeRam(0x0200,0xDB);
        assert(m.debugStep()>0 && m.cpu().stopped);
        assert(m.debugStep()==0);
        fs::remove_all(dir);
        std::cout<<"CP07 WAI clock and IRQ vector PASS\n";
    }catch(...){fs::remove_all(dir);throw;}
}
