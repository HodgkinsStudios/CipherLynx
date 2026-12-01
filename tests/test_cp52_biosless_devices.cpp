#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
int main(){
    namespace fs=std::filesystem;
    const auto dir=fs::temp_directory_path()/("cl_cp52_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    // Program starts with CLI and a loop. IRQ handler increments a RAM
    // byte, acknowledges Timer 6 and returns; no ROM code or vector needed.
    std::vector<uint8_t> app={0x80,8,0x20,0,0,12,'B','S','9','3',
        0x58,0xea,0x4c,0x01,0x20,0xe6,0x40,0xa9,0x40,0x8d,0x80,0xfd};
    // Append RTI to complete the handler.
    app.push_back(0x40); app[5]=13;
    {std::ofstream f(dir/"app.bll",std::ios::binary);f.write(reinterpret_cast<const char*>(app.data()),app.size());assert(f.good());}
    for(bool ii:{false,true}){
        Machine m;m.setLynxII(ii);assert(m.loadCartridge(dir/"app.bll").ok);auto& b=m.debugBus();
        assert(!m.biosLoaded()&&m.lynxII()==ii);
        auto word=[&](uint16_t a,uint16_t v){b.write(a,uint8_t(v));b.write(a+1,uint8_t(v>>8));};
        word(0xfffe,0x2005);
        b.write(0xfd19,0x8f); // one-shot Timer 6, selector 7
        for(unsigned i=0;i<2000 && b.peekRam(0x40)==0;++i)assert(m.debugStep());
        assert(b.peekRam(0x40)==1 && m.debugMikey().timerUnderflows[6]==1);
        for(unsigned i=0;i<12;++i)assert(m.debugStep());
        assert(!(m.debugMikey().pending&0x40));
        assert(m.cpu().pc>=0x2001 && m.cpu().pc<=0x2004);
        // Draw a legal literal 4-bpp row with a trailing padding pen
        // using the scheduled sprite DMA path, not only the debug renderer.
        word(0xfc08,0x4000);word(0xfc10,0x3000);
        b.pokeRam(0x3000,0xc4);b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,0);
        word(0x3003,0);word(0x3005,0x3200);word(0x3007,0);word(0x3009,0);
        word(0x300b,0x100);word(0x300d,0x100);
        for(unsigned i=0;i<8;++i)b.pokeRam(0x300f+i,uint8_t((2*i<<4)|(2*i+1)));
        b.pokeRam(0x3200,2);b.pokeRam(0x3201,0x10);b.pokeRam(0x3202,0);
        b.write(0xfc90,1);b.write(0xfc91,1);b.write(0xfd90,0);b.write(0xfd91,0);
        for(unsigned i=0;i<10000 && !m.debugDmaStatus().completed;++i)assert(m.debugStep());
        assert(m.debugDmaStatus().completed==1 && b.peekRam(0x4000)==0x10);
        assert(m.frame()==ExecutionStatus::Rendered);
        m.reset();assert(m.cpu().pc==0x2000 && b.peekRam(0x40)==0 && !m.debugDmaStatus().completed);
    }
    fs::remove_all(dir);
    std::cout<<"CP52 BIOS-free IRQ vector, timer, scheduled Suzy DMA and reset on both models PASS\n";
}
