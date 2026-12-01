#include "CipherLynxCore.hpp"
#include <algorithm>
#include <cstdint>

namespace cipherlynx {
namespace {
uint16_t word(const std::array<uint8_t,256>& r,unsigned n) {
    return static_cast<uint16_t>(unsigned(r[n]) | (unsigned(r[n+1])<<8));
}
uint32_t dword(const std::array<uint8_t,256>& r,unsigned n) {
    return uint32_t(r[n]) | (uint32_t(r[n+1])<<8) |
           (uint32_t(r[n+2])<<16) | (uint32_t(r[n+3])<<24);
}
void putDword(std::array<uint8_t,256>& r,unsigned n,uint32_t value) {
    for(unsigned i=0;i<4;++i)r[n+i]=static_cast<uint8_t>(value>>(8*i));
}
}
void Suzy::reset() {
    registers.fill(0);
    registers[0x92]=0x08; // Undefined reset orientation: deterministic normal controls.
    registers[0x88]=1; // SUZYHREV, revision 1 (read only).
    for(unsigned i=0;i<16;++i)penMap[i]=static_cast<uint8_t>(i);
    spriteTicksRemaining=0;spriteStarted=false;
    mathTicksRemaining=mathMasterPhase=mathResult=mathAuxiliary=0;
    mathOperation=MathOperation::None;
    mathWarning=mathCarry=unsafeAccess=false;
    mathNegativeA=mathNegativeC=mathAccumulate=false;
}
// Only CPU accesses to the documented unsafe sprite registers set this latch.
// Internal DMA uses the physical register array, not this CPU-side path.
// The undefined data corruption and unreliable post-math flag are not simulated.
void Suzy::noteCpuAccess(uint8_t reg){
    const bool mathPort=(reg>=0x52 && reg<=0x57) || (reg>=0x60 && reg<=0x63) || (reg>=0x6c && reg<=0x6f);
    const bool restricted=reg<0x30 || (reg>=0x80 && reg<=0x83) || mathPort;
    if(restricted && ((registers[0x91]&1) || mathOperation!=MathOperation::None))
        unsafeAccess=true;
}
uint8_t Suzy::read(uint8_t reg) const {
    if(reg==0x92){
        const uint8_t control=registers[0x92];
        return static_cast<uint8_t>(
            (mathOperation!=MathOperation::None ? 0x80 : 0) |
            (mathWarning?0x40:0) | (mathCarry?0x20:0) |
            (control&0x18) | (unsafeAccess?0x04:0) |
            (control&0x02) | ((registers[0x91]&1)?1:0));
    }
    return registers[(reg>=0x40 && reg<0x70)?reg-0x40:reg];
}
void Suzy::scheduleMultiply(){
    const uint16_t a=word(registers,0x14),b=word(registers,0x12);
    mathResult=uint32_t(a)*uint32_t(b);
    if((registers[0x92]&0x80) && (mathNegativeA!=mathNegativeC))
        mathResult=0u-mathResult;
    mathAuxiliary=0;
    mathWarning=mathCarry=false;
    mathAccumulate=(registers[0x92]&0x40)!=0;
    mathOperation=MathOperation::Multiply;
    mathTicksRemaining=(registers[0x92]&0xC0)?54:44;
    mathMasterPhase=0;
}
void Suzy::scheduleDivide(){
    const uint16_t divisor=word(registers,0x16);
    const uint32_t dividend=dword(registers,0x20);
    mathWarning=(divisor==0);
    mathCarry=false;
    mathResult=divisor?dividend/divisor:0xFFFFFFFFu;
    mathAuxiliary=divisor?dividend%divisor:0;
    mathOperation=MathOperation::Divide;
    // Hardware timing depends on leading zeros. Approximate known latency.
    unsigned leading=0;
    for(uint16_t bit=0x8000;bit && !(divisor&bit);bit>>=1)++leading;
    mathTicksRemaining=176+14*leading;
    mathMasterPhase=0;
}
void Suzy::finishMath(){
    if(mathOperation==MathOperation::Multiply){
        putDword(registers,0x20,mathResult);
        if(mathAccumulate){
            const auto existing=dword(registers,0x2C);
            const uint64_t wide=uint64_t(existing)+uint64_t(mathResult);
            mathCarry=wide>0xFFFFFFFFull;
            mathWarning=mathCarry;
            putDword(registers,0x2C,static_cast<uint32_t>(wide));
        }
    } else if(mathOperation==MathOperation::Divide){
        putDword(registers,0x12,mathResult);
        putDword(registers,0x2C,mathAuxiliary);
    }
    mathOperation=MathOperation::None;
    mathTicksRemaining=0;
}
void Suzy::advanceCpuCycles(uint64_t cycles){
    if(mathOperation==MathOperation::None)return;
    if(cycles>=((mathTicksRemaining+3)/4))finishMath();
    else advanceMasterTicks(cycles*4);
}
void Suzy::advanceMasterTicks(uint64_t ticks){
    if(mathOperation==MathOperation::None)return;
    if(ticks>=mathTicksRemaining)finishMath();
    else mathTicksRemaining-=ticks;
}
void Suzy::write(uint8_t reg,uint8_t value){
    if(reg==0x88 || reg==0x89)return; // hardware revisions are read-only
    if(reg==0x92){
        if(value&0x04)unsafeAccess=false;
        registers[reg]=static_cast<uint8_t>(value&0xFA);
        return;
    }
    if(reg==0x91){
        registers[reg]=static_cast<uint8_t>(value&0x05);
        registers[0x92]&=static_cast<uint8_t>(~0x02u); // SPRGO clears stop-at-end
        // An explicit stop cancels the request; a new start restarts at SCBNEXT.
        spriteStarted=false;spriteTicksRemaining=0;
        return;
    }
    // Both address ranges access the same physical register array. Only
    // named math ports invoke operand conversion and math command strobes.
    const bool mirror=reg>=0x40 && reg<0x70;
    const uint8_t slot=mirror?uint8_t(reg-0x40):reg;
    if((!mirror && reg<0x30 && !(reg&1)) ||
       reg==0x52 || reg==0x54 || reg==0x56 || reg==0x60 ||
       reg==0x62 || reg==0x6C || reg==0x6E)registers[slot+1]=0;
    registers[slot]=value;
    if(reg==0x6C)mathWarning=false; // MATHM clears warning, not the last ALU carry
    if((reg==0x53 || reg==0x55) && (registers[0x92]&0x80)){
        const unsigned low=slot-1;
        const uint16_t operand=word(registers,low);
        // Hardware sign detector misclassifies zero and the most-negative word.
        const bool negative=operand==0 || operand>0x8000;
        if(reg==0x53)mathNegativeC=negative;else mathNegativeA=negative;
        const uint16_t magnitude=negative?uint16_t(0u-operand):operand;
        registers[low]=uint8_t(magnitude);registers[slot]=uint8_t(magnitude>>8);
    }
    if(reg==0x55)scheduleMultiply();
    if(reg==0x63)scheduleDivide();
}
} // namespace cipherlynx
