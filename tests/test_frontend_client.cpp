#include "../src/frontend/CoreClient.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
#include <chrono>
int main(){
    cipherlynx::Machine m;
    assert(!m.biosLoaded() && !m.cartridgeLoaded());
    assert(!m.loadCartridge("does-not-exist.lnx").ok);
    m.input().set(cipherlynx::Button::Up,true);
    m.syncInput();
    m.setPaused(true);assert(m.paused());
    m.setPaused(false);assert(!m.paused());
    m.reset();assert(!m.input().get(cipherlynx::Button::Up));
    assert(!cipherlynx::persistedBootRomPath().empty());
    // CP52: the same ABI adapter used by the native GUI can run BS93
    // and reset it without a persisted firmware image.
    auto dir=std::filesystem::temp_directory_path()/("cl_frontend_bll_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(dir);
    const std::array<uint8_t,13> program={0x80,8,0x20,0,0,3,'B','S','9','3',0x4c,0x00,0x20};
    {std::ofstream f(dir/"demo.bll",std::ios::binary);f.write(reinterpret_cast<const char*>(program.data()),program.size());assert(f.good());}
    assert(!m.frame());assert(m.loadCartridge(dir/"demo.bll").ok);
    assert(m.cartridgeLoaded()&&!m.biosLoaded()&&m.frame());
    m.reset();assert(m.frame());
    std::array<uint32_t,CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT> pixels{};assert(m.copyFrame(pixels));
    std::filesystem::remove_all(dir);
    std::cout<<"CP52 PASS: standalone frontend client, BIOS-free BS93 startup and reset\n";
}
