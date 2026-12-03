// CipherLynx CP12: independently checked left-shift LFSR, status pulses, and audio mixing.
// Independent of SDL/GTK. Audio uses 48 kHz mono/stereo, an approximate 4 kHz
// digital RC stage, and remains unvalidated against silicon audio traces.
#include "CipherLynxCore.hpp"
#include <algorithm>
#include <cstdint>

namespace cipherlynx {
namespace {
int sign8(uint8_t value){return value<128?value:int(value)-256;}
unsigned parity(unsigned mask){
    mask^=mask>>8;mask^=mask>>4;mask^=mask>>2;mask^=mask>>1;
    return mask&1u;
}
}
std::size_t Mikey::readAudio(int16_t* dst,std::size_t count){
    if(!dst && count)return 0;
    const auto n=std::min(count,pcm.size());
    for(std::size_t i=0;i<n;++i){dst[i]=pcm.front();pcm.pop_front();}
    return n;
}
std::size_t Mikey::readStereo(int16_t* dst,std::size_t frames){
    if(!dst && frames)return 0;
    const auto n=std::min(frames,stereoPcm.size());
    for(std::size_t i=0;i<n;++i){
        const auto frame=stereoPcm.front();stereoPcm.pop_front();
        dst[2*i]=frame[0];dst[2*i+1]=frame[1];
    }
    return n;
}
void Mikey::clockAudio(unsigned index,bool software){
    if(index>=4)return;
    const unsigned base=0x20+index*8;
    const uint8_t control=registers[base+5];
    if(!software && !(control&8))return;
    if(control&0x40)registers[base+7]&=static_cast<uint8_t>(~8u);
    if(!software && (registers[base+7]&8) && !(control&0x10))return;
    if(linkedDepth>=16)return; // all-zero programmable link ring must not recurse indefinitely
    ++linkedDepth;
    uint8_t& counter=registers[base+6];
    registers[base+7]=static_cast<uint8_t>((registers[base+7]&~0x07u)|0x06u);
    if(counter){--counter;--linkedDepth;return;}
    registers[base+7]=static_cast<uint8_t>((registers[base+7]&~0x07u)|0x07u);
    if(!(control&0x40))registers[base+7]|=0x08;
    ++audioShiftClocks[index];
    if(control&0x10)counter=registers[base+4];
    // Active shift register: 12 bits split between +3 and +7[7:4].
    const unsigned state=unsigned(registers[base+3])|(unsigned(registers[base+7]>>4)<<8);
    const uint8_t feedback=registers[base+1];
    unsigned taps=0;
    for(unsigned bit=0;bit<6;++bit)if(feedback&(1u<<bit))taps|=1u<<bit;
    if(feedback&0x40)taps|=1u<<10;
    if(feedback&0x80)taps|=1u<<11;
    if(control&0x80)taps|=1u<<7;
    const unsigned input=parity(state&taps)^1u;
    // The Lynx shifts towards bit 11 (not towards bit 0). The inverted
    // parity is inserted at bit 0 and *that* new bit drives the DAC.
    // Checked against the published register map and MAME's independently
    // implemented polynomial generator. CP11 was shifting backwards.
    const unsigned next=((state<<1)&0x0FFEu)|input;
    registers[base+3]=static_cast<uint8_t>(next);
    registers[base+7]=static_cast<uint8_t>((registers[base+7]&0x0F)|((next>>8)<<4));
    const int volume=sign8(registers[base]);
    const int delta=(input?volume:-volume);
    if(control&0x20){
        // Hardware measurements: signed integration and signed clipping.
        const int summed=sign8(registers[base+2])+delta;
        registers[base+2]=static_cast<uint8_t>(std::clamp(summed,-128,127));
    }else registers[base+2]=static_cast<uint8_t>(delta&255);
    if(index<3 && (registers[base+8+5]&0x0F)==0x0F)clockAudio(index+1);
    // The second programmable timer/audio ring closes at AUD3 -> TIM1.
    if(index==3 && (registers[0x05]&0x0F)==0x0F)tickTimer(1);
    --linkedDepth;
}
void Mikey::pushAudioSample(){
    // Called at *each* 48 kHz phase boundary, not after all oscillator
    // updates in a CPU-cycle batch. This prevents aliasing a whole block
    // to its last DAC value (CP10 bug).
    // Lynx II routes and attenuates each ear separately. Preserve the ABI-v1
    // legacy mono filter/output exactly, and provide a separate stereo queue.
    // Lynx I has no stereo routing; both ears receive the same DAC sum.
    int32_t left=0,right=0,hostLeft=0,hostRight=0;
    const uint8_t routing=stereoHardware?registers[0x50]:0;
    const uint8_t attenEnable=stereoHardware?registers[0x44]:0;
    for(unsigned channel=0;channel<4;++channel){
        const int dac=sign8(registers[0x20+8*channel+2]);
        const uint8_t atten=registers[0x40+channel];
        const int leftGain=(attenEnable&(0x10u<<channel)) ? (atten>>4) : 15;
        const int rightGain=(attenEnable&(1u<<channel)) ? (atten&15) : 15;
        if(!(routing&(0x10u<<channel))){left+=dac*leftGain;if(outputMask&(1u<<channel))hostLeft+=dac*leftGain;}
        if(!(routing&(1u<<channel))){right+=dac*rightGain;if(outputMask&(1u<<channel))hostRight+=dac*rightGain;}
    }
    const int32_t sum=(left+right)/30;
    const auto raw=std::clamp(sum*64,-32768,32767);
    // Hardware mixes the four DACs into PWM and filters at approximately 4 kHz.
    // Approximate the mono RC as a fixed-point one-pole filter (48 kHz output;
    // alpha = 1-exp(-2*pi*4000/48000)). PWM ripple, DAC glitches and the
    // speaker's analog amplification are *not* modeled in this approximation.
    constexpr int64_t alphaQ16=26713;
    const int64_t targetQ16=int64_t(raw)*65536;
    analogFilterQ16+=((targetQ16-analogFilterQ16)*alphaQ16)/65536;
    const auto sample=static_cast<int16_t>(std::clamp<int64_t>(analogFilterQ16/65536,-32768,32767));
    if(pcm.size()>=kMaxAudioSamples)pcm.pop_front();
    pcm.push_back(sample);
    std::array<int16_t,2> frame{};
    const std::array<int32_t,2> ears{hostLeft,hostRight};
    for(unsigned ear=0;ear<2;++ear){
        const auto target=int64_t(std::clamp((ears[ear]*64)/15,-32768,32767))*65536;
        auto& filter=stereoFilterQ16[ear];
        filter+=((target-filter)*alphaQ16)/65536;
        frame[ear]=static_cast<int16_t>(std::clamp<int64_t>(filter/65536,-32768,32767));
    }
    if(stereoPcm.size()>=kMaxAudioSamples)stereoPcm.pop_front();
    stereoPcm.push_back(frame);
    ++generatedAudioSamples;
}
} // namespace cipherlynx
