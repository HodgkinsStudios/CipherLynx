#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <chrono>
using namespace cipherlynx;
namespace fs=std::filesystem;
static void put(const fs::path& path, const std::vector<uint8_t>& bytes) {
    std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(bytes.data()), bytes.size()); assert(f.good());
}
int main() {
    auto dir=fs::temp_directory_path()/("cipherlynx_test_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    try {
        const auto bios=dir/"testboot.img";
        const auto bad=dir/"badboot.img";
        const auto rom=dir/"game.lnx";
        const auto raw=dir/"game.lyx";
        const auto saved=dir/"data"/"lynxboot.img";
        put(bios,std::vector<uint8_t>(512,0xEA));
        put(bad,std::vector<uint8_t>(511,0));
        std::vector<uint8_t> lnx(64+1024,0x00);
        lnx[0]='L';lnx[1]='Y';lnx[2]='N';lnx[3]='X';lnx[4]=0x00;lnx[5]=0x04;lnx[8]=1;
        lnx[10]='T';lnx[11]='E';lnx[12]='S';lnx[13]='T';lnx[58]=2;
        lnx[64]=0xAD;
        put(rom,lnx); put(raw,std::vector<uint8_t>(1024,0xCC));
        Machine m;
        assert(m.frame()==ExecutionStatus::NoBios);
        assert(!m.loadCartridge(rom).ok);
        assert(!m.loadBios(bad).ok);
        assert(persistBootRom(bios,saved).ok);
        assert(fs::file_size(saved)==512);
        assert(!persistBootRom(bad,saved).ok && fs::file_size(saved)==512);
        assert(m.loadBios(saved).ok && m.biosLoaded());
        assert(m.frame()==ExecutionStatus::NoCartridge);
        assert(m.loadCartridge(rom).ok && m.cartridgeLoaded());
        assert(m.cartridge().header().hasLnxHeader);
        assert(m.cartridge().header().name=="TEST");
        assert(m.cartridge().header().pageSize0==1024);
        assert(m.cartridge().header().rotation==2);
        assert(m.cartridge().bytes().size()==1024 && m.cartridge().bytes()[0]==0xAD);
        assert(m.frame()==ExecutionStatus::Rendered);
        m.input().set(Button::Up,true); assert(m.input().get(Button::Up));
        m.reset(); assert(!m.input().get(Button::Up) && m.cartridgeLoaded());
        assert(m.loadCartridge(raw).ok);
        assert(!m.cartridge().header().hasLnxHeader);
        assert(m.cartridge().bytes().size()==1024);
        auto invalid=dir/"invalid.lnx";put(invalid,std::vector<uint8_t>{'L','Y','N','X'});
        assert(!m.loadCartridge(invalid).ok && m.cartridgeLoaded());
        assert(!m.cartridge().header().hasLnxHeader); // previous successful cartridge preserved
        std::cout << "CP01 PASS: BIOS size/guard/install, LNX parse, raw cartridge, reset/input, preservation, experimental bounded-frame core\n";
        fs::remove_all(dir); return 0;
    } catch (...) { fs::remove_all(dir); throw; }
}
