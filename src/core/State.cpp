// Additive v1 state support for desktop save slots, rewind and TAS.
// No emulated instructions or scheduling paths are changed.
#include "CipherLynxCore.hpp"
#include <algorithm>
#include <cstring>
#include <type_traits>
#include <limits>
#include <zlib.h>
namespace cipherlynx {
class StateCodec {
public:
    std::vector<uint8_t> bytes;
    const uint8_t* input=nullptr; size_t remaining=0; bool ok=true;
    StateCodec()=default;
    StateCodec(const uint8_t* p,size_t n):input(p),remaining(n){}
    void raw(uint8_t* p,size_t n){if(!ok)return;if(input){if(n>remaining){ok=false;return;}std::memcpy(p,input,n);input+=n;remaining-=n;}else bytes.insert(bytes.end(),p,p+n);}
    template<class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T,bool>,int> =0> void field(T& v){
        using U=std::make_unsigned_t<T>; // fixed 8-byte representation for size_t below
        U u=static_cast<U>(v);uint8_t p[sizeof(T)]{};
        if(!input)for(size_t i=0;i<sizeof(T);++i)p[i]=static_cast<uint8_t>(u>>(8*i));
        raw(p,sizeof p);if(input&&ok){u=0;for(size_t i=0;i<sizeof(T);++i)u|=static_cast<U>(static_cast<uint64_t>(p[i])<<(8*i));std::memcpy(&v,&u,sizeof v);}
    }
    void field(bool& v){uint8_t b=v?1:0;field(b);if(b>1)ok=false;if(input&&ok)v=b!=0;}
    template<class T,std::enable_if_t<std::is_enum_v<T>,int> =0>void field(T& v){auto b=static_cast<std::underlying_type_t<T>>(v);field(b);if(input&&ok)v=static_cast<T>(b);}
    template<class T,size_t N>void field(std::array<T,N>& a){if constexpr(std::is_same_v<T,uint8_t>)raw(a.data(),N);else for(auto& v:a)field(v);}
    void field(MemoryBus::RamWrite& v){fields(v.address,v.value,v.mask,v.xorBits,v.collisionProbe);}
    template<class T>void sequence(T& a,size_t max){uint32_t n=static_cast<uint32_t>(a.size());field(n);if(!ok||n>max){ok=false;return;}if(input)a.resize(n);for(auto& v:a)field(v);}
    template<class T>void field(std::vector<T>& a){sequence(a,std::is_same_v<T,uint16_t>?2048:MemoryBus::kMaxStagedWrites);}
    template<class T>void field(std::deque<T>& a){sequence(a,Mikey::kMaxAudioSamples);}
    template<class... T>void fields(T&... v){(field(v),...);}
};
void Machine::stateFields(StateCodec& a){
    a.fields(cpu_.a,cpu_.x,cpu_.y,cpu_.p,cpu_.sp,cpu_.pc,cpu_.ticks);
    a.fields(cpu_.fallbackOpcodes,cpu_.waiting,cpu_.stopped,cpu_.fetchStreamOpen,cpu_.irqPollBlocked,cpu_.diagnosticWaitStop,cpu_.lastMasterTicks);
    a.fields(cpu_.masterTicks);
    a.fields(mikey_.registers,mikey_.audioLevels,mikey_.prescalerPhase,mikey_.timerPhase,mikey_.timerUnderflows,mikey_.pending,mikey_.cpuBusRequested);
    a.fields(mikey_.suzyDonePending,mikey_.horizontalBlankCount,mikey_.verticalBlankCount,mikey_.audioPhase,mikey_.audioShiftClocks,mikey_.pcmPhase,mikey_.analogFilterQ16);
    a.fields(mikey_.pcm,mikey_.stereoFilterQ16,mikey_.stereoPcm,mikey_.stereoHardware,mikey_.generatedAudioSamples,mikey_.uartControl,mikey_.uartHolding);
    a.fields(mikey_.uartShift,mikey_.uartBitsRemaining,mikey_.uartHoldingFull,mikey_.uartTransmitActive,mikey_.uartLineHigh,mikey_.uartParityBit,mikey_.uartDivider);
    a.fields(mikey_.uartRxShift,mikey_.uartRxData,mikey_.uartRxPosition,mikey_.uartErrors,mikey_.uartLowBits,mikey_.uartRxReady,mikey_.uartRxParity);
    a.fields(mikey_.uartRxParityLatch,mikey_.uartRxBreak,mikey_.uartExternalLineHigh,mikey_.uartSoftwareIrq,mikey_.uartTransmittedBytes,mikey_.uartBitClocks,mikey_.linkedDepth);
    a.fields(suzy_.registers,suzy_.penMap,suzy_.spriteTicksRemaining,suzy_.spriteStarted,suzy_.mathTicksRemaining,suzy_.mathMasterPhase,suzy_.mathResult);
    a.fields(suzy_.mathAuxiliary,suzy_.mathOperation,suzy_.mathWarning,suzy_.mathCarry,suzy_.unsafeAccess,suzy_.mathNegativeA,suzy_.mathNegativeC);
    a.fields(suzy_.mathAccumulate);
    a.fields(port_.shift_,port_.serial_,port_.direction_,port_.control_,port_.offset_,port_.strobes_,port_.ioData_);
    a.fields(port_.eeprom_.state,port_.eeprom_.operation,port_.eeprom_.cells,port_.eeprom_.addressBits,port_.eeprom_.wordBits,port_.eeprom_.bits,port_.eeprom_.address);
    a.fields(port_.eeprom_.shift,port_.eeprom_.busy,port_.eeprom_.enabled,port_.eeprom_.cs,port_.eeprom_.clock,port_.eeprom_.output);
    a.fields(bus_.ram_,bus_.mapctl_,bus_.lynxII_,bus_.staging_,bus_.stagingOverflow_,bus_.stagedRam_,bus_.stagedWrites_);
    a.fields(screen_.pixels);
    a.fields(timers_.counters);
    a.fields(input_.held);
    a.fields(paused_,capturedLines_,completedFrames_,completedSpriteJobs_,lineCursor_,scanlinePhase_,activeDisplayAddress_);
    a.fields(displayAddressValid_,observedHblank_,observedVblank_,lcdBusHoldUntil_,lcdCpuWaitTicks_,lcdSpriteWaitTicks_);
    a.fields(lcd_.active,lcd_.prefetchValid,lcd_.flip,lcd_.fourBit,lcd_.row,lcd_.visibleLines,lcd_.pixel);
    a.fields(lcd_.fetch,lcd_.prefetchRow,lcd_.address,lcd_.prefetchAddress,lcd_.prefetchControl,lcd_.nextPixel,lcd_.nextFetch);
    a.fields(lcd_.pens,lcd_.prefetch);
    a.fields(spriteState_.scb,spriteState_.hsize,spriteState_.vsize,spriteState_.stretch,spriteState_.tilt,spriteState_.visited,spriteState_.visitedCount);
    a.fields(spriteState_.valid);
    a.fields(spriteState_.row.active,spriteState_.row.everon,spriteState_.row.anyOnScreen,spriteState_.row.canDetectCollision,spriteState_.row.canWriteCollision,spriteState_.row.currentScb,spriteState_.row.nextScb);
    a.fields(spriteState_.row.line,spriteState_.row.x,spriteState_.row.y,spriteState_.row.videoBase,spriteState_.row.collisionBase,spriteState_.row.collisionOffset,spriteState_.row.hoff);
    a.fields(spriteState_.row.voff,spriteState_.row.activeHsize,spriteState_.row.activeVsize,spriteState_.row.tiltAccum,spriteState_.row.tiltPosition,spriteState_.row.quadrant,spriteState_.row.sourceY);
    a.fields(spriteState_.row.sourceLines,spriteState_.row.verticalAcc,spriteState_.row.ctl0,spriteState_.row.ctl1,spriteState_.row.sprcoll,spriteState_.row.spriteType,spriteState_.row.bpp);
    a.fields(spriteState_.row.highestCollision);
    uint64_t cursor=spriteDmaCursor_;a.field(cursor);if(a.input&&a.ok){if(cursor>MemoryBus::kMaxStagedWrites)a.ok=false;else spriteDmaCursor_=size_t(cursor);}
    a.fields(spriteDmaWrites_,spriteDmaElapsed_,spriteDmaTotal_,spriteDmaStartupRemaining_,frameCycleDebt_,lcdBusContention_,masterTicksElapsed_);
    a.fields(spriteMasterRemainder_,frameSyncFallbacks_);
}
uint32_t Machine::mediaIdentity()const{
    auto crc=::crc32(0,cartridge_.bytes().data(),cartridge_.bytes().size());
    const auto& h=cartridge_.header();const uint8_t flags[]={uint8_t(bios_.present()),uint8_t(lynxII()),uint8_t(h.homebrew),uint8_t(h.hasLnxHeader),uint8_t(h.loadAddress),uint8_t(h.loadAddress>>8),uint8_t(h.pageSize0),uint8_t(h.pageSize0>>8),uint8_t(h.pageSize1),uint8_t(h.pageSize1>>8),h.audioIn,h.eepromFlags};
    crc=::crc32(crc,flags,sizeof flags);if(bios_.present())crc=::crc32(crc,bios_.bytes().data(),bios_.bytes().size());return crc;
}
std::vector<uint8_t> Machine::saveState(){
    if(!cartridgeLoaded())return {};
    StateCodec a;a.bytes.reserve(256*1024);uint32_t magic=0x31584c43,media=mediaIdentity();a.fields(magic,media);stateFields(a);if(!a.ok)return {};uint32_t crc=::crc32(0,a.bytes.data(),a.bytes.size());a.field(crc);return std::move(a.bytes);
}
bool Machine::loadState(const uint8_t* data,size_t size){
    if(!data||size<12||size>4*1024*1024||!cartridgeLoaded())return false;
    StateCodec tail(data+size-4,4);uint32_t crc=0;tail.field(crc);if(crc!=::crc32(0,data,size-4))return false;
    StateCodec a(data,size-4);uint32_t magic=0,media=0;a.fields(magic,media);if(!a.ok||magic!=0x31584c43||media!=mediaIdentity())return false;
    // Parse into a separate candidate. Its embedded bus pointers are never used
    // before commit; the live machine is untouched on any rejected state.
    Machine candidate=*this;candidate.stateFields(a);if(!a.ok||a.remaining)return false;
    auto& m=candidate;auto& e=m.port_.eeprom_;auto& old=port_.eeprom_;auto& l=m.lcd_;auto& r=m.spriteState_.row;
    if(e.cells.size()!=old.cells.size()||e.addressBits!=old.addressBits||e.wordBits!=old.wordBits||unsigned(e.state)>5||unsigned(e.operation)>4||(!e.cells.empty()&&e.address>=e.cells.size())||e.bits>std::max(e.addressBits+2,e.wordBits)|| (e.state==CartridgePort::Eeprom::State::Read&&e.bits>=e.wordBits)|| (e.cells.empty()&&(e.state!=CartridgePort::Eeprom::State::Start||e.operation!=CartridgePort::Eeprom::Operation::None)) ||m.bus_.lynxII_!=bus_.lynxII_||m.mikey_.stereoHardware!=m.bus_.lynxII_||m.bus_.staging_||m.mikey_.linkedDepth||m.mikey_.pcmPhase>=16000000||m.mikey_.prescalerPhase>=2048||unsigned(m.suzy_.mathOperation)>2||m.suzy_.mathMasterPhase>=4||m.spriteState_.visitedCount>256||m.spriteDmaCursor_>m.spriteDmaWrites_.size()||m.spriteDmaElapsed_>m.spriteDmaTotal_||m.spriteDmaTotal_>100000000||m.spriteMasterRemainder_>=4||m.frameCycleDebt_>=266667||l.row>=102||l.visibleLines>102||l.pixel>160||l.fetch>11||l.prefetchRow>102||(l.active&&(l.pixel>=160||l.nextPixel<m.masterTicksElapsed_||l.nextFetch<m.masterTicksElapsed_))||r.quadrant>4||r.bpp>4||r.spriteType>7||r.highestCollision>15|| (r.active&&(r.bpp<1||r.quadrant>3)) ||m.mikey_.analogFilterQ16 < -2147483648LL||m.mikey_.analogFilterQ16>2147483647LL)return false;
    if(e.state==CartridgePort::Eeprom::State::Command&&e.bits>=e.addressBits+2)return false;
    if((e.state==CartridgePort::Eeprom::State::Write||e.state==CartridgePort::Eeprom::State::WriteAll)&&e.bits>=e.wordBits)return false;
    for(auto f:m.mikey_.stereoFilterQ16)if(f < -2147483648LL||f>2147483647LL)return false;
    for(auto pen:m.suzy_.penMap)if(pen>15)return false;
    // Host-only mask and EEPROM persistence paths remain the live policy.
    *this=std::move(candidate);port_.connect(&cartridge_);bus_.connect(&bios_,&mikey_,&suzy_,&input_,&port_);return true;
}
} // namespace cipherlynx
