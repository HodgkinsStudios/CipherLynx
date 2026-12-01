#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>
using namespace cipherlynx;
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("lynx_cp34_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir); auto path=dir/"cart.lnx";
    std::vector<uint8_t> image(64+2*(512+256)*256,0);
    image[0]='L';image[1]='Y';image[2]='N';image[3]='X';image[5]=2;image[7]=1;image[8]=1;image[59]=1;
    const unsigned starts[]={64,64+512*256,64+(512+256)*256,64+(512+256+512)*256};
    for(unsigned i=0;i<4;i++){
        const unsigned page=(i&1)?256:512;
        for(unsigned block=0;block<256;block++)for(unsigned off=0;off<page;off++)
            image[starts[i]+block*page+off]=uint8_t((i*43+block*3+off)&255);
    }
    auto write=[&](){std::ofstream f(path,std::ios::binary);f.write((char*)image.data(),image.size());};
    write();Cartridge cart;assert(cart.load(path).ok);
    CartridgePort port;port.connect(&cart);port.configureCartridge();port.reset();
    auto select=[&](unsigned block,bool high){for(int i=7;i>=0;i--){port.writeData(uint8_t(((block>>i)&1)*2+(high?16:0)),0x12);port.writeControl(1);port.writeControl(0);}assert(port.block()==block && port.offset()==0);};
    select(17,false);assert(port.readBank(0)==51);assert(port.readBank(1)==95);
    port.writeData(0x10,0x12);assert(port.readBank(0)==139);assert(port.readBank(1)==183);
    select(17,true);for(unsigned i=0;i<256;i++)port.readBank(1);assert(port.readBank(1)==180);
    // Invalid metadata must not destroy the previously loaded cartridge.
    const auto original=cart.bytes();image[8]=2;write();assert(!cart.load(path).ok && cart.bytes()==original);
    image[8]=1;image[5]=3;write();assert(!cart.load(path).ok && cart.bytes()==original);
    image[5]=2;image[58]=3;write();auto r=cart.load(path);assert(r.ok && cart.header().rotation==0 && r.message.find("rotation")!=std::string::npos);
    image.resize(64+512*256);write();r=cart.load(path);assert(r.ok && r.message.find("shorter")!=std::string::npos);
    select(17,true);assert(port.readBank(0)==0xff && port.readBank(1)==0xff);
    // A normal cart never switches on AUDIN, even when the pin is high.
    image[59]=0;write();assert(cart.load(path).ok);select(17,true);assert(port.readBank(0)==51);
    fs::remove_all(dir);
}
