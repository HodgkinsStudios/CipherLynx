#include "../src/core/CipherLynxCore.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <vector>
using namespace cipherlynx;

static void configure(Mikey& m) {
    m.reset();
    m.write(0x00,0);m.write(0x02,1);m.write(0x01,0x98); // Timer0 1us, N+1 edges
    m.write(0x20,17);m.write(0x21,1);m.write(0x23,1);
    m.write(0x24,0);m.write(0x26,0);m.write(0x25,0x18);
}
int main(){
    Mikey m;configure(m);
    m.advanceMasterTicks(15);
    assert(m.timerUnderflows[0]==0 && m.audioShiftClocks[0]==0);
    m.advanceMasterTicks(1);
    assert(m.read(0x02)==0 && m.timerUnderflows[0]==0);
    assert(m.audioShiftClocks[0]==1);
    m.advanceMasterTicks(15);
    assert(m.timerUnderflows[0]==0);
    m.advanceMasterTicks(1);
    assert(m.timerUnderflows[0]==1 && m.pending==1);
    m.write(0x80,1);
    assert(!m.irqPending());
    // One-shot timer must stay done while 16 MHz DAC and audio run.
    m.write(0x01,0x88); // no reload, same prescaler (but bit4 differs)
    m.advanceMasterTicks(16000);
    assert(m.timerUnderflows[0]==1);
    assert(m.generatedAudioSamples==48);
    // Under arbitrary chunking, tick-level sampler/timer/audioclock event
    // order must match a single 16MHz advancement exactly.
    Mikey bulk,split,adapter;configure(bulk);configure(split);configure(adapter);
    constexpr uint64_t ticks=40000;
    bulk.advanceMasterTicks(ticks);
    for(uint64_t i=0;i<ticks;++i)split.advanceMasterTicks(1);
    adapter.advanceCpuCycles(ticks/4);
    assert(bulk.timerUnderflows==split.timerUnderflows);
    assert(bulk.timerUnderflows==adapter.timerUnderflows);
    assert(bulk.audioShiftClocks==split.audioShiftClocks);
    assert(bulk.audioShiftClocks==adapter.audioShiftClocks);
    assert(bulk.pending==split.pending && bulk.pending==adapter.pending);
    assert(bulk.generatedAudioSamples==split.generatedAudioSamples);
    std::vector<int16_t> a(bulk.pendingAudio()), b(split.pendingAudio()), c(adapter.pendingAudio());
    bulk.readAudio(a.data(),a.size());split.readAudio(b.data(),b.size());adapter.readAudio(c.data(),c.size());
    assert(a==b && a==c);
    // Fractional DAC phases are retained across 1-tick advances.
    Mikey phase;phase.reset();phase.advanceMasterTicks(333);
    assert(phase.generatedAudioSamples==0);
    phase.advanceMasterTicks(1);
    assert(phase.generatedAudioSamples==1);
    phase.advanceMasterTicks(666);
    assert(phase.generatedAudioSamples==3);
    std::cout<<"CP13 16 MHz master tick, oscillator/PCM ordering, IRQ and split/bulk parity PASS\n";
}
