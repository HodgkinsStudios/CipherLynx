#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <fstream>
#include <chrono>
using namespace cipherlynx;
int main(){
 namespace fs=std::filesystem;auto dir=fs::temp_directory_path()/("cl_cp50_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directories(dir);
 auto save=[&](const char* name,const std::vector<uint8_t>& v){std::ofstream f(dir/name,std::ios::binary);f.write((const char*)v.data(),v.size());};
 // RAM code installs an IRQ vector, writes a RAM marker, and loops.
 std::vector<uint8_t> code={0xa9,0x34,0x8d,0xfe,0xff,0xa9,0x12,0x8d,0xff,0xff,0xa9,0x42,0x85,0x40,0x4c,0x0e,0x20};
 std::vector<uint8_t> bll={0x80,8,0x20,0,0,uint8_t(code.size()),'B','S','9','3'};bll.insert(bll.end(),code.begin(),code.end());save("app.bll",bll);save("raw.lyx",std::vector<uint8_t>(1024,0));
 Machine m;assert(m.frame()==ExecutionStatus::NoBios);assert(!m.loadCartridge(dir/"raw.lyx").ok);assert(!m.cartridgeLoaded());
 assert(m.loadCartridge(dir/"app.bll").ok);assert(!m.biosLoaded()&&m.cartridgeLoaded());assert(m.cpu().pc==0x2000);assert(m.debugBus().mapctl()==12);
 assert(m.frame()==ExecutionStatus::Rendered);assert(m.debugBus().read(0xfffe)==0x34&&m.debugBus().read(0xffff)==0x12);assert(m.debugBus().peekRam(0x40)==0x42);
 assert(m.debugRenderSprites().supported);assert(!m.loadCartridge(dir/"raw.lyx").ok);assert(m.cartridge().header().homebrew);m.reset();assert(m.cpu().pc==0x2000&&m.debugBus().peekRam(0x40)==0);assert(m.frame()==ExecutionStatus::Rendered);
 bll[5]=0;save("bad.bll",bll);assert(!m.loadCartridge(dir/"bad.bll").ok);assert(m.cartridge().header().homebrew);
 fs::remove_all(dir);
}
