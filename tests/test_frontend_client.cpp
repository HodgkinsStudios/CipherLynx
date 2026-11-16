#include "../src/frontend/CoreClient.hpp"
#include <cassert>
#include <iostream>
int main(){
    cipherlynx::Machine m;
    assert(!m.biosLoaded() && !m.cartridgeLoaded());
    assert(!m.loadCartridge("does-not-exist.lnx").ok);
    m.input().set(cipherlynx::Button::Up,true);
    m.syncInput();
    m.setPaused(true);assert(m.paused());
    m.setPaused(false);assert(!m.paused());
    m.reset();assert(!m.input().get(cipherlynx::Button::Up));
    assert(!cipherlynx::persistedBootRomPath().empty());
    std::cout<<"CP02 PASS: standalone frontend client uses public C ABI\n";
}
