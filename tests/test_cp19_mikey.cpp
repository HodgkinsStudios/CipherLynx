#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    Mikey m;m.reset();
    for(unsigned i=0;i<16;++i)for(unsigned v=0;v<256;++v){
        m.write(0xA0+i,v);m.write(0xB0+i,v);assert(m.read(0xA0+i)==(v&15));assert(m.read(0xB0+i)==v);
    }
    m.write(0x88,0);assert(m.read(0x88)==1);
    // Hardware test: timer stopped, CTLB BORROW_IN still decrements.
    m.write(0x0E,0x80);m.write(0x0F,0x0A);
    assert(m.read(0x0E)==0x7F && m.read(0x0F)==8);
    m.write(0x0F,0);assert(m.read(0x0F)==0);
    // DONE pre-set prevents one-shot, clears independent of pending IRQ.
    m.write(0x0E,0);m.write(0x0F,8);m.write(0x0D,0x88);
    m.advanceMasterTicks(64);assert(m.timerUnderflows[3]==0);
    m.write(0x0F,0);m.advanceMasterTicks(16);assert(m.pending==8);
    m.write(0x0F,0);assert(m.pending==8);m.write(0x80,8);assert(m.pending==0);
    // RESET_DONE held high permits repetitive zero-count one-shot events.
    m.write(0x0D,0xC8);m.advanceMasterTicks(48);
    assert(m.timerUnderflows[3]==4 && !(m.read(0x0F)&8));
    m.write(0x0D,0x88);m.advanceMasterTicks(48);
    assert(m.timerUnderflows[3]==5 && (m.read(0x0F)&8));
    // Independent timers share phase; enabling at tick 1000 takes 24 ticks
    // until the next 64us edge. CNT writes do not perturb that phase.
    m.reset();m.advanceMasterTicks(1000);m.write(0x19,0x9E);m.advanceMasterTicks(10);
    m.write(0x1A,0);m.advanceMasterTicks(13);assert(!m.timerUnderflows[6]);
    m.advanceMasterTicks(1);assert(m.timerUnderflows[6]==1 && m.pending==64);
    m.reset();m.advanceMasterTicks(13);m.write(0x0D,0x18);m.advanceMasterTicks(1);
    m.write(0x19,0x18);m.advanceMasterTicks(2);
    assert(m.timerUnderflows[3]==1 && m.timerUnderflows[6]==1);
    // Software borrows cascade through a linked successor.
    m.reset();m.write(0x0C,0);m.write(0x0D,0x10);m.write(0x16,1);m.write(0x15,0x9F);
    m.write(0x0F,2);assert(m.read(0x16)==0);m.write(0x0F,2);assert(m.pending==32);
    std::cout<<"CP19 shared divider, CTLB software clocks, RESET_DONE, palette and revision PASS\n";
}
