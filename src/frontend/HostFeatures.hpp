#pragma once
#include "cipherlynx/core_api.h"
#include <zlib.h>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <unistd.h>
namespace lynxui {
namespace fs=std::filesystem;
using Bytes=std::vector<uint8_t>;
inline Bytes read(const fs::path& p,size_t limit=64*1024*1024){
    std::error_code ec; auto n=fs::file_size(p,ec); if(ec||!n||n>limit)return {};
    Bytes b(static_cast<size_t>(n));std::ifstream f(p,std::ios::binary);if(!f.read(reinterpret_cast<char*>(b.data()),b.size()))return {};return b;
}
inline bool atomicWrite(const fs::path& p,const Bytes& b){
    std::error_code ec;fs::create_directories(p.parent_path(),ec);if(ec)return false;
    std::string tmp=p.string()+".tmp-XXXXXX";int fd=mkstemp(tmp.data());if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");bool ok=false;if(f){bool written=fwrite(b.data(),1,b.size(),f)==b.size();bool flushed=fflush(f)==0;bool closed=fclose(f)==0;ok=written&&flushed&&closed;}else close(fd);
    if(ok){fs::rename(tmp,p,ec);ok=!ec;}if(!ok)fs::remove(tmp,ec);return ok;
}
inline bool atomicText(const fs::path& p,const std::string& t){return atomicWrite(p,Bytes(t.begin(),t.end()));}
inline fs::path dataRoot(){const char* d=getenv("XDG_DATA_HOME");const char* h=getenv("HOME");return (d&&*d?fs::path(d):h&&*h?fs::path(h)/".local/share":fs::path("."))/"HodgkinsStudios/CipherLynx";}
inline std::string hex(unsigned x,int width){std::ostringstream o;o<<std::hex<<std::uppercase<<std::setw(width)<<std::setfill('0')<<x;return o.str();}
inline std::string safe(std::string s){for(char& c:s)if(!std::isalnum(static_cast<unsigned char>(c))&&c!='-'&&c!='_')c='_';if(s.size()>96)s.resize(96);return s.empty()?"LYNX":s;}
inline std::string identity(const fs::path& p){auto b=read(p);if(b.empty())return {};return safe(p.stem().string())+"-"+hex(::crc32(0,b.data(),b.size()),8);}
inline Bytes snapshot(cl_machine* h){thread_local Bytes scratch(4*1024*1024);size_t got=cl_machine_save_state(h,scratch.data(),scratch.size());if(!got)return {};return Bytes(scratch.begin(),scratch.begin()+got);}
inline bool restore(cl_machine* h,const Bytes& b,std::string& err){char e[512]{};bool ok=!b.empty()&&(cl_machine_load_state(h,b.data(),b.size(),e,sizeof e)==CL_OK);err=ok?"":*e?e:"Invalid or missing state";return ok;}
inline void put32(Bytes& b,uint32_t v){for(int i=0;i<4;++i)b.push_back(v>>(8*i));}
inline uint32_t get32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
struct HistoryEntry {Bytes state;size_t raw=0,cursor=0;std::vector<int16_t> pcm;};
class History {
    std::deque<HistoryEntry> q;size_t bytes=0;static constexpr size_t limit=64*1024*1024;
    static size_t cost(const HistoryEntry& e){return e.state.size()+e.pcm.size()*2+sizeof e;}
public:
    size_t size()const{return q.size();}void clear(){q.clear();bytes=0;}
    void push(cl_machine* h,const std::vector<int16_t>& pcm,size_t cursor){auto raw=snapshot(h);if(raw.empty())return;HistoryEntry e;e.raw=raw.size();e.cursor=cursor;e.pcm=pcm;uLongf cap=compressBound(raw.size());e.state.resize(cap);if(compress2(e.state.data(),&cap,raw.data(),raw.size(),1)!=Z_OK)return;e.state.resize(cap);e.state.shrink_to_fit();bytes+=cost(e);q.push_back(std::move(e));while(q.size()>600||bytes>limit){bytes-=cost(q.front());q.pop_front();}}
    bool pop(cl_machine* h,size_t& cursor,std::vector<int16_t>& pcm){if(q.size()<2)return false;auto& e=q[q.size()-2];Bytes raw(e.raw);uLongf n=e.raw;std::string error;if(uncompress(raw.data(),&n,e.state.data(),e.state.size())!=Z_OK||n!=e.raw||!restore(h,raw,error)){clear();return false;}pcm=q.back().pcm;for(size_t i=0,j=pcm.size()/2;i<j/2;++i){std::swap(pcm[2*i],pcm[2*(j-1-i)]);std::swap(pcm[2*i+1],pcm[2*(j-1-i)+1]);}cursor=e.cursor;bytes-=cost(q.back());q.pop_back();return true;}
};
struct Movie {Bytes start;std::vector<uint16_t> frames;};
inline Bytes encodeMovie(const Movie& m){Bytes b{'C','L','X','T','A','S','1',0};put32(b,m.start.size());put32(b,m.frames.size());b.insert(b.end(),m.start.begin(),m.start.end());for(auto v:m.frames){b.push_back(v);b.push_back(v>>8);}put32(b,::crc32(0,b.data(),b.size()));return b;}
inline bool decodeMovie(const Bytes& b,Movie& m){if(b.size()<20||std::string(reinterpret_cast<const char*>(b.data()),7)!="CLXTAS1")return false;auto n=get32(b.data()+8),f=get32(b.data()+12);if(!n||n>4*1024*1024||f>1000000||uint64_t(n)+uint64_t(f)*2+20!=b.size()||get32(b.data()+b.size()-4)!=::crc32(0,b.data(),b.size()-4))return false;Movie v;v.start.assign(b.begin()+16,b.begin()+16+n);for(size_t i=16+n;i<b.size()-4;i+=2){uint16_t x=b[i]|uint16_t(b[i+1])<<8;if(x&0xfe00)return false;v.frames.push_back(x);}m=std::move(v);return true;}
}
