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
    registers[0x88]=1; // SUZYHREV, revision 1 (read only).
    for(unsigned i=0;i<16;++i)penMap[i]=static_cast<uint8_t>(i);
    spriteTicksRemaining=0;spriteStarted=false;
    mathTicksRemaining=mathMasterPhase=mathResult=mathAuxiliary=0;
    mathOperation=MathOperation::None;
    mathWarning=mathCarry=unsafeAccess=false;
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
    return registers[reg];
}
void Suzy::scheduleMultiply(){
    const uint16_t a=word(registers,0x54),b=word(registers,0x52);
    if(registers[0x92]&0x80){
        // 16-bit operands interpreted as signed two's-complement values.
        const auto signedA=static_cast<int16_t>(a);
        const auto signedB=static_cast<int16_t>(b);
        mathResult=static_cast<uint32_t>(int32_t(signedA)*int32_t(signedB));
    } else mathResult=uint32_t(a)*uint32_t(b);
    mathAuxiliary=0;
    mathWarning=mathCarry=false;
    mathOperation=MathOperation::Multiply;
    // CPU cycle represents four 16-MHz Suzy clocks; target 44/54 clocks.
    mathTicksRemaining=(registers[0x92]&0x80)?54:44;
    mathMasterPhase=0;
}
void Suzy::scheduleDivide(){
    const uint16_t divisor=word(registers,0x56);
    const uint32_t dividend=dword(registers,0x60);
    mathWarning=(divisor==0);
    mathCarry=false;
    mathResult=divisor?dividend/divisor:0xFFFFFFFFu;
    mathAuxiliary=divisor?dividend%divisor:0;
    mathOperation=MathOperation::Divide;
    // Hardware timing depends on leading zeros. Approximate known latency.
    unsigned leading=0;
    if(divisor)for(uint16_t bit=0x8000;bit && !(divisor&bit);bit>>=1)++leading;
    mathTicksRemaining=176+14*leading;
    mathMasterPhase=0;
}
void Suzy::finishMath(){
    if(mathOperation==MathOperation::Multiply){
        putDword(registers,0x60,mathResult);
        if(registers[0x92]&0x40){
            const auto existing=dword(registers,0x6C);
            const uint64_t wide=uint64_t(existing)+uint64_t(mathResult);
            mathCarry=wide>0xFFFFFFFFull;
            mathWarning=mathCarry;
            putDword(registers,0x6C,static_cast<uint32_t>(wide));
        }
    } else if(mathOperation==MathOperation::Divide){
        putDword(registers,0x52,mathResult);
        putDword(registers,0x6C,mathAuxiliary);
    }
    mathOperation=MathOperation::None;
    mathTicksRemaining=0;
}
void Suzy::advanceCpuCycles(uint64_t cycles){
    if(mathOperation==MathOperation::None)return;
    // Saturate at completion; no overflow even with very large idle steps.
    if(cycles>=((mathTicksRemaining+3)/4)) {
        finishMath();
    } else mathTicksRemaining-=cycles*4;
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
        // An explicit stop cancels the request; a new start restarts at SCBNEXT.
        spriteStarted=false;spriteTicksRemaining=0;
        return;
    }
    // All 16-bit low-byte writes to SCB register slots zero the high byte.
    if(reg<0x30 && !(reg&1))registers[reg+1]=0;
    // Math hardware auto-clears adjacent high byte on low-byte writes.
    if(reg==0x52 || reg==0x54 || reg==0x56 || reg==0x60 || reg==0x62 || reg==0x6C || reg==0x6E)
        registers[reg+1]=0;
    registers[reg]=value;
    if(reg==0x55)scheduleMultiply();
    if(reg==0x63)scheduleDivide();
}
} // namespace cipherlynx
