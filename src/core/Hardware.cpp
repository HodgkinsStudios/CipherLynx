#include "CipherLynxCore.hpp"
#include <algorithm>
#include <cstdint>

namespace cipherlynx {

void Mikey::reset() {
    registers.fill(0);
    audioLevels.fill(0);
    timerPhase.fill(0);timerUnderflows.fill(0);
    pending=0;cpuBusRequested=false;horizontalBlankCount=0;
    verticalBlankCount=0;audioPhase.fill(0);audioShiftClocks.fill(0);pcmPhase=0;analogFilterQ16=0;pcm.clear();generatedAudioSamples=0;
    uartControl=uartHolding=uartShift=uartBitsRemaining=0;
    uartHoldingFull=uartTransmitActive=false;uartLineHigh=true;uartParityBit=false;
    uartTransmittedBytes=uartBitClocks=0;linkedDepth=0;
}
uint8_t Mikey::read(uint8_t reg) const {
    if (reg==0x80 || reg==0x81) return pending;
    if (reg==0x8C){
        // SERCTL reads status, not the value previously written to it.
        return static_cast<uint8_t>((!uartHoldingFull?0x80:0) |
            (!uartHoldingFull && !uartTransmitActive?0x20:0));
    }
    if (reg==0x8D) return 0xFF; // no ComLynx RX peer; idle line
    return registers[reg];
}
void Mikey::write(uint8_t reg,uint8_t value) {
    if(reg==0x91){cpuBusRequested=true;registers[reg]=value;return;}
    if(reg==0x8C){
        const bool wasBreak=(uartControl&0x02)!=0;
        uartControl=static_cast<uint8_t>(value&~0x08); // RESETERR is write-only
        registers[reg]=uartControl;
        // TXBRK is an output-level override, even with Timer4 disabled.
        if(uartControl&0x02)uartLineHigh=false;
        else if(wasBreak && !uartTransmitActive)uartLineHigh=true;
        if((uartControl&0x80) && !uartHoldingFull)pending|=0x10;
        return;
    }
    if(reg==0x8D){
        // SERDAT is a transmit holding register on write; never loop data
        // back into receive (ComLynx requires a physical peer/line).
        uartHolding=value;uartHoldingFull=true;registers[reg]=value;
        pending&=static_cast<uint8_t>(~0x10u);
        return;
    }
    if(reg>=0x20 && reg<0x40){
        const unsigned channel=(reg-0x20)/8;
        const unsigned field=(reg-0x20)%8;
        if(field==5){
            if(value&0x40)registers[0x20+channel*8+7]&=static_cast<uint8_t>(~0x08);
            const uint8_t old=registers[reg];
            registers[reg]=static_cast<uint8_t>(value&~0x40);
            // Updating volume/integrator/IRQ control must not restart the
            // audio prescaler unless the clock or enable bits change.
            if(((old^registers[reg])&0x0F)!=0)audioPhase[channel]=0;
            return;
        }
        if(field==6)audioPhase[channel]=0;
        if(field==7){
            registers[reg]=static_cast<uint8_t>((registers[reg]&0x0F)|(value&0xF0));
            return;
        }
        registers[reg]=value;
        return;
    }
    if(reg==0x80) {pending=static_cast<uint8_t>(pending & ~value);return;}
    if(reg==0x81) {pending=static_cast<uint8_t>(pending | value);return;}
    if(reg<0x20) {
        const unsigned index=reg/4;
        const unsigned which=reg%4;
        if(which==1) { // CTLA bit6 is write-only clear-done
            if(value&0x40) registers[index*4+3]&=static_cast<uint8_t>(~0x08);
            const uint8_t old=registers[reg];
            registers[reg]=static_cast<uint8_t>(value & ~0x40);
            if(((old^registers[reg])&0x0F)!=0)timerPhase[index]=0;
            return;
        }
        if(which==2) timerPhase[index]=0;
        if(which==3) { // Dynamic timer status bits are hardware-owned.
            return;
        }
    }
    registers[reg]=value;
}
void Mikey::clockSerialBit(){
    // Timer4 drives an 11-bit frame: start=0, data LSB first, parity,
    // stop=1. There is still no physical ComLynx peer or UART receiver.
    ++uartBitClocks;
    if(!uartTransmitActive && uartHoldingFull){
        uartShift=uartHolding;
        uartHoldingFull=false;
        uartTransmitActive=true;
        uartBitsRemaining=11;
        unsigned parity=0;
        for(unsigned b=0;b<8;++b)parity^=(uartShift>>b)&1u;
        // PAREN=1: even/odd parity selected by bit0. PAREN=0: mark/space.
        uartParityBit=(uartControl&0x10)?(parity^((uartControl&1u)?0u:1u))!=0:
                                      (uartControl&1u)!=0;
        if(uartControl&0x80)pending|=0x10; // holding register ready IRQ
    }
    if(uartTransmitActive && uartBitsRemaining){
        const unsigned bit=11u-uartBitsRemaining;
        if(bit==0)uartLineHigh=false; // start
        else if(bit<=8){uartLineHigh=(uartShift&1u)!=0;uartShift>>=1;}
        else if(bit==9)uartLineHigh=uartParityBit;
        else uartLineHigh=true; // stop
        --uartBitsRemaining;
        if(!uartBitsRemaining){uartTransmitActive=false;++uartTransmittedBytes;}
    }else{
        uartLineHigh=true; // idle line after final stop
    }
    // TXBRK overrides the output level even while internal framing continues.
    if(uartControl&0x02)uartLineHigh=false;
}

void Mikey::tickTimer(unsigned index) {
    const auto base=index*4;
    const auto control=registers[base+1];
    if(!(control&0x08))return;
    if((registers[base+3]&0x08) && !(control&0x10))return;
    if(linkedDepth>=16)return;
    ++linkedDepth;
    auto& count=registers[base+2];
    // The clock/borrow inputs are observable in CTLB bits 2..0. Pulse
    // indications last until the next advance; exact half-cycle duty shape
    // remains unverified against hardware.
    registers[base+3]=static_cast<uint8_t>((registers[base+3]&~0x07u)|0x06u);
    if(count>0) {--count;--linkedDepth;return;}
    registers[base+3]=static_cast<uint8_t>((registers[base+3]&~0x07u)|0x07u);
    registers[base+3]|=0x08; // expiration (sticky until CTLA bit6)
    ++timerUnderflows[index];
    if(index==0) ++horizontalBlankCount;
    if(index==2) ++verticalBlankCount;
    if(index==4) clockSerialBit();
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
        // Clear the previous clock/borrow pulses before advancing to the next
        // hardware event. DONE (bit 3) and shifter MSBs are not disturbed.
        for(unsigned i=0;i<8;++i)registers[i*4+3]&=0xF8u;
        for(unsigned i=0;i<4;++i)registers[0x27+i*8]&=0xF8u;
        uint64_t step=std::min(cycles,(masterHz-pcmPhase+sampleHz-1)/sampleHz);
        for(unsigned i=0;i<8;++i){
            const uint8_t control=registers[i*4+1];
            if(!(control&8) || (control&7)==7)continue;
            const uint64_t period=16ull<<(control&7);
            step=std::min(step,period-timerPhase[i]);
        }
        for(unsigned i=0;i<4;++i){
            const uint8_t control=registers[0x25+i*8];
            if(!(control&8) || (control&7)==7)continue;
            const uint64_t period=16ull<<(control&7);
            step=std::min(step,period-audioPhase[i]);
        }
        // Each step ends at the next hardware event. Counters still advance
        // under CPU WAI / Suzy bus grants, independent of CPU instruction fetch.
        for(unsigned i=0;i<8;++i){
            const uint8_t control=registers[i*4+1];
            if(!(control&8) || (control&7)==7)continue;
            timerPhase[i]+=step;
        }
        for(unsigned i=0;i<4;++i){
            const uint8_t control=registers[0x25+i*8];
            if(!(control&8) || (control&7)==7)continue;
            audioPhase[i]+=step;
        }
        pcmPhase+=step*sampleHz;
        cycles-=step;
        // At a shared edge, timer underflows propagate first, then direct
        // audio clocks. Linked events are dispatched synchronously, with a
        // recursion bound for intentionally self-clocking register patterns.
        for(unsigned i=0;i<8;++i){
            const uint8_t control=registers[i*4+1];
            if(!(control&8) || (control&7)==7)continue;
            const uint64_t period=16ull<<(control&7);
            if(timerPhase[i]>=period){timerPhase[i]-=period;tickTimer(i);}
        }
        for(unsigned i=0;i<4;++i){
            const uint8_t control=registers[0x25+i*8];
            if(!(control&8) || (control&7)==7)continue;
            const uint64_t period=16ull<<(control&7);
            if(audioPhase[i]>=period){audioPhase[i]-=period;clockAudio(i);}
        }
        if(pcmPhase>=masterHz){pcmPhase-=masterHz;pushAudioSample();}
    }
}

