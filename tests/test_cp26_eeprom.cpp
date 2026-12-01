#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cstdlib>
using namespace cipherlynx;
int main(){
    const auto path=std::filesystem::temp_directory_path()/("cipherlynx_cp26_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(path);
#ifdef _WIN32
    _putenv_s("XDG_DATA_HOME",path.string().c_str());
#else
    setenv("XDG_DATA_HOME",path.string().c_str(),1);
#endif
    std::vector<uint8_t> rom(64+131072);rom[0]='L';rom[1]='Y';rom[2]='N';rom[3]='X';rom[5]=2;rom[8]=1;
    std::array<uint8_t,512> bios{};
    {std::ofstream f(path/"bios.img",std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(unsigned type=1;type<=5;++type)for(unsigned byteMode=0;byteMode<2;++byteMode){
        rom[60]=type|(byteMode?0x80:0);{std::ofstream f(path/"cart.lnx",std::ios::binary);f.write((char*)rom.data(),rom.size());}
        Machine m;assert(m.loadBios(path/"bios.img").ok);assert(m.loadCartridge(path/"cart.lnx").ok);auto& b=m.debugBus();
        const unsigned wb=byteMode?8:16,ab=type+9-(byteMode?3:4)+((type==2||type==4)?1:0),mask=(1u<<wb)-1;
        auto deselect=[&](){b.write(0xfd87,3);b.write(0xfd87,2);};
        auto select=[&](){deselect();for(int i=0;i<128;++i)b.write(0xfcb2,0);};
        auto clocks=[&](){for(int i=0;i<4;++i)b.write(0xfcb2,0);};
        auto send=[&](unsigned data,unsigned n){b.write(0xfd8a,0x1a);for(int i=int(n)-1;i>=0;--i){b.write(0xfd8b,((data>>i)&1)?0x10:0);clocks();}};
        auto command=[&](unsigned op,unsigned addr){select();send((1u<<(ab+2))|(op<<ab)|addr,ab+3);};
        auto wait=[&](){deselect();select();b.write(0xfd8a,0x0a);assert(!(b.read(0xfd8b)&0x10));m.debugAdvanceMasterTicks(79999);assert(!(b.read(0xfd8b)&0x10));m.debugAdvanceMasterTicks(1);assert(b.read(0xfd8b)&0x10);deselect();};
        auto read=[&](unsigned addr,unsigned words=1){command(2,addr);b.write(0xfd8a,0x0a);assert(!(b.read(0xfd8b)&0x10));uint32_t data=0;for(unsigned i=0;i<wb*words;++i){clocks();data=(data<<1)|((b.read(0xfd8b)>>4)&1);}deselect();return data;};
        assert(read(7)==mask);
        command(1,7);send(0x4321,wb);deselect();assert(read(7)==mask); // power-up protected
        command(0,3u<<(ab-2));deselect(); // EWEN
        command(1,7);send(0xa65a,wb);wait();assert(read(7)==(0xa65a&mask));
        command(1,8);send(0x31b3,wb);wait();assert(read(8)==(0x31b3&mask));if(byteMode)assert(read(7,2)==(((0xa65a&mask)<<wb)|(0x31b3&mask)));
        m.reset();assert(read(7)==(0xa65a&mask));
        command(3,7);deselect();assert(read(7)==(0xa65a&mask)); // reset clears EWEN
        command(0,3u<<(ab-2));deselect();command(3,7);wait();assert(read(7)==mask);
        command(0,1u<<(ab-2));send(0x1234,wb);wait();assert(read(7)==(0x1234&mask));assert(read(17)==(0x1234&mask));
        command(0,2u<<(ab-2));wait();assert(read(7)==mask);assert(read(17)==mask);
        b.write(0xfd87,3);b.read(0xfcb2);b.write(0xfcb3,0);assert(m.debugPort().offset()==0);b.write(0xfd87,2);
        assert(b.read(0xfcb3)==0xff);assert(m.debugPort().offset()==1);
    }
    std::filesystem::remove_all(path);std::cout<<"CP26 Microwire 93C46-86 (8/16 bit), serial pins, protection, read/write/erase/busy PASS\n";
}
