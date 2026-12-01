#include "../src/core/CipherLynxCore.hpp"
#include <cassert>
using namespace cipherlynx;
int main(){
    Machine m; auto& b=m.debugBus();
    const uint8_t normal[]={0x80,0x40,0x20,0x10,1,2,8,4};
    const uint8_t reverse[]={0x40,0x80,0x10,0x20,1,2,8,4};
    assert(b.read(0xfc92)&8);
    for(unsigned i=0;i<8;++i){
        m.input().clear();m.input().set(static_cast<Button>(i),true);
        b.write(0xfc92,8);assert(b.read(0xfcb0)==normal[i]);
        b.write(0xfc92,0);assert(b.read(0xfcb0)==reverse[i]);
    }
    m.input().clear();m.input().set(Button::Up,true);m.input().set(Button::Left,true);
    m.input().set(Button::Pause,true);assert(b.read(0xfcb0)==0x50);assert(b.read(0xfcb1)==7);
    b.write(0xfff9,1);b.write(0xfcb0,0x23);assert(b.read(0xfcb0)==0x23);
    b.write(0xfff9,0);assert(b.read(0xfcb0)==0x50);
    m.reset();assert(b.read(0xfc92)&8);assert(b.read(0xfcb0)==0);
}
