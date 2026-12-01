#include "CipherLynxCore.hpp"
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace cipherlynx {

void Mikey::reset() {
    registers.fill(0);
    audioLevels.fill(0);
    prescalerPhase=0;timerPhase.fill(0);timerUnderflows.fill(0);
    pending=0;cpuBusRequested=false;suzyDonePending=true;horizontalBlankCount=0;
    verticalBlankCount=0;audioPhase.fill(0);audioShiftClocks.fill(0);pcmPhase=0;analogFilterQ16=0;pcm.clear();stereoFilterQ16.fill(0);stereoPcm.clear();generatedAudioSamples=0;
    uartControl=uartHolding=uartShift=uartBitsRemaining=0;
    uartHoldingFull=uartTransmitActive=false;uartLineHigh=true;uartParityBit=false;
    uartTransmittedBytes=uartBitClocks=0;linkedDepth=0;
    uartDivider=uartRxShift=uartRxPosition=uartErrors=uartLowBits=0;uartRxData=0xff;
    uartRxReady=uartRxParity=uartRxParityLatch=uartRxBreak=uartSoftwareIrq=false;
    uartExternalLineHigh=true;
}
uint8_t Mikey::read(uint8_t reg) const {
    if (reg==0x80 || reg==0x81) return pending;
    if (reg==0x8C){
        // SERCTL reads status, not the value previously written to it.
        return static_cast<uint8_t>((!uartHoldingFull?0x80:0) |
            (!uartHoldingFull && !uartTransmitActive?0x20:0) |
            (uartRxReady?0x40:0) | uartErrors | (uartRxBreak?2:0) | (uartRxParity?1:0));
    }
    if (reg==0x88) return 1; // MIKEYHREV
    if (reg==0x8D) return uartRxData;
    return registers[reg];
}
uint8_t Mikey::read(uint8_t reg){
    const uint8_t result=static_cast<const Mikey&>(*this).read(reg);
    if(reg==0x8D){uartRxReady=false;updateSerialIrq();}
    return result;
}
void Mikey::updateSerialIrq(){
    const bool active=uartSoftwareIrq || ((uartControl&0x80) && !uartHoldingFull) ||
                      ((uartControl&0x40) && uartRxReady);
    if(active)pending|=0x10;else pending&=static_cast<uint8_t>(~0x10u);
}
void Mikey::write(uint8_t reg,uint8_t value) {
    if(reg==0x88)return;
    if(reg>=0xA0 && reg<=0xAF){registers[reg]=value&15;return;}
    if(reg==0x90){suzyDonePending=false;return;}
    if(reg==0x91){cpuBusRequested=!suzyDonePending && !irqPending();return;}
    if(reg==0x8C){
        const bool wasBreak=(uartControl&0x02)!=0;
        uartControl=static_cast<uint8_t>(value&~0x08); // RESETERR is write-only
        registers[reg]=uartControl;
        // TXBRK is an output-level override, even with Timer4 disabled.
        if(uartControl&0x02)uartLineHigh=false;
        else if(wasBreak && !uartTransmitActive)uartLineHigh=true;
        if(value&8)uartErrors=0;
        updateSerialIrq();
        return;
    }
    if(reg==0x8D){
        // SERDAT writes replace the one-byte transmit holding register.
        uartHolding=value;uartHoldingFull=true;registers[reg]=value;
        updateSerialIrq();
        return;
    }
    if(reg>=0x20 && reg<0x40){
        const unsigned channel=(reg-0x20)/8;
        const unsigned field=(reg-0x20)%8;
        if(field==5){
            if(value&0x40)registers[0x20+channel*8+7]&=static_cast<uint8_t>(~0x08);
            registers[reg]=value; // RESET_DONE is a level, not a one-shot
            return;
        }
        if(field==7){
            registers[reg]=value&0xf0;
            if(value&2)clockAudio(channel,true);
            registers[reg]=static_cast<uint8_t>((registers[reg]&0xf8)|(value&8));
            if(registers[0x25+channel*8]&0x40)registers[reg]&=static_cast<uint8_t>(~8u);
            return;
        }
        registers[reg]=value;
        return;
    }
    if(reg==0x80) {pending=static_cast<uint8_t>(pending & ~value);if(value&0x10)uartSoftwareIrq=false;return;}
    if(reg==0x81) {pending=static_cast<uint8_t>(pending | value);if(value&0x10)uartSoftwareIrq=true;return;}
    if(reg<0x20) {
        const unsigned index=reg/4;
        const unsigned which=reg%4;
        if(which==1) {
            // RESET_DONE is level-sensitive on hardware, not a one-shot pulse.
            registers[reg]=value;
            if(value&0x40) registers[index*4+3]&=static_cast<uint8_t>(~0x08);
            return;
        }
        if(which==3) {
            // Software borrow-in clocks even a disabled timer. DONE is a
            // writable latch; low pulse bits do not stay asserted by a write.
            auto& status=registers[reg];
            status=0;
            if(value&2)tickTimer(index,true);
            status=static_cast<uint8_t>((status|value)&8u);
            if(registers[index*4+1]&0x40)status&=static_cast<uint8_t>(~8u);
            return;
        }
    }
    registers[reg]=value;
}
void Mikey::receiveSerialBit(bool high){
    if(high){uartLowBits=0;uartRxBreak=false;}
    else if(uartLowBits<24){if(++uartLowBits==24){uartRxBreak=true;uartRxPosition=0;}}
    if(!uartRxPosition){
        if(!high && !uartRxBreak){uartRxPosition=1;uartRxShift=0;}
        return;
    }
    if(uartRxPosition<=8){if(high)uartRxShift|=uint8_t(1u<<(uartRxPosition-1));}
    else if(uartRxPosition==9)uartRxParityLatch=high;
    else {
        if(!high)uartErrors|=4;
        unsigned parity=0;
        for(unsigned i=0;i<8;++i)parity^=(uartRxShift>>i)&1;
        const bool expected=(parity^((uartControl&1)?0u:1u))!=0;
        if(expected!=uartRxParityLatch)uartErrors|=0x10;
        if(uartRxReady)uartErrors|=8;
        uartRxData=uartRxShift;uartRxParity=uartRxParityLatch;uartRxReady=true;
        uartRxPosition=0;return;
    }
    ++uartRxPosition;
}
void Mikey::clockSerialBit(){
    ++uartBitClocks;
    // The stop bit occupies a full baud period before TXEMPTY asserts.
    const bool drained=uartTransmitActive && !uartBitsRemaining;
    if(drained){uartTransmitActive=false;++uartTransmittedBytes;}
    bool loaded=false;
    if(!uartTransmitActive && uartHoldingFull && !(uartControl&2)){
        uartShift=uartHolding;uartHoldingFull=false;uartTransmitActive=true;
        uartBitsRemaining=11;loaded=true;
        unsigned parity=0;for(unsigned i=0;i<8;++i)parity^=(uartShift>>i)&1;
        uartParityBit=(uartControl&0x10)?(parity^((uartControl&1)?0u:1u))!=0:(uartControl&1)!=0;
    }
    // Idle transmission has an initial pipeline clock; queued frames start
    // on the next bit following the previous stop, without an extra gap.
    if(uartTransmitActive && uartBitsRemaining && (!loaded || drained) && !(uartControl&2)){
        const unsigned bit=11-uartBitsRemaining;
        if(bit==0)uartLineHigh=false;
        else if(bit<=8){uartLineHigh=(uartShift&1)!=0;uartShift>>=1;}
        else if(bit==9)uartLineHigh=uartParityBit;
        else uartLineHigh=true;
        --uartBitsRemaining;
    }else uartLineHigh=true;
    if(uartControl&2)uartLineHigh=false;
    // Both physical pins share one open-collector wire; even an unplugged
    // console receives its own bits. External input can only pull it low.
    receiveSerialBit(uartLineHigh && uartExternalLineHigh);
    updateSerialIrq();
}

void Mikey::tickTimer(unsigned index,bool software) {
    const auto base=index*4;
    const auto control=registers[base+1];
    if(!software && !(control&0x08))return;
    if(control&0x40)registers[base+3]&=static_cast<uint8_t>(~8u);
    if(!software && (registers[base+3]&0x08) && !(control&0x10))return;
    if(linkedDepth>=16)return;
    ++linkedDepth;
    auto& count=registers[base+2];
    // The clock/borrow inputs are observable in CTLB bits 2..0. Pulse
    // indications last until the next advance; exact half-cycle duty shape
    // remains unverified against hardware.
    registers[base+3]=static_cast<uint8_t>((registers[base+3]&~0x07u)|0x06u);
    if(count>0) {--count;--linkedDepth;return;}
    registers[base+3]=static_cast<uint8_t>((registers[base+3]&~0x07u)|0x07u);
    if(!(control&0x40))registers[base+3]|=0x08; // expiration (sticky unless RESET_DONE held)
    ++timerUnderflows[index];
    if(index==0) ++horizontalBlankCount;
    if(index==2) ++verticalBlankCount;
    if(index==4 && !(registers[0x9c]&0x10) && ++uartDivider==8){uartDivider=0;clockSerialBit();}
    if((control&0x80) && index!=4)pending|=static_cast<uint8_t>(1u<<index);
    if(control&0x10)count=registers[base];
    // Linked timer sources, Lynx chain subset: 0->2->4 and 1->3->5->7.
    unsigned next=8;
    switch(index){case 0:next=2;break;case 2:next=4;break;
                  case 1:next=3;break;case 3:next=5;break;case 5:next=7;break;default:break;}
    if(next<8 && (registers[next*4+1]&0x0F)==0x0F) tickTimer(next);
    if(index==7 && (registers[0x25]&0x0F)==0x0F)clockAudio(0);
    --linkedDepth;
}
void Mikey::advanceCpuCycles(uint64_t cycles) {
    // Public/internal compatibility adapter: four 16 MHz master ticks per
    // nominal 4 MHz CPU cycle, without discarding partial timer/audio phases.
    constexpr uint64_t kSafeChunk=UINT64_MAX/4;
    while(cycles){
        const uint64_t chunk=std::min(cycles,kSafeChunk);
        advanceMasterTicks(chunk*4);
        cycles-=chunk;
    }
}
void Mikey::advanceMasterTicks(uint64_t cycles) {
    // CP13: all underflows and PCM sampling are ordered in 16 MHz ticks.
    // This keeps fractional DAC sample phase and timer edges independent of
    // caller chunk size (including 1-, 2- and 3-master-tick advances).
    // CPU bus wait states are still not modeled in this component.
    constexpr uint64_t masterHz=16000000;
    constexpr uint64_t sampleHz=kAudioRate;
    while(cycles){
        updateSerialIrq();
        // Clear the previous clock/borrow pulses before advancing to the next
        // hardware event. DONE (bit 3) and shifter MSBs are not disturbed.
        for(unsigned i=0;i<8;++i)registers[i*4+3]&=0xF8u;
        for(unsigned i=0;i<4;++i)registers[0x27+i*8]&=0xF8u;
        uint64_t step=std::min(cycles,(masterHz-pcmPhase+sampleHz-1)/sampleHz);
        const auto nextEdge=[&](uint8_t ctl){
            const uint64_t period=16ull<<(ctl&7);
            return period-(prescalerPhase&(period-1));
        };
        // MTEST0 UARTturbo bypasses Timer 4 and its /8 divider.
        const bool turbo=(registers[0x9c]&0x10)!=0;
        if(turbo)step=std::min<uint64_t>(step,16u-(prescalerPhase&15u));
        for(unsigned i=0;i<8;++i){
            const uint8_t control=registers[i*4+1];
            // Timer 6 has no linked predecessor. Match the established
            // 128-us direct-clock behavior for its selector 7.
            if((control&8) && ((control&7)!=7 || i==6))step=std::min(step,nextEdge(control));
        }
        for(unsigned i=0;i<4;++i){
            const uint8_t control=registers[0x25+i*8];
            if((control&8) && (control&7)!=7)step=std::min(step,nextEdge(control));
        }
        // The divider runs even with all channels stopped. Writing CNT,
        // changing source or enabling a timer does not reset its phase.
        prescalerPhase=static_cast<uint16_t>((prescalerPhase+step)&2047u);
        pcmPhase+=step*sampleHz;
        cycles-=step;
        for(unsigned i=0;i<8;++i){
            const uint8_t control=registers[i*4+1];
            if(!(control&8) || ((control&7)==7 && i!=6))continue;
            const uint64_t period=16ull<<(control&7);
            timerPhase[i]=prescalerPhase&(period-1);
            if(!timerPhase[i])tickTimer(i);
        }
        for(unsigned i=0;i<4;++i){
            const uint8_t control=registers[0x25+i*8];
            if(!(control&8) || (control&7)==7)continue;
            const uint64_t period=16ull<<(control&7);
            audioPhase[i]=prescalerPhase&(period-1);
            if(!audioPhase[i])clockAudio(i);
        }
        if(turbo && !(prescalerPhase&15))clockSerialBit();
        if(pcmPhase>=masterHz){pcmPhase-=masterHz;pushAudioSample();}
    }
}

void CartridgePort::reset() {
    shift_=0; serial_=0;direction_=0;control_=0;offset_=0;strobes_=0;ioData_=0;
    // The reset/power cycle resets pins and write-enable, not nonvolatile data.
    eeprom_.state=Eeprom::State::Start;eeprom_.operation=Eeprom::Operation::None;
    eeprom_.bits=eeprom_.address=eeprom_.shift=0;eeprom_.busy=0;
    eeprom_.enabled=eeprom_.cs=eeprom_.clock=false;eeprom_.output=true;
}
void CartridgePort::configureCartridge(){
    eeprom_={};
    if(!cartridge_ || !cartridge_->header().hasLnxHeader)return;
    const auto flags=cartridge_->header().eepromFlags;
    const unsigned type=flags&7;
    // Real Microwire chips 93C46 through 93C86. LynxSD is a separate protocol.
    if(type<1 || type>5 || (flags&0x40))return;
    eeprom_.wordBits=(flags&0x80)?8:16;
    const unsigned memoryBits=type+9-(eeprom_.wordBits==8?3:4);
    // 93C56 and 93C76 carry a leading don't-care address bit.
    eeprom_.addressBits=memoryBits+((type==2 || type==4)?1:0);
    eeprom_.cells.assign(size_t(1)<<memoryBits,eeprom_.wordBits==8?0xff:0xffff);
    // Identity uses the decoded cartridge payload and EEPROM organization,
    // so renaming a file or packaging it as ZIP does not lose saved data.
    uint64_t hash=14695981039346656037ull;
    for(uint8_t byte:cartridge_->bytes()){hash^=byte;hash*=1099511628211ull;}
    hash^=flags;hash*=1099511628211ull;
    std::ostringstream name;name<<std::hex<<std::setfill('0')<<std::setw(16)<<hash<<'-'<<cartridge_->bytes().size()<<".eep";
    try{eeprom_.savePath=applicationDataDirectory()/"EEPROM"/name.str();loadEeprom();}
    catch(...){eeprom_.saveError=eeprom_.saveBlocked=true;}
}
void CartridgePort::loadEeprom(){
    auto& e=eeprom_;std::error_code ec;
    const bool exists=std::filesystem::exists(e.savePath,ec);
    if(ec){e.saveError=e.saveBlocked=true;return;}
    if(!exists)return;
    const auto size=std::filesystem::file_size(e.savePath,ec);
    if(ec || size!=e.cells.size()*(e.wordBits/8)){e.saveError=e.saveBlocked=true;return;}
    std::ifstream in(e.savePath,std::ios::binary);
    std::vector<uint16_t> cells(e.cells.size());
    for(auto& word:cells){
        const int lo=in.get();const int hi=e.wordBits==16?in.get():0;
        if(lo<0 || hi<0){e.saveError=e.saveBlocked=true;return;}
        word=static_cast<uint16_t>(lo|(hi<<8));
    }
    e.cells.swap(cells);
}
void CartridgePort::persistEeprom() noexcept {
    auto& e=eeprom_;if(e.saveBlocked || e.savePath.empty())return;
    std::filesystem::path tmp;std::error_code ec;
    try{
        std::filesystem::create_directories(e.savePath.parent_path(),ec);
        if(ec){e.saveError=true;return;}
        tmp=e.savePath;tmp+=".tmp."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
        for(uint16_t word:e.cells){out.put(static_cast<char>(word&255));if(e.wordBits==16)out.put(static_cast<char>(word>>8));}
        out.close();
        if(!out){e.saveError=true;std::filesystem::remove(tmp,ec);return;}
        std::filesystem::rename(tmp,e.savePath,ec);
        if(ec){e.saveError=true;std::filesystem::remove(tmp,ec);return;}
        e.saveError=false;
    }catch(...){e.saveError=true;if(!tmp.empty())std::filesystem::remove(tmp,ec);}
}
void CartridgePort::advanceMasterTicks(uint64_t ticks){
    if(eeprom_.busy){eeprom_.busy-=std::min(ticks,eeprom_.busy);if(!eeprom_.busy)eeprom_.output=true;}
}
bool CartridgePort::audioInHigh() const {
    if(direction_&0x10)return (ioData_&0x10)!=0;
    if(!eeprom_.cells.empty() && eeprom_.cs)return !eeprom_.busy && eeprom_.output;
    return true; // undriven pin pulled up
}
uint8_t CartridgePort::readIoData(uint8_t data,uint8_t direction) const {
    if(!(direction&0x10))data=static_cast<uint8_t>((data&~0x10u)|(audioInHigh()?0x10:0));
    return data;
}
void CartridgePort::eepromCommit(){
    auto& e=eeprom_;
    if(!e.enabled || e.operation==Eeprom::Operation::None)return;
    const uint16_t erased=e.wordBits==8?0xff:0xffff;
    const uint16_t value=static_cast<uint16_t>(e.shift&erased);
    switch(e.operation){
        case Eeprom::Operation::Write:e.cells[e.address]=value;break;
        case Eeprom::Operation::Erase:e.cells[e.address]=erased;break;
        case Eeprom::Operation::WriteAll:std::fill(e.cells.begin(),e.cells.end(),value);break;
        case Eeprom::Operation::EraseAll:std::fill(e.cells.begin(),e.cells.end(),erased);break;
        default:return;
    }
    // Deterministic programming busy interval; actual chip write time varies.
    e.busy=80000;e.output=false;
    persistEeprom();
}
void CartridgePort::eepromClock(){
    auto& e=eeprom_;
    if(e.busy)return;
    const unsigned bit=(direction_&0x10)?((ioData_>>4)&1):1;
    switch(e.state){
        case Eeprom::State::Start:
            if(bit){e.state=Eeprom::State::Command;e.bits=0;e.shift=0;}
            break;
        case Eeprom::State::Command:{
            e.shift=(e.shift<<1)|bit;
            if(++e.bits<e.addressBits+2)return;
            const unsigned op=e.shift>>e.addressBits;
            e.address=e.shift&(e.cells.size()-1);e.bits=0;e.operation=Eeprom::Operation::None;
            if(op==2){e.state=Eeprom::State::Read;e.output=false;}
            else if(op==1){e.state=Eeprom::State::Write;e.shift=0;}
            else if(op==3){e.state=Eeprom::State::Done;e.operation=Eeprom::Operation::Erase;}
            else {
                switch((e.shift>>(e.addressBits-2))&3u){
                    case 0:e.enabled=false;e.state=Eeprom::State::Done;break;
                    case 1:e.state=Eeprom::State::WriteAll;e.shift=0;break;
                    case 2:e.operation=Eeprom::Operation::EraseAll;e.state=Eeprom::State::Done;break;
                    case 3:e.enabled=true;e.state=Eeprom::State::Done;break;
                }
            }
            break;
        }
        case Eeprom::State::Read:
            e.output=((e.cells[e.address]>>(e.wordBits-1-e.bits))&1)!=0;
            if(++e.bits==e.wordBits){e.bits=0;e.address=(e.address+1)&(e.cells.size()-1);}
            break;
        case Eeprom::State::Write:
        case Eeprom::State::WriteAll:
            e.shift=(e.shift<<1)|bit;
            if(++e.bits==e.wordBits){e.operation=e.state==Eeprom::State::Write?Eeprom::Operation::Write:Eeprom::Operation::WriteAll;e.state=Eeprom::State::Done;}
            break;
        case Eeprom::State::Done:break;
    }
}
void CartridgePort::eepromPins(){
    auto& e=eeprom_;
    if(e.cells.empty())return;
    const bool cs=(offset_&0x80)!=0,clock=(offset_&2)!=0;
    if(e.cs && !cs){eepromCommit();e.operation=Eeprom::Operation::None;e.state=Eeprom::State::Start;e.bits=0;e.output=!e.busy;}
    if(!e.cs && cs){e.state=Eeprom::State::Start;e.operation=Eeprom::Operation::None;e.bits=0;e.shift=0;e.output=!e.busy;}
    if(cs && !e.clock && clock)eepromClock();
    e.cs=cs;e.clock=clock;
}
void CartridgePort::incrementCounter(){
    if(!(control_&1))offset_=static_cast<uint16_t>((offset_+1)&0xfffu);
    eepromPins();++strobes_;
}
void CartridgePort::writeData(uint8_t value,uint8_t direction) {
    direction_=direction;ioData_=value;
    // IODAT pin 1 is only driven when IODIR bit 1 is configured as output.
    if(direction_&0x02) serial_=static_cast<uint8_t>((value>>1)&1);
}
void CartridgePort::writeControl(uint8_t value) {
    bool wasHigh=(control_&1)!=0;
    bool isHigh=(value&1)!=0;
    if(isHigh)offset_=0; // the high strobe level clears the ripple counter
    if(!wasHigh && isHigh) {
        shift_=static_cast<uint8_t>((shift_<<1)|serial_);
    }
    control_=value;eepromPins();
}
static uint32_t pageSize(const Cartridge& c,unsigned bank) {
    uint32_t declared=bank==0?c.header().pageSize0:c.header().pageSize1;
    if(declared && declared<=4096 && !(declared&(declared-1)))return declared;
    if(c.header().hasLnxHeader) return 0;
    // Raw images have no bank metadata. 256 fixed blocks, 512 KiB per bank maximum.
    std::size_t bytes=c.bytes().size();
    if(bank==1 && bytes<=512*1024)return 0;
    std::size_t size=std::min<std::size_t>(bytes,512*1024)/256;
    if(size==0)return 0;
    uint32_t power=1;
    while(power<size && power<2048)power<<=1;
    return power;
}
uint8_t CartridgePort::readBank(unsigned bank) {
    const uint8_t result=[&]() -> uint8_t {
        if(!cartridge_ || !cartridge_->present() || cartridge_->header().homebrew || bank>1)return 0xFF;
        const uint32_t p0=pageSize(*cartridge_,0),p1=pageSize(*cartridge_,1);
        const uint32_t p=bank==0?p0:p1;
        if(!p)return 0xFF;
        std::size_t start=bank==0?0:std::size_t(p0)*256;
        // LNX-v1 extended layout: normal CE0, CE1 followed by their
        // AUDIN-high counterparts, each with the same declared geometry.
        if((cartridge_->header().audioIn&1) && audioInHigh())
            start+=(std::size_t(p0)+p1)*256;
        const std::size_t pos=start+std::size_t(shift_)*p+(offset_%p);
        return pos<cartridge_->bytes().size()?cartridge_->bytes()[pos]:0xFF;
    }();
    incrementCounter();
    return result;
}
void CartridgePort::writeBank(unsigned bank,uint8_t) {
    // ROM images are never modified here. Future EEPROM/memory carts need a mapper.
    if(bank>1)return;
    incrementCounter();
}
} // namespace cipherlynx
