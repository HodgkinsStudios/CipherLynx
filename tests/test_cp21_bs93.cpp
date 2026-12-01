#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <fstream>
#include <chrono>
using namespace cipherlynx;
int main(){
 namespace fs=std::filesystem;auto dir=fs::temp_directory_path()/ ("cl_bll_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directories(dir);
 auto save=[&](const char* name,const std::vector<uint8_t>& v){std::ofstream f(dir/name,std::ios::binary);f.write((const char*)v.data(),v.size());};
 save("bios.img",std::vector<uint8_t>(512,0xea));Machine m;assert(m.loadBios(dir/"bios.img").ok);
 std::vector<uint8_t> image={0x80,8,0x20,0,0,5,'B','S','9','3',0xa9,0x37,0x85,0x40,0xea};
 save("app.bll",image);assert(m.loadCartridge(dir/"app.bll").ok);assert(m.cpu().pc==0x2000);assert(m.debugBus().read(0xfcb2)==0xff);m.debugStep();m.debugStep();assert(m.debugBus().peekRam(0x40)==0x37);m.reset();assert(m.cpu().pc==0x2000 && m.debugBus().peekRam(0x40)==0);
 image[5]=15;save("total.o",image);assert(m.loadCartridge(dir/"total.o").ok);
 image[2]=0xff;image[3]=0xfe;save("wrap.o",image);assert(!m.loadCartridge(dir/"wrap.o").ok);m.reset();assert(m.cpu().pc==0x2000);
 image[2]=0x20;image[3]=0;image[5]=0;save("bad.o",image);assert(!m.loadCartridge(dir/"bad.o").ok);
 fs::remove_all(dir);
}
