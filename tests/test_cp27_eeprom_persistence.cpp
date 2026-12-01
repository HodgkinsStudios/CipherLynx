#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cstdlib>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void select(MemoryBus& b){b.write(0xfd87,3);b.write(0xfd87,2);for(int i=0;i<128;++i)b.write(0xfcb2,0);}
static void deselect(MemoryBus& b){b.write(0xfd87,3);b.write(0xfd87,2);}
static void clock(MemoryBus& b){for(int i=0;i<4;++i)b.write(0xfcb2,0);}
static void send(MemoryBus& b,unsigned value,unsigned bits){b.write(0xfd8a,0x1a);for(int i=int(bits)-1;i>=0;--i){b.write(0xfd8b,((value>>i)&1)?16:0);clock(b);}}
static uint16_t read(MemoryBus& b,unsigned addr){select(b);send(b,0x180|addr,9);b.write(0xfd8a,0x0a);uint16_t v=0;for(int i=0;i<16;++i){clock(b);v=(v<<1)|((b.read(0xfd8b)>>4)&1);}deselect(b);return v;}
static void write(Machine& m,unsigned addr,unsigned value){auto& b=m.debugBus();select(b);send(b,0x130,9);deselect(b);select(b);send(b,0x140|addr,9);send(b,value,16);deselect(b);m.debugAdvanceMasterTicks(80000);}
int main(){
    auto dir=fs::temp_directory_path()/("cipherlynx_cp27_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directories(dir);
#ifdef _WIN32
    _putenv_s("XDG_DATA_HOME",dir.string().c_str());
#else
    setenv("XDG_DATA_HOME",dir.string().c_str(),1);
#endif
    std::array<uint8_t,512> bios{};std::vector<uint8_t> rom(64+131072);rom[0]='L';rom[1]='Y';rom[2]='N';rom[3]='X';rom[5]=2;rom[8]=1;rom[60]=1;
    {std::ofstream f(dir/"bios.img",std::ios::binary);f.write((char*)bios.data(),bios.size());}
    {std::ofstream f(dir/"first.lnx",std::ios::binary);f.write((char*)rom.data(),rom.size());}
    fs::copy_file(dir/"first.lnx",dir/"renamed.lnx");
    fs::path save;
    {Machine m;assert(m.loadBios(dir/"bios.img").ok);assert(m.loadCartridge(dir/"first.lnx").ok);assert(read(m.debugBus(),6)==0xffff);
     write(m,6,0x9876);assert(read(m.debugBus(),6)==0x9876);save=m.debugPort().eepromSavePath();assert(!m.debugPort().eepromSaveError());assert(fs::file_size(save)==128);}
    {Machine m;assert(m.loadBios(dir/"bios.img").ok);assert(m.loadCartridge(dir/"renamed.lnx").ok);assert(m.debugPort().eepromSavePath()==save);assert(read(m.debugBus(),6)==0x9876);write(m,6,0x1234);}
    // Bad/truncated save must not be silently overwritten by gameplay.
    {std::ofstream out(save,std::ios::binary|std::ios::trunc);out.put('!');}
    {Machine m;assert(m.loadBios(dir/"bios.img").ok);auto result=m.loadCartridge(dir/"first.lnx");assert(result.ok && result.message.find("Warning")!=std::string::npos);assert(m.debugPort().eepromSaveError());assert(read(m.debugBus(),6)==0xffff);write(m,6,0x5555);assert(read(m.debugBus(),6)==0x5555);assert(fs::file_size(save)==1);}
    fs::remove_all(dir);std::cout<<"CP27 EEPROM persistence, rename identity, restart and corrupt-save protection PASS\n";
}
