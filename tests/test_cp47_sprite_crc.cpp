// Semantic workloads independently reconstructed from drhelius/lynx-tests
// sprites2, sprites3 and sprites5, and shared/sprite-runner.inc (MIT).
// Only video/collision CRCs are checked; this does not run the original ROMs
// or verify their measured timing windows.
#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <cstdio>
using namespace cipherlynx;
namespace {
void reg(MemoryBus& b,unsigned a,unsigned v){b.write(a,v);b.write(a+1,v>>8);}
void ram(MemoryBus& b,unsigned a,unsigned v){b.pokeRam(a,v);b.pokeRam(a+1,v>>8);}
uint8_t crc(uint8_t c,uint8_t v){c^=v;for(int i=0;i<8;++i)c=uint8_t((c<<1)^((c&128)?7:0));return c;}
struct Case {const char* name;unsigned c0,c1,coll,x,y,h,v,stretch,tilt,offset,sys,dep,video,collision;std::vector<uint8_t> data;bool alpine=false;unsigned chain=1;};
}
int main(int argc,char**){
    namespace fs=std::filesystem;auto path=fs::temp_directory_path()/("cl_cp47_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".img");
    std::array<uint8_t,512> bios{};{std::ofstream f(path,std::ios::binary);f.write((char*)bios.data(),bios.size());}
    std::vector<Case> cases;
    const unsigned typeV[]={0xcf,0xcf,0xf9,0xf9,0xb7,0xb7,0xc3,0xb7};
    const unsigned typeC[]={0xaa,0x4b,0xd2,0xc5,0xc5,0x4b,0xd2,0xd2};
    const char* typeN[]={"background","backnoncoll","boundary-shadow","boundary","normal","noncoll","xor","shadow"};
    for(unsigned i=0;i<8;++i)cases.push_back({typeN[i],0xc0|i,0x10,5,0,0,0x100,0x6600,0,0,0,0,23,typeV[i],typeC[i],{7,0x78,0x3f,0x9f,0xef,0x10,0,0}});
    const unsigned zoomV[]={0x50,0x99,0x69,0x36,0x21,0x4d,0x14,0x55};
    const char* zoomN[]={"zoom-half","zoom-16x8","stretch-half","stretch-negative","tilt-half","tilt-positive","tilt-negative","stretch-tilt"};
    const unsigned x[]={76,72,68,68,72,72,72,68},h[]={0x80,0x1000,0x800,0xf00,0x800,0x800,0x800,0x800},v[]={0x80,0x800,0x800,0x800,0x800,0x800,0x800,0x800};
    const unsigned s[]={0,0,0x80,0xff00,0,0,0,0x100},t[]={0,0,0,0,0x80,0x100,0xff00,0x100};
    std::vector<uint8_t> half;for(unsigned row=0;row<16;++row){half.push_back(10);for(unsigned col=0;col<9;++col)half.push_back(((row+col*2)&15)*16+((row+col*2+1)&15));}half.push_back(0);
    for(unsigned i=0;i<8;++i)cases.push_back({zoomN[i],0xc1,i<2?0x90u:i<4?0xa0u:0xb0u,0,x[i],47,h[i],v[i],s[i],t[i],0,0x20,27,zoomV[i],0x4b,i==0?half:std::vector<uint8_t>{2,0x22,0}});
    std::vector<uint8_t> long1{22};long1.insert(long1.end(),20,0xff);long1.insert(long1.end(),2,0);std::vector<uint8_t> four{13};four.insert(four.end(),12,0x11);four.push_back(0);
    const std::vector<uint8_t> one{4,0xff,0xff,0,0};
    cases.push_back({"align-1-x0",1,0x90,0,0,0,0x100,0x6600,0,0,0,0x20,23,0x1b,0x4b,one});
    cases.push_back({"align-1-x1",1,0x90,0,1,0,0x100,0x6600,0,0,0,0x20,23,0x4b,0x4b,one});
    cases.push_back({"align-4-x1",0xc1,0x90,0,1,0,0x100,0x6600,0,0,0,0x20,23,0x8d,0x4b,four});
    cases.push_back({"clip-right",1,0x90,0,159,0,0x100,0x6600,0,0,0,0x20,23,0x78,0x4b,long1});
    cases.push_back({"clip-left",0x21,0x90,0,0,0,0x100,0x6600,0,0,0,0x20,23,0x17,0x4b,long1});
    cases.push_back({"superclip",1,0x90,0,160,0,0x100,0x6600,0,0,0,0x20,23,0x28,0x4b,long1});
    cases.push_back({"vertical-down",1,0x90,0,0,101,0x100,0x400,0,0,0,0x20,23,0xc0,0x4b,one});
    cases.push_back({"alpine-flip",0x25,0x90,0,163,0,0xff,0x300,0,0,0x7f,0x20,23,0x4e,0x4b,{2,0xa8,0},true});
    // Additional semantic vectors from sprites1 and sprites4. The display
    // DMA test checks the final pixels only; bus-contention timing is not certified.
    if(argc>1){
        cases.clear();
        const unsigned byteCounts[]={21,41,61,81},fullCrc[]={0xdb,0xd8,0xde,0xdb};
        for(unsigned i=0;i<4;++i){std::vector<uint8_t> data{uint8_t(byteCounts[i]+1)};data.insert(data.end(),byteCounts[i],i==3?0x11:0xff);data.push_back(0);
            cases.push_back({"literal-full",(i<<6)|1,0x90,0,0,0,0x100,0x6600,0,0,0,0x20,23,fullCrc[i],0x4b,data});
            if(i==0||i==3)cases.push_back({"literal-small",(i<<6)|1,0x90,0,0,0,0x20,0x6600,0,0,0,0x20,23,0x78,0x4b,data});}
        cases.push_back({"expand-8",0xc1,0x90,0,0,0,0x800,0x6600,0,0,0,0x20,23,0xc5,0x4b,{2,0x22,0}});
        cases.push_back({"expand-64",0xc1,0x90,0,0,0,0x4000,0x6600,0,0,0,0x20,23,0x99,0x4b,{2,0x22,0}});
        const std::vector<uint8_t> rle64{7,0x78,0xbc,0x5e,0x2f,0x10,0,0};
        // Construct the four sixteen-pen literal packets rather than copying
        // the assembler's byte stream.
        std::vector<uint8_t> packed{37};unsigned bit=0;auto bits=[&](unsigned val,unsigned n){for(unsigned i=n;i>0;--i){if(bit%8==0)packed.push_back(0);packed.back()|=((val>>(i-1))&1)<<(7-bit%8);++bit;}};
        for(unsigned i=0;i<4;++i){bits(31,5);for(unsigned j=0;j<16;++j)bits(1,4);}bits(0,5);while(packed.size()<37)packed.push_back(0);packed.push_back(0);
        cases.push_back({"packed-rle-32",0xc1,0x10,5,0,0,0x100,0x6600,0,0,0,0x20,23,0x4b,0x4b,{4,0x78,0xbc,0x40,0}});
        cases.push_back({"packed-rle-64",0xc1,0x10,5,0,0,0x100,0x6600,0,0,0,0x20,23,0xf9,0x4b,rle64});
        cases.push_back({"packed-literal-64",0xc1,0x10,5,0,0,0x100,0x6600,0,0,0,0x20,23,0xf9,0x4b,packed});
        cases.push_back({"packed-E",0xc0,0x10,5,0,0,0x100,0x6600,0,0,0,0,23,0x1e,0x4b,{7,0x7f,0x3f,0x9f,0xcf,0xe0,0,0}});
        cases.push_back({"packed-XOR-F",0xc6,0x10,5,0,0,0x100,0x6600,0,0,0,0,23,0xcf,0x8b,{7,0x7f,0xbf,0xdf,0xef,0xf0,0,0}});
        cases.push_back({"chain-2",0xc1,0x10,5,0,0,0x100,0x100,0,0,0,0x20,23,0x36,0x4b,rle64,false,2});
        cases.push_back({"chain-4",0xc1,0x10,5,0,0,0x100,0x100,0,0,0,0x20,23,0xd8,0x4b,rle64,false,4});
        cases.push_back({"expand-24",0xc1,0x90,5,0,0,0x1800,0x6600,0,0,0,0x20,23,0xbb,0x4b,{2,0x22,0}});
    }
    unsigned failures=0;
    for(bool scheduled:{false,true})for(const auto& c:cases){
        Machine m;assert(m.loadBios(path).ok);auto& b=m.debugBus();
        reg(b,0xfc08,0x9000);reg(b,0xfc0a,0xd000);reg(b,0xfc10,0x3000);reg(b,0xfc24,c.dep);reg(b,0xfc28,c.offset);reg(b,0xfc2a,0);b.write(0xfc83,0xf3);b.write(0xfc92,c.sys);
        for(unsigned i=0;i<0x1fe8;++i){b.pokeRam(0x9000+i,0xa5);b.pokeRam(0xd000+i,0x5a);}
        b.pokeRam(0x3000,c.c0);b.pokeRam(0x3001,c.c1);b.pokeRam(0x3002,c.coll);ram(b,0x3003,0);ram(b,0x3005,0x3500);ram(b,0x3007,c.x);ram(b,0x3009,c.y);ram(b,0x300b,c.h);ram(b,0x300d,c.v);
        unsigned p=0x300f;if((c.c1&0x30)>=0x20){ram(b,p,c.stretch);p+=2;}if((c.c1&0x30)==0x30){ram(b,p,c.tilt);p+=2;}
        for(unsigned i=0;i<8;++i)b.pokeRam(p+i,2*i*16+2*i+1);
        b.pokeRam(0x3000+c.dep,0);if(c.alpine){b.pokeRam(p,5);b.pokeRam(0x904f,0);}
        for(unsigned n=1;n<c.chain;++n){unsigned next=0x3000+n*0x40,prev=next-0x40;for(unsigned i=0;i<=c.dep;++i)b.pokeRam(next+i,b.peekRam(0x3000+i));ram(b,prev+3,next);ram(b,next+3,0);ram(b,next+9,n);}
        for(unsigned i=0;i<c.data.size();++i)b.pokeRam(0x3500+i,c.data[i]);
        if(scheduled){b.write(0xfc91,1);b.write(0xfc90,1);b.write(0xfd90,0);b.write(0xfd91,0);m.debugAdvanceCycles(1000000);assert(m.debugDmaStatus().completed==1);}else assert(m.debugRenderSprites().supported);
        uint8_t vc=0,cc=0;for(unsigned i=0;i<0x1fe8;++i){vc=crc(vc,b.peekRam(0x9000+i));cc=crc(cc,b.peekRam(0xd000+i));}cc=crc(cc,b.peekRam(0x3000+c.dep));
        bool pass=vc==c.video&&cc==c.collision;failures+=!pass;std::printf("%s %s %02X/%02X expected %02X/%02X %s\n",scheduled?"DMA":"direct",c.name,vc,cc,c.video,c.collision,pass?"PASS":"FAIL");
    }
    fs::remove(path);return failures?1:0;
}
