#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
using namespace cipherlynx;
static void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
static void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
int main(){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp40_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    for(bool scheduled:{false,true})for(unsigned type=0;type<8;type++)for(unsigned variant=0;variant<3;++variant){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x4000);reg(b,0xfc0a,0x8000);reg(b,0xfc10,0x3000);reg(b,0xfc24,0x30);
        b.pokeRam(0x3000,0xc0|type);b.pokeRam(0x3001,0x90);b.pokeRam(0x3002,variant==2?0x20:0);
        ram(b,0x3003,0);ram(b,0x3005,0x3200);ram(b,0x3007,variant==1?200:0);ram(b,0x3009,0);ram(b,0x300b,0x100);ram(b,0x300d,0x100);
        for(unsigned i=0;i<8;++i){b.pokeRam(0x300f+i,2*i*16+2*i+1);b.pokeRam(0x4000+i,0xaa);b.pokeRam(0x8000+i,0xbb);b.pokeRam(0x3201+i,2*i*16+2*i+1);}
        b.pokeRam(0x3200,10);b.pokeRam(0x3209,0);b.pokeRam(0x320a,0);b.pokeRam(0x3030,0xad);b.write(0xfc91,5);
        if(scheduled){b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(2000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);
        const bool detects=type==2||type==3||type==4||type==6||type==7;
        for(unsigned pen=0;pen<16;pen++){
            bool visible=(pen!=0||type<=1)&&!((type==2||type==3)&&pen==15)&&variant!=1;
            bool writes=type!=1&&type!=5&&variant==0&&(pen!=0||type==0)&&!((type==0||type==2||type==6||type==7)&&pen==14);
            unsigned video=b.peekRam(0x4000+pen/2),coll=b.peekRam(0x8000+pen/2);video=pen&1?video&15:video>>4;coll=pen&1?coll&15:coll>>4;
            assert(video==(visible?(type==6?10^pen:pen):10));assert(coll==(writes?0:11));
        }
        assert(b.peekRam(0x3030)==(detects&&variant!=2?(variant==1?0x80:11):(variant==1?0xad:0x2d)));
    }
    fs::remove(path);
}
