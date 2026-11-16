#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace cipherlynx;
int main(){
    // Independent hardware prescalers: source 0..6 = 1,2,4,8,16,32,64us.
    // A zero counter underflows on the first input clock. All timer IRQ
    // sources except number 4 are maskable at their respective bitmap bit.
    for(unsigned source=0;source<7;++source){
        for(unsigned timer=0;timer<8;++timer){
            Mikey m;m.reset();
            const auto base=timer*4;
            m.write(base+0,0);m.write(base+2,0);
            m.write(base+1,static_cast<uint8_t>(0x98u|source));
            const uint64_t edge=16ull<<source;
            m.advanceMasterTicks(edge-1);
            assert(m.timerUnderflows[timer]==0);
            assert(m.pending==0);
            m.advanceMasterTicks(1);
            assert(m.timerUnderflows[timer]==1);
            const auto irq=(timer==4)?0u:(1u<<timer);
            assert(m.pending==irq);
            assert((m.read(base+3)&8)!=0);
            m.write(0x80,static_cast<uint8_t>(irq));
            assert(m.pending==0);
            m.advanceMasterTicks(edge);
            assert(m.timerUnderflows[timer]==2); // backup=0 and reload enabled
            assert(m.pending==irq);
            m.write(0x80,0xff);
            assert(!m.irqPending());
        }
    }
    // Timer 0 -> Timer 2 -> Timer 4 chain: must get one linked input per
    // upstream *underflow*, rather than per source prescaler tick.
    Mikey linked;linked.reset();
    linked.write(0,0);linked.write(2,0);linked.write(1,0x18);
    linked.write(8,1);linked.write(10,1);linked.write(9,0x1F);
    linked.write(16,0);linked.write(18,0);linked.write(17,0x1F);
    linked.advanceMasterTicks(16);
    assert(linked.timerUnderflows[0]==1 && linked.timerUnderflows[2]==0 && linked.timerUnderflows[4]==0);
    linked.advanceMasterTicks(16);
    assert(linked.timerUnderflows[0]==2 && linked.timerUnderflows[2]==1 && linked.timerUnderflows[4]==1);
    linked.advanceMasterTicks(32);
    assert(linked.timerUnderflows[0]==4 && linked.timerUnderflows[2]==2 && linked.timerUnderflows[4]==2);
    // Timer4 timer expiration does not set UART IRQ even with INTENABLE=1.
    Mikey serial;serial.reset();serial.write(16,0);serial.write(18,0);serial.write(17,0x98);
    serial.advanceMasterTicks(160);
    assert(serial.timerUnderflows[4]==10 && serial.pending==0);
    std::cout<<"CP13 seven prescalers x eight IRQ sources, T0-T2-T4 chain and ACK PASS\n";
}
