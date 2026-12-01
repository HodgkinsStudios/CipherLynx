// CP15 Suzy sprite engine: scheduled SCB and compressed-source-row fetches,
// with masked nibble/pixel bus transactions and collision readback at commit.
// A compressed row is still decoded on a bounded shadow RAM image before its
// pixel operations are scheduled; this is not a per-master-tick FIFO sequencer.
#include "CipherLynxCore.hpp"
#include <array>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace cipherlynx {
namespace {
uint16_t ramWord(const MemoryBus& b,uint16_t a){
    return static_cast<uint16_t>(unsigned(b.peekRam(a)) | (unsigned(b.peekRam(static_cast<uint16_t>(a+1)))<<8));
}
uint16_t regWord(const Suzy& s,unsigned a){
    return static_cast<uint16_t>(unsigned(s.registers[a]) | (unsigned(s.registers[a+1])<<8));
}
// SCB DMA loads the shared physical register array, without CPU write strobes.
void latchWord(Suzy& s,unsigned a,uint16_t v){
    s.registers[a]=uint8_t(v);s.registers[a+1]=uint8_t(v>>8);
}
void latchScbPrefix(Suzy& s,uint16_t scb,uint8_t c0,uint8_t c1,uint8_t coll,uint16_t next){
    latchWord(s,0x2c,scb);latchWord(s,0x10,next);
    s.registers[0x80]=c0;s.registers[0x81]=c1;s.registers[0x82]=coll;
}
void latchScbBody(Suzy& s,uint16_t data,uint16_t x,uint16_t y,unsigned reload,
                  uint16_t hsize,uint16_t vsize,uint16_t stretch,uint16_t tilt){
    latchWord(s,0x12,data);latchWord(s,0x14,x);latchWord(s,0x16,y);
    if(reload){latchWord(s,0x18,hsize);latchWord(s,0x1a,vsize);}
    if(reload>=2)latchWord(s,0x1c,stretch);
    if(reload>=3)latchWord(s,0x1e,tilt);
}
unsigned firstQuadrant(uint8_t ctl1){
    const unsigned q=ctl1&3;return q==0?0:q==2?1:q==3?2:3;
}
bool drawsLeft(unsigned quadrant,uint8_t ctl0){
    return (quadrant==2||quadrant==3)!=((ctl0&0x20)!=0);
}
bool drawsUp(unsigned quadrant,uint8_t ctl0){
    return (quadrant==1||quadrant==2)!=((ctl0&0x10)!=0);
}
// The sizing ALU consumes the high byte and keeps the fractional low byte.
unsigned scaleCount(uint32_t& accumulator,uint16_t size){
    const uint16_t sum=static_cast<uint16_t>(accumulator+size);
    accumulator=sum&255;return sum>>8;
}
int signedWindowDelta(uint16_t pos,uint16_t offset){
    int result=(pos-offset)&511;
    return result>=256?result-512:result;
}
struct Bits {
    const MemoryBus& bus;
    uint16_t start;
    unsigned length;
    unsigned pos=0;
    bool get(unsigned count,unsigned& v){
        if(count>16 || pos+count>length*8)return false;
        v=0;
        for(unsigned i=0;i<count;++i){
            auto address=static_cast<uint16_t>(start+(pos/8));
            auto bit=(bus.peekRam(address)>>(7-(pos%8)))&1;
            v=(v<<1)|bit;
            ++pos;
        }
        return true;
    }
};
}
Machine::SpriteDmaState Machine::initialSpriteState() const {
    SpriteDmaState state{};
    state.scb=regWord(suzy_,0x10);
    state.hsize=regWord(suzy_,0x18);
    state.vsize=regWord(suzy_,0x1A);
    state.stretch=regWord(suzy_,0x1C);
    state.tilt=regWord(suzy_,0x1E);
    return state;
}
Machine::SpriteReport Machine::renderSpriteSlice(SpriteDmaState& state){
    SpriteReport report{};
    if(!canExecute() || !state.valid) {report.supported=false;return report;}
    const auto videoBase=regWord(suzy_,0x08);
    const auto collisionBase=regWord(suzy_,0x0A);
    const auto collisionOffset=regWord(suzy_,0x24); // signed offset, modulo 65536
    const bool collisionDisabled=(suzy_.registers[0x92]&0x20)!=0;
    const bool everon=(suzy_.registers[0x91]&0x04)!=0;
    const auto hoff=regWord(suzy_,0x04),voff=regWord(suzy_,0x06);
    const uint16_t scb=state.scb;
    if((scb&0xFF00)==0 || state.visitedCount>=state.visited.size()){
        report.supported=false;state.valid=false;return report;
    }
    for(unsigned i=0;i<state.visitedCount;++i)
        if(state.visited[i]==scb){report.supported=false;state.valid=false;return report;}
    state.visited[state.visitedCount++]=scb;
    uint16_t& hsize=state.hsize;
    uint16_t& vsize=state.vsize;
    uint16_t& stretch=state.stretch;
    uint16_t& tilt=state.tilt;
    uint32_t totalSourceLines=0;
    {
        const uint16_t currentScb=scb;
        const uint8_t ctl0=bus_.peekRam(scb);
        const uint8_t ctl1=bus_.peekRam(static_cast<uint16_t>(scb+1));
        const uint8_t sprcoll=bus_.peekRam(static_cast<uint16_t>(scb+2));
        const uint8_t spriteType=ctl0&7;
        const unsigned bpp=((ctl0>>6)&3)+1;
        const auto next=ramWord(bus_,static_cast<uint16_t>(scb+3));
        latchScbPrefix(suzy_,scb,ctl0,ctl1,sprcoll,next);
        if(ctl1&4){ // SKIP only loads first five bytes; size/palette unchanged.
            ++report.sprites;
            state.scb=next;
            return report;
        }
        const auto data=ramWord(bus_,static_cast<uint16_t>(scb+5));
        const auto x=ramWord(bus_,static_cast<uint16_t>(scb+7));
        const auto y=ramWord(bus_,static_cast<uint16_t>(scb+9));
        uint16_t scbOffset=11;
        const unsigned reload=(ctl1>>4)&3;
        if(reload){
            hsize=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;
            vsize=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;
        }
        if(reload>=2){stretch=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;}
        if(reload>=3){tilt=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;}
        latchScbBody(suzy_,data,x,y,reload,hsize,vsize,stretch,tilt);
        if(!(ctl1&8)){
            // Real Suzy's colour mapping is a 16-nibble palette in the SCB.
            // E21: a palette beginning at xxFA leaves pen C-F latched.
            const unsigned paletteBytes=((scb+scbOffset)&0xff)==0xfa?6:8;
            for(unsigned i=0;i<paletteBytes;++i){
                const uint8_t packed=bus_.peekRam(static_cast<uint16_t>(scb+scbOffset+i));
                suzy_.penMap[2*i]=static_cast<uint8_t>(packed>>4);
                suzy_.penMap[2*i+1]=packed&15;
            }
        }
        ++report.sprites;
        state.scb=next;
        // The obsolete shifter sizing algorithm is unsupported. The tested
        // mode is the normal adder sizing algorithm (SPRCTL1 bit 6 = 0).
        if(ctl1&0x40){
            report.supported=false;return report;
        }
        uint16_t line=data;
        const unsigned first=firstQuadrant(ctl1);
        unsigned quadrant=first;
        unsigned sourceY=0;
        // Vertical offset follows drawing direction. The horizontal offset is
        // loaded for both directions (hardware-measured flipped CRC case).
        uint32_t verticalAcc=drawsUp(quadrant,ctl0)?0:regWord(suzy_,0x2A);
        uint16_t activeHsize=hsize, activeVsize=vsize,tiltAccum=0;
        int32_t tiltPosition=0; // HPOSSTRT accumulates successive tilt steps
        uint8_t highestCollision=0;
        bool anyOnScreen=false;
        const bool canDetectCollision=(spriteType==2||spriteType==3||spriteType==4||spriteType==6||spriteType==7) &&
            !(sprcoll&0x20) && !collisionDisabled;
        const bool canWriteCollision=(spriteType!=1 && spriteType!=5) && !(sprcoll&0x20) && !collisionDisabled;
        const uint8_t collNumber=sprcoll&15;
        // Max 2048 source lines total across all quadrants, even malformed RAM.
        bool terminated=false;
        for(unsigned lines=0;lines<2048;++lines){
            if(++totalSourceLines>4096){report.supported=false;return report;}
            const uint8_t count=bus_.peekRam(line);
            if(count==0){terminated=true;break;}
            if(count==1){
                quadrant=(quadrant+1)&3;sourceY=0;
                verticalAcc=drawsUp(quadrant,ctl0)?0:regWord(suzy_,0x2A);
                tiltAccum=0;tiltPosition=0;
                activeHsize=hsize;activeVsize=vsize;
                line=static_cast<uint16_t>(line+1);
                continue;
            }
            Bits bits{bus_,static_cast<uint16_t>(line+1),unsigned(count-1)};
            std::vector<uint8_t> pens;
            pens.reserve(512);
            auto append=[&](unsigned n,unsigned pen){
                for(unsigned z=0;z<n && pens.size()<512;++z)pens.push_back(static_cast<uint8_t>(pen));
            };
            if(ctl1&0x80){ // whole line literal; final complete pen is hardware padding
                unsigned pen=0;
                while(bits.pos+bpp<bits.length*8 && pens.size()<512){
                    bits.get(bpp,pen);append(1,pen);
                }
            } else {
                // Hardware packet: [literal:1][(count-1):4][pixel or pixels].
                while(bits.pos+5<=bits.length*8 && pens.size()<512){
                    unsigned type=0,length=0;
                    if(!bits.get(1,type)||!bits.get(4,length))break;
                    if(!type && !length)break; // five-bit end-of-line marker
                    ++length;
                    if(type){
                        for(unsigned z=0;z<length;++z){
                            unsigned value=0;
                            if(!bits.get(bpp,value))break;
                            append(1,value);
                        }
                    } else {
                        unsigned value=0;if(!bits.get(bpp,value))break;
                        append(length,value);
                    }
                }
            }
            const bool upward=drawsUp(quadrant,ctl0);
            const bool leftward=drawsLeft(quadrant,ctl0);
            // The first quadrant owns the reference row/column. Other
            // directions begin one pixel away so quadrants do not overlap.
            const int quadY=upward!=drawsUp(first,ctl0)?(upward?-1:1):0;
            const int quadX=leftward!=drawsLeft(first,ctl0)?(leftward?-1:1):0;
            const int relativeY=signedWindowDelta(y,voff)+quadY;
            // Fixed-point output count with one source row per vertical unit;
            // source lines are expanded into destination rows when vsize>0x100.
            const unsigned repetitions=scaleCount(verticalAcc,activeVsize);
            for(unsigned ry=0;ry<repetitions && ry<512;++ry){
                int dy=relativeY+(upward?-1:1)*static_cast<int>(sourceY++);
                if(dy>=0 && dy<kScreenHeight){
                    uint32_t hAccum=regWord(suzy_,0x28);
                    int dxStart=signedWindowDelta(static_cast<uint16_t>(x+tiltPosition),hoff)+quadX;
                    unsigned targetX=0;
                    for(auto penIndex:pens){
                        const unsigned repeat=scaleCount(hAccum,activeHsize);
                        const uint8_t pen=suzy_.penMap[penIndex];
                        for(unsigned n=0;n<repeat && n<512;++n,++targetX){
                            const int dx=dxStart+(leftward?-1:1)*static_cast<int>(targetX);
                            if(dx<0||dx>=kScreenWidth)continue;
                            // Pen 0 is transparent except for background sprites.
                            // Pen F is invisible in boundary modes, but still
                            // collides. Pen E is shadow/non-colliding for types
                            // 0,2,6,7. Background 0/1 paint pen 0 opaquely.
                            const bool visible=(pen!=0 || spriteType==0 || spriteType==1) &&
                                !((spriteType==2 || spriteType==3) && pen==15);
                            const bool collidable=(pen!=0 || spriteType==0) &&
                                !((spriteType==0 || spriteType==2 || spriteType==6 || spriteType==7) && pen==14);
                            anyOnScreen=true; // Geometric coverage, including transparent pixels.
                            if(visible){
                                const auto address=static_cast<uint16_t>(videoBase+dy*80+(dx/2));
                                // Schedule only the target pixel nibble. The
                                // neighbor can change after this SCB was decoded;
                                // XOR must also read the value at commit time.
                                const uint8_t mask=(dx&1)?0x0F:0xF0;
                                const uint8_t value=(dx&1)?pen:static_cast<uint8_t>(pen<<4);
                                bus_.pokeRamMasked(address,mask,value,spriteType==6);
                                ++report.pixels;
                            }
                            if(canWriteCollision && collidable){
                                const auto address=static_cast<uint16_t>(collisionBase+dy*80+(dx/2));
                                const uint8_t old=bus_.peekRam(address);
                                const uint8_t previous=(dx&1)?(old&15):(old>>4);
                                if(canDetectCollision)highestCollision=std::max(highestCollision,previous);
                                const uint8_t mask=(dx&1)?0x0F:0xF0;
                                const uint8_t value=(dx&1)?collNumber:static_cast<uint8_t>(collNumber<<4);
                                bus_.pokeRamMasked(address,mask,value);
                            }
                        }
                    }
                }
                // Consume the signed integer tilt; retain only its fraction.
                // Both transforms also advance for clipped destination rows.
                if(reload>=3){
                    tiltAccum=static_cast<uint16_t>(tiltAccum+tilt);
                    tiltPosition+=static_cast<int8_t>(tiltAccum>>8);
                    tiltAccum&=255;
                }
                if(reload>=2){
                    activeHsize=static_cast<uint16_t>(activeHsize+stretch);
                    if(suzy_.registers[0x92]&0x10)
                        activeVsize=static_cast<uint16_t>(activeVsize+stretch);
                }
            }
            ++report.lines;
            line=static_cast<uint16_t>(line+count);
        }
        if(!terminated){report.supported=false;return report;}
        const auto depository=static_cast<uint16_t>(currentScb+collisionOffset);
        const uint8_t offscreen=(everon&&!anyOnScreen)?0x80:0;
        if(canDetectCollision)bus_.pokeRam(depository,static_cast<uint8_t>(highestCollision|offscreen));
        else if(everon)bus_.pokeRamMasked(depository,0x80,offscreen);
    }
    return report;
}
// Incremental source-row renderer. This is still an approximate bus timing
// model: one compressed row is fetched/decoded at a time, then its individual
// RAM write transactions become visible over scheduled DMA cycles. Unlike the
// old full-SCB planner, source data for later rows is NOT read ahead.
Machine::SpriteReport Machine::renderSpriteRowSlice(SpriteDmaState& state){
    SpriteReport report{};
    if(!canExecute() || !state.valid){report.supported=false;return report;}
    auto& w=state.row;
    if(!w.active){
        const uint16_t scb=state.scb;
        if((scb&0xFF00)==0 || state.visitedCount>=state.visited.size()){
            state.valid=false;report.supported=false;return report;
        }
        for(unsigned i=0;i<state.visitedCount;++i){
            if(state.visited[i]==scb){state.valid=false;report.supported=false;return report;}
        }
        state.visited[state.visitedCount++]=scb;
        w={};
        w.currentScb=scb;
        w.ctl0=bus_.peekRam(scb);
        w.ctl1=bus_.peekRam(static_cast<uint16_t>(scb+1));
        w.sprcoll=bus_.peekRam(static_cast<uint16_t>(scb+2));
        w.spriteType=w.ctl0&7;
        w.bpp=((w.ctl0>>6)&3)+1;
        w.nextScb=ramWord(bus_,static_cast<uint16_t>(scb+3));
        latchScbPrefix(suzy_,scb,w.ctl0,w.ctl1,w.sprcoll,w.nextScb);
        ++report.sprites;
        if(w.ctl1&4){ // SKIP fetches only the five-byte SCB prefix.
            state.scb=w.nextScb;
            return report;
        }
        w.line=ramWord(bus_,static_cast<uint16_t>(scb+5));
        w.x=ramWord(bus_,static_cast<uint16_t>(scb+7));
        w.y=ramWord(bus_,static_cast<uint16_t>(scb+9));
        uint16_t scbOffset=11;
        const unsigned reload=(w.ctl1>>4)&3;
        if(reload){
            state.hsize=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;
            state.vsize=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;
        }
        if(reload>=2){state.stretch=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;}
        if(reload>=3){state.tilt=ramWord(bus_,static_cast<uint16_t>(scb+scbOffset));scbOffset+=2;}
        latchScbBody(suzy_,w.line,w.x,w.y,reload,state.hsize,state.vsize,state.stretch,state.tilt);
        if(!(w.ctl1&8)){
            // E21: a palette beginning at xxFA leaves pen C-F latched.
            const unsigned paletteBytes=((scb+scbOffset)&0xff)==0xfa?6:8;
            for(unsigned i=0;i<paletteBytes;++i){
                const uint8_t packed=bus_.peekRam(static_cast<uint16_t>(scb+scbOffset+i));
                suzy_.penMap[2*i]=static_cast<uint8_t>(packed>>4);
                suzy_.penMap[2*i+1]=packed&15;
            }
        }
        if(w.ctl1&0x40){
            report.supported=false;state.valid=false;return report;
        }
        w.quadrant=firstQuadrant(w.ctl1);
        w.verticalAcc=drawsUp(w.quadrant,w.ctl0)?0:regWord(suzy_,0x2A);
        w.activeHsize=state.hsize;
        w.activeVsize=state.vsize;
        const bool collisionDisabled=(suzy_.registers[0x92]&0x20)!=0;
        w.canDetectCollision=(w.spriteType==2||w.spriteType==3||w.spriteType==4||w.spriteType==6||w.spriteType==7) &&
            !(w.sprcoll&0x20) && !collisionDisabled;
        w.canWriteCollision=(w.spriteType!=1 && w.spriteType!=5) && !(w.sprcoll&0x20) && !collisionDisabled;
        w.everon=(suzy_.registers[0x91]&0x04)!=0;
        w.videoBase=regWord(suzy_,0x08);
        w.collisionBase=regWord(suzy_,0x0A);
        w.collisionOffset=regWord(suzy_,0x24);
        w.hoff=regWord(suzy_,0x04);w.voff=regWord(suzy_,0x06);
        w.active=true;
    }
    if(++w.sourceLines>2048){
        report.supported=false;state.valid=false;return report;
    }
    const uint8_t count=bus_.peekRam(w.line);
    if(!count){
        const auto depository=static_cast<uint16_t>(w.currentScb+w.collisionOffset);
        const uint8_t offscreen=(w.everon&&!w.anyOnScreen)?0x80:0;
        if(w.canDetectCollision)bus_.pokeRam(depository,static_cast<uint8_t>(w.highestCollision|offscreen));
        else if(w.everon)bus_.pokeRamMasked(depository,0x80,offscreen);
        state.scb=w.nextScb;
        w.active=false;
        return report;
    }
    if(count==1){
        w.quadrant=(w.quadrant+1)&3;
        w.sourceY=0;
        w.verticalAcc=drawsUp(w.quadrant,w.ctl0)?0:regWord(suzy_,0x2A);
        w.tiltAccum=0;w.tiltPosition=0;
        w.activeHsize=state.hsize;w.activeVsize=state.vsize;
        ++w.line;
        return report;
    }
    Bits bits{bus_,static_cast<uint16_t>(w.line+1),unsigned(count-1)};
    std::vector<uint8_t> pens;
    pens.reserve(512);
    auto append=[&](unsigned n,unsigned pen){
        for(unsigned z=0;z<n && pens.size()<512;++z)pens.push_back(static_cast<uint8_t>(pen));
    };
    if(w.ctl1&0x80){
        unsigned pen=0;
        while(bits.pos+w.bpp<bits.length*8 && pens.size()<512){
            bits.get(w.bpp,pen);append(1,pen);
        }
    }else{
        while(bits.pos+5<=bits.length*8 && pens.size()<512){
            unsigned type=0,length=0;
            if(!bits.get(1,type)||!bits.get(4,length))break;
            if(!type && !length)break;
            ++length;
            if(type){
                for(unsigned z=0;z<length;++z){
                    unsigned value=0;
                    if(!bits.get(w.bpp,value))break;
                    append(1,value);
                }
            }else{
                unsigned value=0;if(!bits.get(w.bpp,value))break;
                append(length,value);
            }
        }
    }
    const unsigned first=firstQuadrant(w.ctl1);
    const bool upward=drawsUp(w.quadrant,w.ctl0);
    const bool leftward=drawsLeft(w.quadrant,w.ctl0);
    const int quadY=upward!=drawsUp(first,w.ctl0)?(upward?-1:1):0;
    const int quadX=leftward!=drawsLeft(first,w.ctl0)?(leftward?-1:1):0;
    const int relativeY=signedWindowDelta(w.y,w.voff)+quadY;
    const unsigned repetitions=scaleCount(w.verticalAcc,w.activeVsize);
    for(unsigned ry=0;ry<repetitions && ry<512;++ry){
        const int dy=relativeY+(upward?-1:1)*static_cast<int>(w.sourceY++);
        if(dy>=0 && dy<kScreenHeight){
            uint32_t hAccum=regWord(suzy_,0x28);
            const int dxStart=signedWindowDelta(static_cast<uint16_t>(w.x+w.tiltPosition),w.hoff)+quadX;
            unsigned targetX=0;
            for(auto penIndex:pens){
                const unsigned repeat=scaleCount(hAccum,w.activeHsize);
                const uint8_t pen=suzy_.penMap[penIndex];
                for(unsigned n=0;n<repeat && n<512;++n,++targetX){
                    const int dx=dxStart+(leftward?-1:1)*static_cast<int>(targetX);
                    if(dx<0||dx>=kScreenWidth)continue;
                    const bool visible=(pen!=0||w.spriteType==0||w.spriteType==1) &&
                        !((w.spriteType==2||w.spriteType==3)&&pen==15);
                    const bool collidable=(pen!=0 || w.spriteType==0) &&
                        !((w.spriteType==0||w.spriteType==2||w.spriteType==6||w.spriteType==7)&&pen==14);
                    w.anyOnScreen=true; // Geometric coverage, including transparent pixels.
                    if(visible){
                        const auto address=static_cast<uint16_t>(w.videoBase+dy*80+(dx/2));
                        const uint8_t mask=(dx&1)?0x0F:0xF0;
                        const uint8_t value=(dx&1)?pen:static_cast<uint8_t>(pen<<4);
                        bus_.pokeRamMasked(address,mask,value,w.spriteType==6);
                        ++report.pixels;
                    }
                    if(w.canWriteCollision && collidable){
                        const auto address=static_cast<uint16_t>(w.collisionBase+dy*80+(dx/2));
                        // Collision-buffer lookup occurs when this scheduled
                        // RAM transaction runs, not when the compressed row is
                        // decoded. The depository accumulates those live reads.
                        const uint8_t mask=(dx&1)?0x0F:0xF0;
                        const uint8_t value=(dx&1)?(w.sprcoll&15):static_cast<uint8_t>((w.sprcoll&15)<<4);
                        bus_.pokeRamMasked(address,mask,value,false,w.canDetectCollision);
                    }
                }
            }
        }
        const unsigned reload=(w.ctl1>>4)&3;
        if(reload>=3){
            w.tiltAccum=static_cast<uint16_t>(w.tiltAccum+state.tilt);
            w.tiltPosition+=static_cast<int8_t>(w.tiltAccum>>8);
            w.tiltAccum&=255;
        }
        if(reload>=2){
            w.activeHsize=static_cast<uint16_t>(w.activeHsize+state.stretch);
            if(suzy_.registers[0x92]&0x10)
                w.activeVsize=static_cast<uint16_t>(w.activeVsize+state.stretch);
        }
    }
    ++report.lines;
    w.line=static_cast<uint16_t>(w.line+count);
    return report;
}
Machine::SpriteReport Machine::debugRenderSprites(){
    if(!canExecute())return SpriteReport{0,0,0,false};
    // Direct diagnostic helper retains complete-list semantics; scheduled
    // Suzy DMA instead calls renderSpriteRowSlice() at source-row boundaries.
    SpriteDmaState state=initialSpriteState();
    SpriteReport total{};
    while((state.scb&0xFF00)!=0 && state.valid && state.visitedCount<256){
        const SpriteReport slice=renderSpriteSlice(state);
        total.sprites+=slice.sprites;
        total.lines+=slice.lines;
        total.pixels+=slice.pixels;
        if(!slice.supported){total.supported=false;break;}
    }
    if((state.scb&0xFF00)!=0)total.supported=false;
    return total;
}
} // namespace cipherlynx
