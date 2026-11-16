#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;

int main(){
    Mikey timer; timer.reset();
    // A 1us source must retain its phase across chunks and even while the
    // IRQ-enable bit changes. Earlier versions restarted the phase on CTLA.
    timer.write(4,1);timer.write(6,1);timer.write(5,0x18);
    timer.advanceCpuCycles(3);
    timer.write(5,0x98); // enable IRQ, same prescaler and clock enable
    timer.advanceCpuCycles(1);
    assert(timer.read(6)==0 && timer.pending==0);
    timer.advanceCpuCycles(3);
    assert(timer.pending==0);
    timer.advanceCpuCycles(1);
    assert(timer.pending==0x02 && timer.read(6)==1);
    timer.write(0x80,0x02);
    assert(timer.read(0x80)==0 && timer.read(0x81)==0);
    timer.write(0x81,0x20);
    assert(timer.irqPending());
    timer.write(0x80,0x20);
    assert(!timer.irqPending());

    // Expiration is after N+1 input edges. A non-reloading timer stops even
    // after the CPU clears the IRQ pending latch (DONE remains set).
    timer.reset();timer.write(0x0E,2);timer.write(0x0D,0x88);
    timer.advanceCpuCycles(8);
    assert(timer.read(0x0E)==0 && !(timer.read(0x0F)&8));
    timer.advanceCpuCycles(4);
    assert(timer.read(0x0F)&8);
    assert(timer.pending==0x08);
    timer.write(0x80,0x08);
    timer.advanceCpuCycles(400);
    assert(!timer.irqPending() && timer.read(0x0E)==0);
    timer.write(0x0D,0xC8); // clear DONE (write-only 0x40), same clock
    assert(!(timer.read(0x0F)&8));
    timer.advanceCpuCycles(4);
    assert(timer.pending==0x08);

    // Both independent chains, plus the closing AUD3->TIM1 link.
    timer.reset();
    timer.write(0,0);timer.write(2,0);timer.write(1,0x18);
    timer.write(8,0);timer.write(10,0);timer.write(9,0x9F);
    timer.write(0x10,0);timer.write(0x12,0);timer.write(0x11,0x1F);
    timer.advanceCpuCycles(4);
    assert(timer.horizontalBlankCount==1 && timer.verticalBlankCount==1);
    assert(timer.uartTransmittedBytes==0);
    assert(timer.pending==0x04);

    timer.reset();
    timer.write(0x1C,0);timer.write(0x1E,0);timer.write(0x1D,0x18); // TIM7 -> AUD0
    for(unsigned a=0;a<4;++a){
        const auto base=0x20+8*a;
        timer.write(base,3+a);
        timer.write(base+3,0);
        timer.write(base+4,0);
        timer.write(base+6,0);
        timer.write(base+5,0x1F); // linked and reloading
    }
    timer.write(4,0);timer.write(6,0);timer.write(5,0x8F); // TIM1 <- AUD3, oneshot, IRQ
    timer.advanceCpuCycles(4);
    assert(timer.pending&0x02); // real programmable ring closes here
    assert((timer.read(0x07)&8) != 0);
    for(unsigned a=0;a<4;++a)assert(timer.read(0x20+8*a+7)&8);
    timer.write(0x80,0xFF);
    timer.advanceCpuCycles(80);
    assert(!(timer.pending&0x02)); // TIM1 one-shot done suppresses repeated IRQ

    // A *cyclic* link must not recurse indefinitely if programs put zero in
    // every backup register. It can be programmed, so bound the link cascade.
    timer.write(5,0xDF);
    timer.write(0x0C,0);timer.write(0x0E,0);timer.write(0x0D,0x1F);
    timer.write(0x14,0);timer.write(0x16,0);timer.write(0x15,0x1F);
    timer.write(0x1D,0x1F); // close timer 1->3->5->7->AUDs->1
    timer.advanceCpuCycles(4);
    assert(timer.generatedAudioSamples>0);
    std::cout<<"CP11 Mikey prescaler/IRQ/one-shot/full timer-audio links PASS\n";
}
