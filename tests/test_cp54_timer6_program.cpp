#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace cipherlynx;
int main(){
    namespace fs=std::filesystem;
    const auto dir=fs::temp_directory_path()/ ("cl_cp54_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    // Standalone 65C02 software: install a RAM IRQ vector, start an isolated
    // one-shot Timer 6, enable IRQ, wait for its handler, then signal success.
    // No game code, host-side timer setup or host-side interrupt injection.
    std::vector<uint8_t> code={
        0x78,                    // SEI
        0xa9,0x0c,0x8d,0xf9,0xff, // MAPCTL: writable ROM/vector RAM
        0xa9,0,0x85,0x40,0x85,0x41,
        0xa9,0,0x8d,0xfe,0xff,0xa9,0x21,0x8d,0xff,0xff,
        0xa9,0x40,0x8d,0x80,0xfd, // clear old Timer 6 pending
        0xa9,3,0x8d,0x18,0xfd,0x8d,0x1a,0xfd, // backup/count
        0xa9,0x8f,0x8d,0x19,0xfd, // one-shot, IRQ, count enabled, selector 7
        0x58                     // CLI
    };
    const auto wait=uint16_t(0x2000+code.size());
    code.insert(code.end(),{0xa5,0x40,0xf0,0xfc,0x78,0xa9,0x5a,0x85,0x41});
    const auto done=uint16_t(0x2000+code.size());
    code.insert(code.end(),{0x4c,uint8_t(done),uint8_t(done>>8)});
    code.resize(0x100,0xea);
    code.insert(code.end(),{0x48,0xe6,0x40,0xa9,0x40,0x8d,0x80,0xfd,0x68,0x40}); // IRQ at 2100
    std::vector<uint8_t> bll={0x80,8,0x20,0,uint8_t(code.size()>>8),uint8_t(code.size()),'B','S','9','3'};
    bll.insert(bll.end(),code.begin(),code.end());
    {std::ofstream f(dir/"timeout.bll",std::ios::binary);f.write(reinterpret_cast<const char*>(bll.data()),bll.size());assert(f.good());}
    // Synthetic firmware only exercises the loaded-ROM mapping path. This is
    // not an Atari BIOS, and no firmware code is executed by the RAM program.
    std::array<uint8_t,512> dummy{}; dummy.fill(0xea);dummy[0x1fc]=0;dummy[0x1fd]=0xfe;
    {std::ofstream f(dir/"synthetic.img",std::ios::binary);f.write(reinterpret_cast<const char*>(dummy.data()),dummy.size());assert(f.good());}
    for(bool model:{false,true}){
        uint64_t reference=0;
        for(bool firmware:{false,true}){
            Machine m;m.setLynxII(model);if(firmware)assert(m.loadBios(dir/"synthetic.img").ok);
            assert(m.loadCartridge(dir/"timeout.bll").ok);
            for(unsigned reset=0;reset<2;++reset){
                auto& b=m.debugBus();bool visitedWait=false;
                while(m.debugMasterTicks()<16384 && b.peekRam(0x41)!=0x5a){
                    visitedWait|=m.cpu().pc==wait;assert(m.debugStep());
                }
                assert(visitedWait && b.peekRam(0x41)==0x5a && b.peekRam(0x40)==1);
                assert(m.debugMasterTicks()>=8192 && m.debugMasterTicks()<9000);
                assert(m.debugMikey().timerUnderflows[6]==1 && !(m.debugMikey().pending&0x40));
                assert(m.cpu().fallbackOpcodes==0 && !m.cpu().stopped);
                if(reference)assert(m.debugMasterTicks()==reference);else reference=m.debugMasterTicks();
                // One shot must not fire again after software acknowledges it.
                while(m.debugMasterTicks()<16384)assert(m.debugStep());
                assert(b.peekRam(0x40)==1 && m.debugMikey().timerUnderflows[6]==1 && m.cpu().pc==done);
                m.reset();assert(b.peekRam(0x40)==0 && b.peekRam(0x41)==0);
            }
        }
    }
    fs::remove_all(dir);
    std::cout<<"CP54 self-contained 65C02 Timer 6 timeout and IRQ wake, both models and ROM mappings PASS\n";
}
