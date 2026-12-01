#include "CipherLynxCore.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <initializer_list>

namespace cipherlynx {
namespace {
enum class Op : uint8_t {
 NOP,ORA,AND,EOR,ADC,STA,LDA,CMP,SBC,ASL,ROL,LSR,ROR,STX,LDX,DEC,INC,
 BIT,JMP,JSR,RTS,RTI,BRK,CPX,CPY,LDY,STY,BPL,BMI,BVC,BVS,BCC,BCS,BNE,BEQ,BRA,
 CLC,SEC,CLI,SEI,CLV,CLD,SED,TAX,TAY,TXA,TYA,TSX,TXS,PHA,PHP,PLA,PLP,
 INX,INY,DEX,DEY,STZ,TRB,TSB,PHX,PHY,PLX,PLY,INA,DEA,WAI,STP,RMB,SMB,BBR,BBS
};
enum class Mode : uint8_t {IMP,ACC,IMM,ZP,ZPX,ZPY,ABS,ABX,ABY,IZX,IZY,IZP,REL,IND,IAX,ZPR};
struct Def {Op op=Op::NOP;Mode mode=Mode::IMP;uint8_t cycles=2;bool known=false;};
const std::array<Def,256>& decoder() {
    static const auto table=[] {
        std::array<Def,256> t{};
        // Value-initialized descriptor slots may have zero cycle counts;
        // explicitly initialize every opcode to a safe, timed fallback.
        // Unknown opcodes are *not* certified as actual 65SC02 behavior.
        for(auto& entry : t) entry={Op::NOP,Mode::IMP,2};
        auto set=[&](Op o,Mode m,int c,std::initializer_list<int> codes){for(int code:codes)t[code]={o,m,static_cast<uint8_t>(c),true};};
        // The documented NMOS/CMOS instruction intersection, extended below.
        set(Op::ORA,Mode::IMM,2,{0x09});set(Op::ORA,Mode::ZP,3,{0x05});set(Op::ORA,Mode::ZPX,4,{0x15});
        set(Op::ORA,Mode::ABS,4,{0x0D});set(Op::ORA,Mode::ABX,4,{0x1D});set(Op::ORA,Mode::ABY,4,{0x19});set(Op::ORA,Mode::IZX,6,{0x01});set(Op::ORA,Mode::IZY,5,{0x11});set(Op::ORA,Mode::IZP,5,{0x12});
        set(Op::AND,Mode::IMM,2,{0x29});set(Op::AND,Mode::ZP,3,{0x25});set(Op::AND,Mode::ZPX,4,{0x35});
        set(Op::AND,Mode::ABS,4,{0x2D});set(Op::AND,Mode::ABX,4,{0x3D});set(Op::AND,Mode::ABY,4,{0x39});set(Op::AND,Mode::IZX,6,{0x21});set(Op::AND,Mode::IZY,5,{0x31});set(Op::AND,Mode::IZP,5,{0x32});
        set(Op::EOR,Mode::IMM,2,{0x49});set(Op::EOR,Mode::ZP,3,{0x45});set(Op::EOR,Mode::ZPX,4,{0x55});
        set(Op::EOR,Mode::ABS,4,{0x4D});set(Op::EOR,Mode::ABX,4,{0x5D});set(Op::EOR,Mode::ABY,4,{0x59});set(Op::EOR,Mode::IZX,6,{0x41});set(Op::EOR,Mode::IZY,5,{0x51});set(Op::EOR,Mode::IZP,5,{0x52});
        set(Op::ADC,Mode::IMM,2,{0x69});set(Op::ADC,Mode::ZP,3,{0x65});set(Op::ADC,Mode::ZPX,4,{0x75});
        set(Op::ADC,Mode::ABS,4,{0x6D});set(Op::ADC,Mode::ABX,4,{0x7D});set(Op::ADC,Mode::ABY,4,{0x79});set(Op::ADC,Mode::IZX,6,{0x61});set(Op::ADC,Mode::IZY,5,{0x71});set(Op::ADC,Mode::IZP,5,{0x72});
        set(Op::STA,Mode::ZP,3,{0x85});set(Op::STA,Mode::ZPX,4,{0x95});set(Op::STA,Mode::ABS,4,{0x8D});set(Op::STA,Mode::ABX,5,{0x9D});set(Op::STA,Mode::ABY,5,{0x99});set(Op::STA,Mode::IZX,6,{0x81});set(Op::STA,Mode::IZY,6,{0x91});set(Op::STA,Mode::IZP,5,{0x92});
        set(Op::LDA,Mode::IMM,2,{0xA9});set(Op::LDA,Mode::ZP,3,{0xA5});set(Op::LDA,Mode::ZPX,4,{0xB5});set(Op::LDA,Mode::ABS,4,{0xAD});set(Op::LDA,Mode::ABX,4,{0xBD});set(Op::LDA,Mode::ABY,4,{0xB9});set(Op::LDA,Mode::IZX,6,{0xA1});set(Op::LDA,Mode::IZY,5,{0xB1});set(Op::LDA,Mode::IZP,5,{0xB2});
        set(Op::CMP,Mode::IMM,2,{0xC9});set(Op::CMP,Mode::ZP,3,{0xC5});set(Op::CMP,Mode::ZPX,4,{0xD5});set(Op::CMP,Mode::ABS,4,{0xCD});set(Op::CMP,Mode::ABX,4,{0xDD});set(Op::CMP,Mode::ABY,4,{0xD9});set(Op::CMP,Mode::IZX,6,{0xC1});set(Op::CMP,Mode::IZY,5,{0xD1});set(Op::CMP,Mode::IZP,5,{0xD2});
        set(Op::SBC,Mode::IMM,2,{0xE9});set(Op::SBC,Mode::ZP,3,{0xE5});set(Op::SBC,Mode::ZPX,4,{0xF5});set(Op::SBC,Mode::ABS,4,{0xED});set(Op::SBC,Mode::ABX,4,{0xFD});set(Op::SBC,Mode::ABY,4,{0xF9});set(Op::SBC,Mode::IZX,6,{0xE1});set(Op::SBC,Mode::IZY,5,{0xF1});set(Op::SBC,Mode::IZP,5,{0xF2});
        set(Op::ASL,Mode::ACC,2,{0x0A});set(Op::ASL,Mode::ZP,5,{0x06});set(Op::ASL,Mode::ZPX,6,{0x16});set(Op::ASL,Mode::ABS,6,{0x0E});set(Op::ASL,Mode::ABX,7,{0x1E});
        set(Op::ROL,Mode::ACC,2,{0x2A});set(Op::ROL,Mode::ZP,5,{0x26});set(Op::ROL,Mode::ZPX,6,{0x36});set(Op::ROL,Mode::ABS,6,{0x2E});set(Op::ROL,Mode::ABX,7,{0x3E});
        set(Op::LSR,Mode::ACC,2,{0x4A});set(Op::LSR,Mode::ZP,5,{0x46});set(Op::LSR,Mode::ZPX,6,{0x56});set(Op::LSR,Mode::ABS,6,{0x4E});set(Op::LSR,Mode::ABX,7,{0x5E});
        set(Op::ROR,Mode::ACC,2,{0x6A});set(Op::ROR,Mode::ZP,5,{0x66});set(Op::ROR,Mode::ZPX,6,{0x76});set(Op::ROR,Mode::ABS,6,{0x6E});set(Op::ROR,Mode::ABX,7,{0x7E});
        set(Op::STX,Mode::ZP,3,{0x86});set(Op::STX,Mode::ZPY,4,{0x96});set(Op::STX,Mode::ABS,4,{0x8E});
        set(Op::LDX,Mode::IMM,2,{0xA2});set(Op::LDX,Mode::ZP,3,{0xA6});set(Op::LDX,Mode::ZPY,4,{0xB6});set(Op::LDX,Mode::ABS,4,{0xAE});set(Op::LDX,Mode::ABY,4,{0xBE});
        set(Op::DEC,Mode::ZP,5,{0xC6});set(Op::DEC,Mode::ZPX,6,{0xD6});set(Op::DEC,Mode::ABS,6,{0xCE});set(Op::DEC,Mode::ABX,7,{0xDE});
        set(Op::INC,Mode::ZP,5,{0xE6});set(Op::INC,Mode::ZPX,6,{0xF6});set(Op::INC,Mode::ABS,6,{0xEE});set(Op::INC,Mode::ABX,7,{0xFE});
        set(Op::BIT,Mode::ZP,3,{0x24});set(Op::BIT,Mode::ABS,4,{0x2C});set(Op::BIT,Mode::IMM,2,{0x89});set(Op::BIT,Mode::ZPX,4,{0x34});set(Op::BIT,Mode::ABX,4,{0x3C});
        set(Op::JMP,Mode::ABS,3,{0x4C});set(Op::JMP,Mode::IND,6,{0x6C});set(Op::JMP,Mode::IAX,6,{0x7C});
        set(Op::JSR,Mode::ABS,6,{0x20});set(Op::RTS,Mode::IMP,6,{0x60});set(Op::RTI,Mode::IMP,6,{0x40});set(Op::BRK,Mode::IMP,7,{0x00});
        set(Op::CPX,Mode::IMM,2,{0xE0});set(Op::CPX,Mode::ZP,3,{0xE4});set(Op::CPX,Mode::ABS,4,{0xEC});
        set(Op::CPY,Mode::IMM,2,{0xC0});set(Op::CPY,Mode::ZP,3,{0xC4});set(Op::CPY,Mode::ABS,4,{0xCC});
        set(Op::LDY,Mode::IMM,2,{0xA0});set(Op::LDY,Mode::ZP,3,{0xA4});set(Op::LDY,Mode::ZPX,4,{0xB4});set(Op::LDY,Mode::ABS,4,{0xAC});set(Op::LDY,Mode::ABX,4,{0xBC});
        set(Op::STY,Mode::ZP,3,{0x84});set(Op::STY,Mode::ZPX,4,{0x94});set(Op::STY,Mode::ABS,4,{0x8C});
        set(Op::BPL,Mode::REL,2,{0x10});set(Op::BMI,Mode::REL,2,{0x30});set(Op::BVC,Mode::REL,2,{0x50});set(Op::BVS,Mode::REL,2,{0x70});
        set(Op::BCC,Mode::REL,2,{0x90});set(Op::BCS,Mode::REL,2,{0xB0});set(Op::BNE,Mode::REL,2,{0xD0});set(Op::BEQ,Mode::REL,2,{0xF0});set(Op::BRA,Mode::REL,3,{0x80});
        set(Op::CLC,Mode::IMP,2,{0x18});set(Op::SEC,Mode::IMP,2,{0x38});set(Op::CLI,Mode::IMP,2,{0x58});set(Op::SEI,Mode::IMP,2,{0x78});set(Op::CLV,Mode::IMP,2,{0xB8});set(Op::CLD,Mode::IMP,2,{0xD8});set(Op::SED,Mode::IMP,2,{0xF8});
        set(Op::TAX,Mode::IMP,2,{0xAA});set(Op::TAY,Mode::IMP,2,{0xA8});set(Op::TXA,Mode::IMP,2,{0x8A});set(Op::TYA,Mode::IMP,2,{0x98});set(Op::TSX,Mode::IMP,2,{0xBA});set(Op::TXS,Mode::IMP,2,{0x9A});
        set(Op::PHA,Mode::IMP,3,{0x48});set(Op::PHP,Mode::IMP,3,{0x08});set(Op::PLA,Mode::IMP,4,{0x68});set(Op::PLP,Mode::IMP,4,{0x28});
        set(Op::INX,Mode::IMP,2,{0xE8});set(Op::INY,Mode::IMP,2,{0xC8});set(Op::DEX,Mode::IMP,2,{0xCA});set(Op::DEY,Mode::IMP,2,{0x88});
        set(Op::STZ,Mode::ZP,3,{0x64});set(Op::STZ,Mode::ZPX,4,{0x74});set(Op::STZ,Mode::ABS,4,{0x9C});set(Op::STZ,Mode::ABX,5,{0x9E});
        set(Op::TRB,Mode::ZP,5,{0x14});set(Op::TRB,Mode::ABS,6,{0x1C});set(Op::TSB,Mode::ZP,5,{0x04});set(Op::TSB,Mode::ABS,6,{0x0C});
        set(Op::PHX,Mode::IMP,3,{0xDA});set(Op::PHY,Mode::IMP,3,{0x5A});set(Op::PLX,Mode::IMP,4,{0xFA});set(Op::PLY,Mode::IMP,4,{0x7A});
        set(Op::INA,Mode::IMP,2,{0x1A});set(Op::DEA,Mode::IMP,2,{0x3A});
        set(Op::WAI,Mode::IMP,3,{0xCB});set(Op::STP,Mode::IMP,3,{0xDB});
        // Rockwell extensions: bit operations, available on the documented 65SC02 family.
        for(int bit=0;bit<8;++bit) {
            t[0x07+bit*0x10]={Op::RMB,Mode::ZP,5,true};t[0x87+bit*0x10]={Op::SMB,Mode::ZP,5,true};
            t[0x0F+bit*0x10]={Op::BBR,Mode::ZPR,5,true};t[0x8F+bit*0x10]={Op::BBS,Mode::ZPR,5,true};
        }
        // Official 65C02 implied NOP must explicitly have a two-cycle cost.
        set(Op::NOP,Mode::IMP,2,{0xEA});
        // Legal CMOS NOP encodings with operands, including WDC standardized NOPs.
        set(Op::NOP,Mode::IMM,2,{0x02,0x22,0x42,0x62,0x82,0xC2,0xE2});
        set(Op::NOP,Mode::ZP,3,{0x44});set(Op::NOP,Mode::ZPX,4,{0x54,0xD4,0xF4});
        set(Op::NOP,Mode::ABS,4,{0x5C});set(Op::NOP,Mode::ABX,4,{0xDC,0xFC});
        // Hardware-observed reserved one-byte NOPs; keep explicit WAI/STP
        // extensions pending independent model-specific verification.
        for(int i=0;i<16;++i){set(Op::NOP,Mode::IMP,1,{i*16+3});
            if(i!=12 && i!=13)set(Op::NOP,Mode::IMP,1,{i*16+11});}
        return t;
    }();
    return table;
}
}
void Cpu65SC02::reset(MemoryBus& b) {
    a=x=y=0;p=0x24;sp=0xFD;ticks=0;fallbackOpcodes=0;waiting=stopped=false;fetchStreamOpen=false;irqPollBlocked=false;lastMasterTicks=0;masterTicks=0;
    const unsigned lo=b.read(0xFFFC);pc=static_cast<uint16_t>(lo | (static_cast<unsigned>(b.read(0xFFFD))<<8));
}
void Cpu65SC02::interrupt(MemoryBus& b,bool nmi,CycleSink sink,void* context) {
    lastMasterTicks=0;
    if(stopped)return;
    if(!nmi && (p&4)) {waiting=false;return;}
    waiting=false;
    auto clock=[&](){if(sink)sink(context,5);};
    clock();clock();
    auto push=[&](uint8_t v){clock();b.write(static_cast<uint16_t>(0x100|sp--),v);};
    push(static_cast<uint8_t>(pc>>8));push(static_cast<uint8_t>(pc));push(static_cast<uint8_t>((p|0x20)&~0x10));
    p=static_cast<uint8_t>((p|0x24)&~0x08);
    auto v=static_cast<uint16_t>(nmi?0xFFFA:0xFFFE);
    clock();const unsigned lo=b.read(v);clock();pc=static_cast<uint16_t>(lo|(static_cast<unsigned>(b.read(static_cast<uint16_t>(v+1)))<<8));
    ticks+=7;fetchStreamOpen=false;irqPollBlocked=false;lastMasterTicks=35;masterTicks+=35;
}
unsigned Cpu65SC02::step(MemoryBus& b,CycleSink sink,void* context) {
    if(stopped||waiting)return 0;
    constexpr uint8_t C=1,Z=2,I=4,D=8,B=16,U=32,V=64,N=128;
    unsigned elapsed=0,busCycles=0;
    auto clock=[&](unsigned n){++busCycles;elapsed+=n;if(sink)sink(context,n);};
    auto idle=[&](){clock(5);};
    auto fetch=[&]() -> uint8_t {
        const uint16_t at=pc++;
        const bool memory=b.instructionMemory(at);
        const bool fast=memory && fetchStreamOpen && !(b.mapctl()&0x80) && (at&15);
        clock(fast?4:b.minimumReadTicks(at));
        fetchStreamOpen=memory;
        return b.read(at);
    };
    auto readData=[&](uint16_t at){fetchStreamOpen=false;clock(b.minimumReadTicks(at));return b.read(at);};
    auto writeData=[&](uint16_t at,uint8_t value){fetchStreamOpen=false;clock(5);b.write(at,value);};
    const uint8_t code=fetch();Def d=decoder()[code];
    if((!b.lynxII() && ((code&0x0F)==7 || (code&0x0F)==15)) ||
       (!diagnosticWaitStop && (code==0xCB || code==0xDB)))d={Op::NOP,Mode::IMP,1,true};
    const bool iWasSet=(p&I)!=0;
    if(!d.known)++fallbackOpcodes;
    unsigned cycles=d.cycles;uint16_t addr=0;bool crossed=false;
    auto word=[&]() -> uint16_t {unsigned lo=fetch();return static_cast<uint16_t>(lo|(static_cast<unsigned>(fetch())<<8));};
    auto indirectZp=[&](uint8_t zp)->uint16_t {unsigned lo=readData(zp);return static_cast<uint16_t>(lo|(static_cast<unsigned>(readData(static_cast<uint8_t>(zp+1)))<<8));};
    auto nz=[&](uint8_t v){p=static_cast<uint8_t>((p&~(N|Z))|(v==0?Z:0)|(v&N));};
    auto cmp=[&](uint8_t lhs,uint8_t rhs){const int diff=lhs-rhs;p=static_cast<uint8_t>((p&~C)|(lhs>=rhs?C:0));nz(static_cast<uint8_t>(diff));};
    auto push=[&](uint8_t v){writeData(static_cast<uint16_t>(0x100|sp--),v);};
    auto pull=[&]()->uint8_t{return readData(static_cast<uint16_t>(0x100|++sp));};
    int8_t rel=0;uint8_t bitBranchValue=0;
    switch(d.mode) {
        case Mode::IMP:case Mode::ACC:break;
        case Mode::IMM:addr=fetch();break;
        case Mode::ZP:addr=fetch();break;
        case Mode::ZPX:addr=static_cast<uint8_t>(fetch()+x);idle();break;
        case Mode::ZPY:addr=static_cast<uint8_t>(fetch()+y);idle();break;
        case Mode::ABS:addr=d.op==Op::JSR?fetch():word();break;
        case Mode::ABX:{uint16_t base=word();addr=static_cast<uint16_t>(base+x);crossed=(base&0xFF00)!=(addr&0xFF00);break;}
        case Mode::ABY:{uint16_t base=word();addr=static_cast<uint16_t>(base+y);crossed=(base&0xFF00)!=(addr&0xFF00);break;}
        case Mode::IZX:{uint8_t zp=static_cast<uint8_t>(fetch()+x);idle();addr=indirectZp(zp);break;}
        case Mode::IZY:{uint16_t base=indirectZp(fetch());addr=static_cast<uint16_t>(base+y);crossed=(base&0xFF00)!=(addr&0xFF00);break;}
        case Mode::IZP:addr=indirectZp(fetch());break;
        case Mode::REL:rel=static_cast<int8_t>(fetch());break;
        case Mode::IND:{uint16_t ptr=word();unsigned lo=readData(ptr);addr=static_cast<uint16_t>(lo|(static_cast<unsigned>(readData(static_cast<uint16_t>(ptr+1)))<<8));break;}
        case Mode::IAX:{uint16_t ptr=static_cast<uint16_t>(word()+x);unsigned lo=readData(ptr);addr=static_cast<uint16_t>(lo|(static_cast<unsigned>(readData(static_cast<uint16_t>(ptr+1)))<<8));break;}
        case Mode::ZPR:addr=fetch();bitBranchValue=readData(addr);rel=static_cast<int8_t>(fetch());idle();break;
    }
    auto branch=[&](bool take) {
        if(!take)return;
        uint16_t before=pc;pc=static_cast<uint16_t>(pc+rel);
        if(rel)fetchStreamOpen=false;
        ++cycles;if((before&0xFF00)!=(pc&0xFF00))++cycles;
    };
    // Page penalties are for read/ALU instructions, not stores/RMW.
    bool reading=(d.op==Op::LDA||d.op==Op::LDX||d.op==Op::LDY||d.op==Op::ORA||d.op==Op::AND||d.op==Op::EOR||d.op==Op::ADC||d.op==Op::SBC||d.op==Op::CMP||d.op==Op::CPX||d.op==Op::CPY||d.op==Op::BIT);
    if(reading&&crossed)++cycles;
    if((d.mode==Mode::ABX || d.mode==Mode::ABY || d.mode==Mode::IZY) &&
       ((reading && crossed) || (!reading && d.op!=Op::NOP)))idle();
    // CMOS RMW performs a second read (not an idle or dummy write).
    // It can trigger peripheral side effects and incur the register DTACK.
    auto rd=[&]()->uint8_t{return d.mode==Mode::IMM?static_cast<uint8_t>(addr):readData(addr);};
    switch(d.op) {
      case Op::ORA:a|=rd();nz(a);break;
      case Op::AND:a&=rd();nz(a);break;
      case Op::EOR:a^=rd();nz(a);break;
      case Op::ADC:case Op::SBC:{
        uint8_t value=rd();bool subtract=d.op==Op::SBC;
        const bool carryIn=(p&C)!=0;
        unsigned rhs=subtract?(value^0xFFu):value;
        unsigned sum=static_cast<unsigned>(a)+rhs+(carryIn?1u:0u);
        const uint8_t binary=static_cast<uint8_t>(sum);
        bool overflow=((~(a^static_cast<uint8_t>(rhs))&(a^binary)&0x80)!=0);
        if(p&D) {
            if(!subtract) {
                unsigned lo=(a&15)+(value&15)+(carryIn?1u:0u);
                unsigned hi=(a>>4)+(value>>4);
                if(lo>9){lo+=6;++hi;}
                if(hi>9)hi+=6;
                sum=(hi<<4)|(lo&15);
                p=static_cast<uint8_t>((p&~C)|((hi>15)?C:0));
            } else {
                int lo=(a&15)-(value&15)-(carryIn?0:1);
                int hi=(a>>4)-(value>>4);
                if(lo<0){lo-=6;--hi;}
                if(hi<0)hi-=6;
                // Signed left shift of a negative hi is UB in C++. Preserve its
                // low byte via signed arithmetic and derive C from binary borrow.
                sum=static_cast<unsigned>(hi*16+(lo&15));
                p=static_cast<uint8_t>((p&~C)|((static_cast<unsigned>(a)+static_cast<unsigned>(value^0xFFu)+(carryIn?1u:0u))>255?C:0));
            }
            ++cycles; // CMOS decimal mode takes an extra cycle.
        } else p=static_cast<uint8_t>((p&~C)|(sum>255?C:0));
        a=static_cast<uint8_t>(sum);p=static_cast<uint8_t>((p&~V)|(overflow?V:0));nz(a);break;
      }
      case Op::STA:writeData(addr,a);break;
      case Op::LDA:a=rd();nz(a);break;
      case Op::CMP:cmp(a,rd());break;
      case Op::ASL:case Op::ROL:case Op::LSR:case Op::ROR:{
          uint8_t v=d.mode==Mode::ACC?a:rd();unsigned oldCarry=(p&C)?1:0;
          bool carry=(d.op==Op::ASL||d.op==Op::ROL)?((v&0x80)!=0):((v&1)!=0);
          if(d.op==Op::ASL)v=static_cast<uint8_t>(v<<1);
          else if(d.op==Op::ROL)v=static_cast<uint8_t>((v<<1)|oldCarry);
          else if(d.op==Op::LSR)v=static_cast<uint8_t>(v>>1);
          else v=static_cast<uint8_t>((v>>1)|(oldCarry<<7));
          p=static_cast<uint8_t>((p&~C)|(carry?C:0));nz(v);
          if(d.mode==Mode::ACC)a=v;else {(void)readData(addr);writeData(addr,v);}break;
      }
      case Op::STX:writeData(addr,x);break;
      case Op::LDX:x=rd();nz(x);break;
      case Op::DEC:case Op::INC:{uint8_t v=static_cast<uint8_t>(rd()+(d.op==Op::INC?1:-1));(void)readData(addr);writeData(addr,v);nz(v);break;}
      case Op::BIT:{uint8_t v=rd();p=static_cast<uint8_t>((p&~Z)|((a&v)?0:Z));if(d.mode!=Mode::IMM)p=static_cast<uint8_t>((p&~(N|V))|(v&(N|V)));break;}
      case Op::JMP:pc=addr;break;
      case Op::JSR:{uint16_t ret=pc;idle();push(static_cast<uint8_t>(ret>>8));push(static_cast<uint8_t>(ret));pc=static_cast<uint16_t>(addr|(unsigned(fetch())<<8));fetchStreamOpen=false;break;}
      case Op::RTS:{idle();idle();unsigned lo=pull();pc=static_cast<uint16_t>((lo|(static_cast<unsigned>(pull())<<8))+1);break;}
      case Op::RTI:{idle();idle();p=static_cast<uint8_t>(pull()|U);unsigned lo=pull();pc=static_cast<uint16_t>(lo|(static_cast<unsigned>(pull())<<8));break;}
      case Op::BRK:{fetch();push(static_cast<uint8_t>(pc>>8));push(static_cast<uint8_t>(pc));push(static_cast<uint8_t>(p|U|B));p=static_cast<uint8_t>((p|I|U)&~D);const unsigned lo=readData(0xFFFE);pc=static_cast<uint16_t>(lo|(static_cast<unsigned>(readData(0xFFFF))<<8));break;}
      case Op::CPX:cmp(x,rd());break;case Op::CPY:cmp(y,rd());break;
      case Op::LDY:y=rd();nz(y);break;case Op::STY:writeData(addr,y);break;
      case Op::BPL:branch(!(p&N));break;case Op::BMI:branch(p&N);break;
      case Op::BVC:branch(!(p&V));break;case Op::BVS:branch(p&V);break;
      case Op::BCC:branch(!(p&C));break;case Op::BCS:branch(p&C);break;
      case Op::BNE:branch(!(p&Z));break;case Op::BEQ:branch(p&Z);break;
      case Op::BRA:branch(true);--cycles;break; // base 3, unconditional branch 3 or 4
      case Op::CLC:p&=static_cast<uint8_t>(~C);break;case Op::SEC:p|=C;break;
      case Op::CLI:p&=static_cast<uint8_t>(~I);break;case Op::SEI:p|=I;break;
      case Op::CLV:p&=static_cast<uint8_t>(~V);break;case Op::CLD:p&=static_cast<uint8_t>(~D);break;case Op::SED:p|=D;break;
      case Op::TAX:x=a;nz(x);break;case Op::TAY:y=a;nz(y);break;
      case Op::TXA:a=x;nz(a);break;case Op::TYA:a=y;nz(a);break;
      case Op::TSX:x=sp;nz(x);break;case Op::TXS:sp=x;break;
      case Op::PHA:idle();push(a);break;case Op::PHP:idle();push(static_cast<uint8_t>(p|B|U));break;
      case Op::PLA:idle();idle();a=pull();nz(a);break;case Op::PLP:idle();idle();p=static_cast<uint8_t>(pull()|U);break;
      case Op::INX:++x;nz(x);break;case Op::INY:++y;nz(y);break;
      case Op::DEX:--x;nz(x);break;case Op::DEY:--y;nz(y);break;
      case Op::STZ:writeData(addr,0);break;
      case Op::TRB:case Op::TSB:{uint8_t v=rd();(void)readData(addr);p=static_cast<uint8_t>((p&~Z)|((v&a)?0:Z));writeData(addr,d.op==Op::TRB?static_cast<uint8_t>(v&~a):static_cast<uint8_t>(v|a));break;}
      case Op::PHX:idle();push(x);break;case Op::PHY:idle();push(y);break;
      case Op::PLX:idle();idle();x=pull();nz(x);break;case Op::PLY:idle();idle();y=pull();nz(y);break;
      case Op::INA:++a;nz(a);break;case Op::DEA:--a;nz(a);break;
      case Op::WAI:waiting=true;break;case Op::STP:stopped=true;break;
      case Op::RMB:case Op::SMB:{unsigned bit=(code>>4)&7;uint8_t v=rd();(void)readData(addr);writeData(addr,d.op==Op::RMB?static_cast<uint8_t>(v&~(1u<<bit)):static_cast<uint8_t>(v|(1u<<bit)));break;}
      case Op::BBR:case Op::BBS:{unsigned bit=(code>>4)&7;bool present=(bitBranchValue&(1u<<bit))!=0;branch(present==(d.op==Op::BBS));break;}
      case Op::NOP:break;
    }
    // IRQ polling occurs before the final cycle. CLI/PLP enabling IRQs
    // defers entry until after a subsequent polling instruction. One-cycle
    // reserved NOPs have no polling cycle, so a whole run defers service.
    irqPollBlocked=cycles==1 || ((d.op==Op::CLI || d.op==Op::PLP) && iWasSet && !(p&I));
    // Remaining internal cycles (e.g. branch, decimal adjust) have no
    // externally visible memory transaction in this interpreter.
    while(busCycles<cycles)idle();
    p|=U;ticks+=cycles;
    lastMasterTicks=elapsed;masterTicks+=lastMasterTicks;
    return cycles;
}
} // namespace cipherlynx
