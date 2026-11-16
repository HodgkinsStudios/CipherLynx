// CP08 private-input diagnostic. Outputs no ROM bytes; no BIOS/cartridge distributed.
#include "../src/core/CipherLynxCore.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <set>
#include <map>
#include <string>
#include <sstream>
using namespace cipherlynx;
int main(int argc,char** argv){
 if(argc<3){std::cerr<<"Usage: cipherlynx_boot_diagnostic <bios.img> <cart.lnx> [steps] [snapshot.ppm] [press_at_step hold_steps buttons]\n";return 2;}
 Machine m;if(!m.loadBios(argv[1]).ok||!m.loadCartridge(argv[2]).ok)return 3;
 uint64_t limit=argc>3?std::strtoull(argv[3],nullptr,10):500000;
 std::map<uint16_t,uint64_t> histogram;
 uint64_t biosSteps=0,ramSteps=0,cartStrobes=0,irq=0,stalled=0,nominalCycles=0;
 uint64_t pressAt=argc>5?std::strtoull(argv[5],nullptr,10):limit+1;
 uint64_t holdSteps=argc>6?std::strtoull(argv[6],nullptr,10):0;
 std::string buttons=argc>7?argv[7]:"";
 std::array<bool,kButtonCount> presses{};
 std::istringstream tokens(buttons);std::string token;
 while(std::getline(tokens,token,',')){
  for(unsigned b=0;b<kButtonCount;++b)if(token==buttonName(static_cast<Button>(b)))presses[b]=true;
 }

 for(uint64_t i=0;i<limit;++i){
  if(i==pressAt || (i>pressAt && i-pressAt==holdSteps)){
   for(unsigned b=0;b<kButtonCount;++b)if(presses[b])
    m.input().set(static_cast<Button>(b),i==pressAt);
  }
  uint16_t pc=m.cpu().pc;
  if(i>limit-50000)histogram[pc]++;
  if(pc>=0xFE00)++biosSteps;else ++ramSteps;
  auto before=m.debugPort().strobes();auto cy=m.debugStep();if(!cy){stalled++;break;}
  nominalCycles+=cy;
  cartStrobes+=(m.debugPort().strobes()-before);
  if(m.debugMikey().irqPending())irq++;
 }
 std::cout<<"steps="<<limit<<" BIOS-region steps="<<biosSteps<<" RAM-region steps="<<ramSteps
          <<" cart_strobes="<<cartStrobes<<" irq_observations="<<irq<<" stalled="<<stalled
          <<" nominal_cycles="<<nominalCycles<<" master_ticks_est="<<(nominalCycles*4)<<"\n";
 std::vector<std::pair<uint16_t,uint64_t>> top(histogram.begin(),histogram.end());
 std::sort(top.begin(),top.end(),[](auto a,auto b){return a.second>b.second;});
 std::cout<<"Unique PCs in last 50,000 steps: "<<histogram.size()<<"\n";
 std::cout<<"Hot PCs (last 50,000):\n";
 for(unsigned i=0;i<15 && i<top.size();++i)std::cout<<std::hex<<"$"<<top[i].first<<std::dec<<" "<<top[i].second<<"\n";
 const auto v=m.debugVideoStatus();const auto d=m.debugDmaStatus();
 std::set<uint32_t> uniqueColors;
 for(auto pixel:m.screen().pixels)uniqueColors.insert(pixel);
 std::cout<<"LCD completed_batches="<<v.completedFrames<<" lines="<<v.capturedLines
    <<" sprite_jobs="<<d.completed<<" audio_queued="<<m.audioAvailable()
    <<" distinct_screen_colors="<<uniqueColors.size()<<"\n";
 // A diagnostic snapshot, NOT a certification that a game frame is accurate.
 if(argc>4){
  std::ofstream f(argv[4],std::ios::binary);
  f<<"P6\n160 102\n255\n";
  for(auto pixel:m.screen().pixels){
   const char rgb[3]={char((pixel>>16)&255),char((pixel>>8)&255),char(pixel&255)};
   f.write(rgb,3);
  }
  std::cout<<"Snapshot: "<<argv[4]<<"\n";
 }
 // Inspect the most recent second of DAC output without exposing ROM bytes.
 std::array<int16_t,Mikey::kMaxAudioSamples> sound{};
 const std::size_t sampleCount=m.readAudio(sound.data(),sound.size());
 int peak=0;uint64_t sumAbs=0;uint64_t nonzero=0;
 for(std::size_t i=0;i<sampleCount;++i){
  const int magnitude=sound[i]<0?-int(sound[i]):int(sound[i]);
  peak=std::max(peak,magnitude);sumAbs+=unsigned(magnitude);
  nonzero+=sound[i]!=0;
 }
 std::cout<<"Audio sample_count="<<sampleCount<<" nonzero="<<nonzero
          <<" peak="<<peak<<" mean_abs="<<(sampleCount?sumAbs/sampleCount:0)
          <<" shift_clocks=";
 for(unsigned i=0;i<4;++i)std::cout<<(i?",":"")<<m.debugMikey().audioShiftClocks[i];
 std::cout<<" timer_underflows=";
 for(unsigned i=0;i<8;++i)std::cout<<(i?",":"")<<m.debugMikey().timerUnderflows[i];
 std::cout<<"\n";
 std::cout<<std::dec<<"CPU pc="<<std::hex<<m.cpu().pc<<" p="<<unsigned(m.cpu().p)<<std::dec
  <<" fallback_opcodes="<<std::dec<<m.cpu().fallbackOpcodes<<" block="<<unsigned(m.debugPort().block())<<" offset="<<m.debugPort().offset()<<"\n";
}
