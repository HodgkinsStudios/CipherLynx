#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <iostream>
using namespace cipherlynx;
static void frame(unsigned serctl,unsigned byte,unsigned expectedParity){
    Mikey m;m.reset();
    assert(m.uartLineHigh);
    m.write(0x8C,static_cast<uint8_t>(0x80u|serctl));
    m.write(0x8D,static_cast<uint8_t>(byte));
    m.write(0x10,0);m.write(0x12,0);m.write(0x11,0x18);
    std::array<unsigned,11> bits{};
    for(unsigned i=0;i<11;++i){
        m.advanceMasterTicks(15);
        assert(m.uartBitClocks==i);
        m.advanceMasterTicks(1);
        assert(m.uartBitClocks==i+1);
        bits[i]=m.uartLineHigh?1:0;
    }
    assert(bits[0]==0);
    for(unsigned i=0;i<8;++i)assert(bits[i+1]==((byte>>i)&1u));
    assert(bits[9]==expectedParity);
    assert(bits[10]==1);
    assert(m.uartTransmittedBytes==1 && !m.uartTransmitActive);
    assert(m.read(0x8C)==0xA0 && m.pending==0x10);
}
int main(){
    // Byte $A5 has four 1s: even parity=0, odd=1, mark=1, space=0.
    frame(0x11,0xA5,0);
    frame(0x10,0xA5,1);
    frame(0x01,0xA5,1);
    frame(0x00,0xA5,0);
    // Uneven parity data catches accidental hard-coded parity.
    frame(0x11,0x01,1);
    frame(0x10,0x01,0);
    Mikey queued;queued.reset();
    queued.write(0x8C,0x81);
    queued.write(0x8D,0x34);
    queued.write(0x10,0);queued.write(0x12,0);queued.write(0x11,0x18);
    queued.advanceMasterTicks(16);
    assert(queued.uartTransmitActive && queued.uartBitsRemaining==10);
    assert((queued.pending&0x10)!=0); // TX holding register becomes free
    queued.write(0x80,0x10);queued.write(0x8D,0xC3);
    queued.advanceMasterTicks(10*16);
    assert(queued.uartTransmittedBytes==1 && queued.uartHoldingFull);
    queued.advanceMasterTicks(11*16);
    assert(queued.uartTransmittedBytes==2 && !queued.uartTransmitActive);
    assert(queued.uartLineHigh);
    queued.write(0x8C,0x82);
    assert(!queued.uartLineHigh); // TXBRK forces idle low immediately
    queued.write(0x8C,0x80);
    assert(queued.uartLineHigh); // release break restores idle mark
    std::cout<<"CP13 UART Timer4 16MHz start/data/parity/stop, buffered TX and IRQ PASS\n";
}