void CartridgePort::reset() {
    shift_=0; serial_=0;direction_=0;control_=0;offset_=0;strobes_=0;
}
void CartridgePort::writeData(uint8_t value,uint8_t direction) {
    direction_=direction;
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
    control_=value;
}
static uint32_t pageSize(const Cartridge& c,unsigned bank) {
    uint32_t declared=bank==0?c.header().pageSize0:c.header().pageSize1;
    if(declared && declared<=4096 && !(declared&(declared-1)))return declared;
    if(c.header().hasLnxHeader) return bank==0?2048:0;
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
        if(!cartridge_ || !cartridge_->present() || bank>1)return 0xFF;
        const uint32_t p0=pageSize(*cartridge_,0),p=pageSize(*cartridge_,bank);
        if(!p)return 0xFF;
        std::size_t start=bank==0?0:std::size_t(p0)*256;
        const std::size_t pos=start+std::size_t(shift_)*p+(offset_%p);
        return pos<cartridge_->bytes().size()?cartridge_->bytes()[pos]:0xFF;
    }();
    offset_=static_cast<uint16_t>((offset_+1)&0x0FFFu);
    ++strobes_;
    return result;
}
void CartridgePort::writeBank(unsigned bank,uint8_t) {
    // ROM images are never modified here. Future EEPROM/memory carts need a mapper.
    if(bank>1)return;
    offset_=static_cast<uint16_t>((offset_+1)&0x0FFFu);
    ++strobes_;
}
} // namespace cipherlynx
