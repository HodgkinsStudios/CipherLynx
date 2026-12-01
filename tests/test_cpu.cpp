#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void writeBytes(const fs::path& p,const std::vector<uint8_t>& v){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(v.data()),static_cast<std::streamsize>(v.size()));assert(f.good());}
int main(){
    auto dir=fs::temp_directory_path()/ ("lynx_cpu_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try {
        std::vector<uint8_t> image(512,0xEA);
        image[0x1FA]=0x00;image[0x1FB]=0x04; // NMI vector $0400
        image[0x1FC]=0x00;image[0x1FD]=0x02; // RESET $0200
        image[0x1FE]=0x00;image[0x1FF]=0x03; // IRQ $0300
        writeBytes(dir/"bios.img",image);
        Machine m;m.debugEnableWaitStop(true);m.setLynxII(false); assert(m.loadBios(dir/"bios.img").ok);
        auto& b=m.debugBus();
        assert(m.cpu().pc==0x0200);
        assert(b.read(0xFE00)==0xEA);
        b.write(0xFE00,0x14);assert(b.read(0xFE00)==0xEA);
        b.write(0xFC21,0x34);assert(b.read(0xFC21)==0x34);
        assert(b.peekRam(0xFC21)==0);
        b.write(0xFD42,0x56);assert(b.read(0xFD42)==0x56);
        b.write(0xFFF9,0x0F);
        assert(b.read(0xFFF9)==0x0F);
        b.write(0xFC21,0xFE);b.write(0xFD42,0xCD);b.write(0xFE00,0xBE);
        assert(b.read(0xFC21)==0xFE&&b.read(0xFD42)==0xCD&&b.read(0xFE00)==0xBE);
        b.write(0xFFFC,0x22);assert(b.read(0xFFFC)==0x22);
        b.write(0xFFF9,0);assert(b.read(0xFFFC)==0&&b.read(0xFE00)==0xEA);
        m.input().set(Button::Up,true);m.input().set(Button::A,true);
        m.input().set(Button::Pause,true);
        assert(b.read(0xFCB0)==0x81 && b.read(0xFCB1)==0x07);
        b.write(0xFFF9,0x01);assert(b.read(0xFCB0)==0);
        b.write(0xFFF9,0x00);m.input().clear();
        // Execute a small 65C02 program with stack, branches, RMW, decimal mode and CMOS ops.
        std::vector<uint8_t> code={
            0xA9,0x10,         // 0200 LDA #$10
            0x85,0x20,         // 0202 STA $20
            0xA2,0x03,         // 0204 LDX #$03
            0xE6,0x20,         // 0206 INC $20
            0xCA,              // 0208 DEX
            0xD0,0xFB,         // 0209 BNE $0206
            0xA5,0x20,         // 020B LDA $20 => 0x13
            0x48,              // 020D PHA
            0x64,0x20,         // 020E STZ $20
            0x68,              // 0210 PLA => 0x13
            0x20,0x21,0x02,    // 0211 JSR $0221
            0x80,0x02,         // 0214 BRA $0218
            0xA9,0xFF,         // 0216 skipped
            0x85,0x21,         // 0218 STA $21 => 0x14
            0xF8,              // 021A SED
            0xA9,0x29,         // 021B LDA #$29
            0x18,              // 021D CLC
            0x69,0x13,         // 021E ADC #$13 -> 0x42 decimal
            0xDB,              // 0220 STP
            0x1A,              // 0221 INC A
            0x60               // 0222 RTS
        };
        for(size_t i=0;i<code.size();++i)b.pokeRam(static_cast<uint16_t>(0x200+i),code[i]);
        unsigned executed=0;
        while(!m.cpu().stopped && executed<100){assert(m.debugStep()>0);++executed;}
        assert(m.cpu().stopped&&executed<100);
        assert(b.read(0x20)==0&&b.read(0x21)==0x14);
        assert(m.cpu().a==0x42 && (m.cpu().p&8));
        assert(m.cpu().ticks>0&&m.cpu().sp==0xFD);
        assert(m.debugStep()==0);
        m.reset();assert(m.cpu().pc==0x0200 && !m.cpu().stopped && b.mapctl()==0);
        // 65C02 zero-page indirect: LDA ($40), indexed indirect with page wrap.
        b.pokeRam(0x40,0x34);b.pokeRam(0x41,0x12);b.pokeRam(0x1234,0xBC);
        b.pokeRam(0x200,0xB2);b.pokeRam(0x201,0x40);
        assert(m.debugStep()==5&&m.cpu().a==0xBC);
        // Branch across page boundary: BNE $01FF from $0200 has page penalty.
        m.reset();b.pokeRam(0x200,0xD0);b.pokeRam(0x201,0xFD);
        assert(m.debugStep()==4&&m.cpu().pc==0x01FF);
        // CMOS BIT immediate does not alter N/V.
        m.reset();b.pokeRam(0x200,0xA9);b.pokeRam(0x201,0x00);m.debugStep();
        b.pokeRam(0x202,0x89);b.pokeRam(0x203,0x80);
        assert(m.debugStep()==2&&(m.cpu().p&2) && !(m.cpu().p&0x80));
        // All possible opcode bytes must advance nominal time; otherwise
        // diagnostics can falsely stall on an unimplemented instruction.
        for(unsigned op=0;op<256;++op){
            m.reset();
            b.pokeRam(0x0200,static_cast<uint8_t>(op));
            b.pokeRam(0x0201,0);b.pokeRam(0x0202,0);
            assert(m.debugStep()>0);
        }
        fs::remove_all(dir);
        std::cout<<"CP02 PASS: MAPCTL overlays, vectors, interpreted CPU, stack/branches, CMOS, decimal ADC\n";
        return 0;
    } catch(...) {fs::remove_all(dir);throw;}
}
