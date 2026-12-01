#include "../src/core/CipherLynxCore.hpp"
#include <charconv>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <set>
#include <fstream>
#include <string_view>
#include <limits>
#include <vector>
using namespace cipherlynx;
namespace {
struct Event {uint64_t tick;Button button;bool pressed;};
bool number(std::string_view text,uint64_t& value){
    if(text.empty())return false;
    auto r=std::from_chars(text.data(),text.data()+text.size(),value);
    return r.ec==std::errc{}&&r.ptr==text.data()+text.size();
}
bool readPlan(const char* path,uint64_t budget,std::vector<Event>& events){
    std::ifstream f(path);if(!f)return false;
    std::string line;uint64_t last=0;
    while(std::getline(f,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty()||line[0]=='#')continue;
        auto a=line.find(','),b=a==std::string::npos?a:line.find(',',a+1);
        if(a==std::string::npos||b==std::string::npos||events.size()>=100000)return false;
        uint64_t ms=0;std::string_view l(line);
        if(!number(l.substr(0,a),ms)||ms>std::numeric_limits<uint64_t>::max()/16000)return false;
        uint64_t tick=ms*16000;
        if(tick<last||tick>=budget)return false;
        auto name=l.substr(a+1,b-a-1),value=l.substr(b+1);if(value!="0"&&value!="1")return false;
        const char* names[]={"Up","Down","Left","Right","A","B","Option1","Option2","Pause"};
        unsigned button=0;while(button<kButtonCount&&name!=names[button])++button;
        if(button==kButtonCount)return false;
        events.push_back({tick,static_cast<Button>(button),value=="1"});last=tick;
    }
    return !f.bad();
}
bool readCaptures(std::string_view list,uint64_t budget,std::vector<uint64_t>& out){
    for(;;){
        const auto comma=list.find(',');uint64_t tick=0;
        if(!number(list.substr(0,comma),tick)||!tick||tick>budget||
           (!out.empty()&&tick<=out.back())||out.size()>=1000)return false;
        out.push_back(tick);
        if(comma==std::string_view::npos)break;
        list.remove_prefix(comma+1);
    }
    return out.back()==budget;
}
struct PcmStats {
    uint64_t samples=0,nonzero=0,absSum=0;
    unsigned peak=0;
    void drain(Machine& m){
        std::array<int16_t,2048> pcm{};
        for(;;){
            const auto frames=m.readStereo(pcm.data(),pcm.size()/2);
            if(!frames)break;
            for(std::size_t i=0;i<frames*2;++i){
                const auto magnitude=static_cast<unsigned>(std::abs(int(pcm[i])));
                ++samples;if(magnitude)++nonzero;
                peak=std::max(peak,magnitude);absSum+=magnitude;
            }
        }
    }
};
bool saveFrame(const std::string& path,const Machine& m){
    std::ofstream f(path,std::ios::binary);if(!f)return false;
    f<<"P6\n160 102\n255\n";
    for(auto px:m.screen().pixels){char b[3]={char(px>>16),char(px>>8),char(px)};f.write(b,3);}
    f.close();return bool(f);
}
}
int main(int argc,char**argv){
    if(argc<5){std::cerr<<"Usage: cipherlynx_rom_matrix_probe BIOS_OR_DASH ROM MASTER_TICKS OUTPUT.ppm [--experimental-lcd-contention] [--input-plan FILE] [--capture-ticks T1,T2,...] [--audio-stats]\n";return 2;}
    uint64_t budget=0;if(!number(argv[3],budget)||!budget)return 2;
    Machine m;std::vector<Event> events;bool havePlan=false,experimental=false,multi=false,audioStats=false;
    std::vector<uint64_t> captures;
    for(int i=5;i<argc;++i){
        std::string_view opt(argv[i]);
        if(opt=="--experimental-lcd-contention"&&!experimental){experimental=true;m.debugEnableLcdBusContention(true);}
        else if(opt=="--input-plan"&&!havePlan&&i+1<argc){havePlan=true;if(!readPlan(argv[++i],budget,events)){std::cerr<<"invalid input plan\n";return 2;}}
        else if(opt=="--capture-ticks"&&!multi&&i+1<argc){multi=true;if(!readCaptures(argv[++i],budget,captures)){std::cerr<<"invalid capture ticks\n";return 2;}}
        else if(opt=="--audio-stats"&&!audioStats)audioStats=true;
        else return 2;
    }
    if(!multi)captures.push_back(budget);
    if(std::string_view(argv[1])!="-"){auto bios=m.loadBios(argv[1]);if(!bios.ok){std::cerr<<"load_error "<<bios.message;return 3;}}
    auto cart=m.loadCartridge(argv[2]);
    if(!cart.ok){std::cerr<<"load_error "<<cart.message;return 3;}
    uint64_t steps=0,elapsed=0;bool stopped=false;std::size_t nextEvent=0;PcmStats pcm;
    for(const auto target:captures){
        while(!stopped&&elapsed<target){
            // External inputs become visible at the next instruction/scheduler edge.
            while(nextEvent<events.size()&&events[nextEvent].tick<=elapsed){const auto& e=events[nextEvent++];m.input().set(e.button,e.pressed);}
            unsigned n=m.debugStep();if(!n){stopped=true;break;}++steps;elapsed=m.debugMasterTicks();
            // Drain only in statistics mode. Legacy single-frame probes keep
            // their original buffer-occupancy metric and stdout contract.
            if(audioStats&&m.stereoAvailable()>=512)pcm.drain(m);
        }
        if(audioStats)pcm.drain(m);
        const auto v=m.debugVideoStatus();const auto d=m.debugDmaStatus();std::set<uint32_t> colors;for(auto px:m.screen().pixels)colors.insert(px);
        if(multi)std::cout<<target<<",";
        std::cout<<steps<<","<<elapsed<<","<<m.cpu().pc<<","<<stopped<<","<<v.completedFrames<<","<<d.completed<<","<<colors.size()<<","<<m.cpu().fallbackOpcodes<<","<<m.debugPort().strobes()<<","<<m.audioAvailable();
        if(audioStats)std::cout<<","<<pcm.samples<<","<<pcm.nonzero<<","<<pcm.peak<<","<<pcm.absSum;
        std::cout<<std::endl;
        const std::string output=multi?std::string(argv[4])+"_"+std::to_string(target)+".ppm":argv[4];
        if(!saveFrame(output,m))return 4;
    }
    return 0;
}
