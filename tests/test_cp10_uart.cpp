#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
#include <iostream>
using namespace cipherlynx;
int main(){
    Mikey m;m.reset();
    assert(m.read(0x8C)==0xA0); // transmitter empty, no receiver connected
    m.write(0x8C,0x8C); // enable TX IRQ + reset errors + open collector
    assert(m.read(0x8C)==0xA0);
    assert(m.pending&0x10); // enabled when TX holding register is free
    m.write(0x80,0x10);
    m.write(0x8D,0xA5);
    assert((m.read(0x8C)&0xA0)==0);
    assert((m.pending&0x10)==0);
    // Timer4 at 1 us, backup=0, current=0; each underflow clocks one bit.
    m.write(0x10,0);m.write(0x12,0);m.write(0x11,0x18);
    m.advanceCpuCycles(4);
    assert(m.uartTransmitActive && m.uartBitsRemaining==10);
    assert((m.read(0x8C)&0x80) && !(m.read(0x8C)&0x20));
    assert(m.pending&0x10); // new holding-buffer-ready interrupt
    m.write(0x80,0x10);
    m.write(0x8D,0x5A); // queued while first byte shifts out
    assert(!(m.read(0x8C)&0x80));
    m.advanceCpuCycles(10*4);
    assert(!m.uartTransmitActive && m.uartHoldingFull);
    assert(m.uartTransmittedBytes==1);
    m.advanceCpuCycles(4); // second byte begins
    assert(m.uartTransmitActive && !m.uartHoldingFull);
    m.advanceCpuCycles(10*4);
    assert(m.uartTransmittedBytes==2 && m.read(0x8C)==0xA0);
    assert(m.read(0x8D)==0xFF); // no fabricated local echo
    // Timer4 is not a general-purpose IRQ source.
    m.reset();m.write(0x10,0);m.write(0x12,0);m.write(0x11,0x98);
    m.advanceCpuCycles(100);assert((m.pending&0x10)==0);
    std::cout<<"CP10 UART TX hold/shift/Timer4/interrupt/no loopback PASS\n";
}
