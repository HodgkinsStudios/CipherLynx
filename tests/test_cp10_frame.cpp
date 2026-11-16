#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <array>
using namespace cipherlynx;
int main(){
    auto dir=std::filesystem::temp_directory_path()/
        ("cipherlynx_cp10_frame_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    std::array<uint8_t,512> bios{};bios.fill(0xEA);bios[0x1FC]=0;bios[0x1FD]=2;
    {std::ofstream f(dir/"bios.img",std::ios::binary);f.write((char*)bios.data(),bios.size());}
    std::array<uint8_t,256> cart{};
    {std::ofstream f(dir/"test.lyx",std::ios::binary);f.write((char*)cart.data(),cart.size());}
    Machine m;
    assert(m.loadBios(dir/"bios.img").ok);
    assert(m.loadCartridge(dir/"test.lyx").ok);
    auto& b=m.debugBus();
    // Configure a synthetic 105-line linked Mikey frame at 1 line per 4 clocks.
    b.write(0xFD92,0x0D);
    b.write(0xFD08,104);b.write(0xFD0A,104);b.write(0xFD09,0x1F);
    b.write(0xFD00,0);b.write(0xFD02,0);b.write(0xFD01,0x18);
    assert(m.frame()==ExecutionStatus::Rendered);
    assert(m.debugVideoStatus().completedFrames==1);
    assert(m.debugFrameSyncFallbacks()==0);
    assert(m.frame()==ExecutionStatus::Rendered);
    assert(m.debugVideoStatus().completedFrames==2);
    m.setPaused(true);assert(m.frame()==ExecutionStatus::Rendered);
    assert(m.debugVideoStatus().completedFrames==2);
    std::filesystem::remove_all(dir);
    std::cout<<"CP10 frame waits for linked Mikey frame and respects pause PASS\n";
}
