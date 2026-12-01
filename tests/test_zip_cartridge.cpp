#include "CipherLynxCore.hpp"
#include "cipherlynx/core_api.h"
#include <zlib.h>
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace cipherlynx;
namespace fs=std::filesystem;
using Bytes=std::vector<uint8_t>;
static void w16(Bytes& v,uint16_t n){v.push_back(static_cast<uint8_t>(n));v.push_back(static_cast<uint8_t>(n>>8));}
static void w32(Bytes& v,uint32_t n){w16(v,static_cast<uint16_t>(n));w16(v,static_cast<uint16_t>(n>>16));}
static void write(const fs::path& p,const Bytes& b){std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());assert(f.good());}
struct File {std::string name;Bytes bytes;uint16_t method=0;bool descriptor=false;};
static Bytes deflateRaw(const Bytes& source){
    z_stream s{};assert(deflateInit2(&s,Z_DEFAULT_COMPRESSION,Z_DEFLATED,-MAX_WBITS,8,Z_DEFAULT_STRATEGY)==Z_OK);
    Bytes b(compressBound(static_cast<uLong>(source.size()))+64);
    s.next_in=const_cast<Bytef*>(source.data());s.avail_in=source.size();
    s.next_out=b.data();s.avail_out=b.size();
    assert(deflate(&s,Z_FINISH)==Z_STREAM_END);b.resize(s.total_out);deflateEnd(&s);return b;
}
static Bytes archive(const std::vector<File>& files){
    Bytes out,central;
    for (const auto& f:files){
        Bytes compressed=f.method==8?deflateRaw(f.bytes):f.bytes;
        const auto checksum=crc32(0L,f.bytes.data(),f.bytes.size());
        const auto offset=static_cast<uint32_t>(out.size());
        const uint16_t flags=f.descriptor?8:0;
        w32(out,0x04034b50);w16(out,20);w16(out,flags);w16(out,f.method);
        w16(out,0);w16(out,0);w32(out,f.descriptor?0:checksum);
        w32(out,f.descriptor?0:compressed.size());w32(out,f.descriptor?0:f.bytes.size());
        w16(out,f.name.size());w16(out,0);
        out.insert(out.end(),f.name.begin(),f.name.end());
        out.insert(out.end(),compressed.begin(),compressed.end());
        if(f.descriptor){w32(out,0x08074b50);w32(out,checksum);w32(out,compressed.size());w32(out,f.bytes.size());}
        w32(central,0x02014b50);w16(central,20);w16(central,20);w16(central,flags);w16(central,f.method);
        w16(central,0);w16(central,0);w32(central,checksum);w32(central,compressed.size());w32(central,f.bytes.size());
        w16(central,f.name.size());w16(central,0);w16(central,0);w16(central,0);w16(central,0);w32(central,0);w32(central,offset);
        central.insert(central.end(),f.name.begin(),f.name.end());
    }
    const auto centralOffset=static_cast<uint32_t>(out.size());
    out.insert(out.end(),central.begin(),central.end());
    w32(out,0x06054b50);w16(out,0);w16(out,0);w16(out,files.size());w16(out,files.size());
    w32(out,central.size());w32(out,centralOffset);w16(out,0);
    return out;
}
static Bytes cartridge(){
    Bytes b(64+8192,0x42);
    std::fill_n(b.begin(),64,0);
    b[0]='L';b[1]='Y';b[2]='N';b[3]='X';b[4]=0; b[5]=4; b[8]=1;
    b[10]='Z';b[11]='I';b[12]='P';b[13]='T';b[14]='E';b[15]='S';b[16]='T';
    b[17]=0; b[64]=0x5a;return b;
}
int main(){
    const auto root=fs::temp_directory_path()/ ("cipherlynx_zip_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const auto boot=root/"boot.img";write(boot,Bytes(512,0xEA));
    const auto rom=root/"cart.lnx";const auto romBytes=cartridge();write(rom,romBytes);
    const auto zip=root/"cart.ZIP";
    try {
        Machine m;assert(m.loadBios(boot).ok);assert(m.loadCartridge(rom).ok);
        const auto originalBytes=m.cartridge().bytes();
        assert(originalBytes.size()==8192 && originalBytes[0]==0x5a);
        for (const auto method:{0,8}){
            write(zip,archive({{"__MACOSX/._cart.LNX",Bytes{1,2},0},
                                {"folder/NICE.LNX",romBytes,static_cast<uint16_t>(method),method==8},
                                {"README.txt",Bytes{1,2,3},0}}));
            const auto result=m.loadCartridge(zip);
            assert(result.ok);
            assert(result.message.find("folder/NICE.LNX")!=std::string::npos);
            assert(m.cartridge().header().hasLnxHeader && m.cartridge().header().name=="ZIPTEST");
            assert(m.cartridge().bytes()==originalBytes);
            assert(m.cartridge().source()==zip);
            assert(!fs::exists(root/"folder")); // No filesystem extraction.
        }
        // UTF-8 filenames must compare as byte sequences, including signed char bytes.
        write(zip,archive({{"caf\xC3\xA9.LNX",romBytes,8}}));
        assert(m.loadCartridge(zip).ok && m.cartridge().bytes()==originalBytes);
        // Raw format in ZIP, case insensitive extension, stored and deflated.
        for (unsigned method : {0u,8u}) {
            const Bytes content(1234,0xD5);
            write(zip,archive({{"cartridges/example.LyX",content,static_cast<uint16_t>(method)}}));
            assert(m.loadCartridge(zip).ok);
            assert(!m.cartridge().header().hasLnxHeader && m.cartridge().bytes()==content);
        }
        const auto lastGood=m.cartridge().bytes();
        const auto rejectPreserves=[&](const Bytes& input,const char* expected){
            write(zip,input);const auto r=m.loadCartridge(zip);
            assert(!r.ok);
            assert(r.message.find(expected)!=std::string::npos);
            assert(m.cartridge().bytes()==lastGood && m.cartridgeLoaded());
        };
        rejectPreserves(archive({{"README.txt",Bytes{1},0}}),"no supported Lynx");
        rejectPreserves(archive({{"a.lnx",romBytes,0},{"b.LYX",Bytes(16,0xFF),0}}),"multiple Lynx");
        {auto bad=archive({{"game.lnx",romBytes,0}});bad[31]^=0x01;rejectPreserves(bad,"filename differs");}
        {auto bad=archive({{"game.lnx",romBytes,0}});bad[30+8+1]^=0x01;rejectPreserves(bad,"CRC-32 mismatch");}
        {auto bad=archive({{"game.lnx",romBytes,0}});bad[30+8+romBytes.size()-1]^=0x01;rejectPreserves(bad,"CRC-32 mismatch");}
        {auto bad=archive({{"game.lnx",romBytes,8}});bad[bad.size()-1]^=0x01;rejectPreserves(bad,"central directory");}
        {auto bad=archive({{"game.lnx",romBytes,8}});bad.resize(bad.size()-12);rejectPreserves(bad,"central directory");}
        {auto bad=archive({{"game.lnx",romBytes,8}}); // Central uncompressed size exceeds 16 MiB.
         const std::size_t central=bad.size()-22-46-8;
         bad[central+24]=0xff;bad[central+25]=0xff;bad[central+26]=0xff;bad[central+27]=0x01;
         rejectPreserves(bad,"16 MiB");}
        {auto bad=archive({{"game.lnx",romBytes,0}});bad[0]=0;rejectPreserves(bad,"local file header");}
        {auto bad=archive({{"game.lnx",romBytes,0}}); // Encrypted bit in central flags.
         const std::size_t central=bad.size()-22-46-8;bad[central+8]=1;
         rejectPreserves(bad,"Encrypted");}
        {auto bad=archive({{"game.lnx",romBytes,0}}); // Unsupported compression.
         const std::size_t central=bad.size()-22-46-8;bad[central+10]=99;
         rejectPreserves(bad,"unsupported compression");}
        rejectPreserves(Bytes{'N','O','T','Z','I','P'},"truncated");
        // C ABI: public clients load ZIP paths without a new ABI function.
        cl_machine* handle=cl_machine_create();assert(handle);
        char err[512]{};
        assert(cl_machine_load_bios(handle,boot.string().c_str(),err,sizeof(err))==CL_OK);
        write(zip,archive({{"game.lnx",romBytes,8,true}}));
        assert(cl_machine_load_cartridge(handle,zip.string().c_str(),err,sizeof(err))==CL_OK);
        assert(cl_machine_has_cartridge(handle));
        assert(std::string(err).find("game.lnx")!=std::string::npos);
        cl_machine_destroy(handle);
        // CP52: public C clients can run an archived RAM executable without
        // firmware; archive extensions do not determine the boot protocol.
        const Bytes app={0x80,8,0x20,0,0,7,'B','S','9','3',0xa9,0x53,0x85,0x40,0x4c,0x04,0x20};
        handle=cl_machine_create();assert(handle && !cl_machine_has_bios(handle));
        assert(cl_machine_frame(handle)==CL_FRAME_NO_BIOS);
        for(auto method:{0u,8u}){
            write(zip,archive({{"nested/DEMO.BLL",app,static_cast<uint16_t>(method),method==8}}));
            assert(cl_machine_load_cartridge(handle,zip.string().c_str(),err,sizeof(err))==CL_OK);
            assert(cl_machine_has_cartridge(handle) && !cl_machine_has_bios(handle));
            assert(cl_machine_frame(handle)==CL_FRAME_READY && cl_machine_debug_peek_ram(handle,0x40)==0x53);
            cl_machine_reset(handle);
            assert(cl_machine_debug_peek_ram(handle,0x40)==0);
            assert(cl_machine_frame(handle)==CL_FRAME_READY);
        }
        write(zip,archive({{"game.lnx",romBytes,8,true}}));
        assert(cl_machine_load_cartridge(handle,zip.string().c_str(),err,sizeof(err))==CL_ERROR);
        assert(cl_machine_has_cartridge(handle) && !cl_machine_has_bios(handle));
        assert(cl_machine_frame(handle)==CL_FRAME_READY);
        auto badApp=app;badApp[5]=0;
        write(zip,archive({{"bad.bll",badApp,8,true}}));
        assert(cl_machine_load_cartridge(handle,zip.string().c_str(),err,sizeof(err))==CL_ERROR);
        assert(cl_machine_frame(handle)==CL_FRAME_READY);
        cl_machine_destroy(handle);
        fs::remove_all(root);
        std::puts("CP16 PASS: ZIP store/deflate/data-descriptors, raw+LNX, guards/CRC, C ABI, transactional failures");
    } catch (...) {fs::remove_all(root);throw;}
}
