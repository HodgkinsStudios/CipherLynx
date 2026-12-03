#pragma once
#include "DesktopUi.hpp"
#include <array>
#include <cstdint>
namespace lynxui {
// Host order: up, down, left, right. Raw hat bits are ordered differently.
inline constexpr std::array<int,4> padButtons{{SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT}};
inline constexpr std::array<int,4> hatBits{{SDL_HAT_UP,SDL_HAT_DOWN,SDL_HAT_LEFT,SDL_HAT_RIGHT}};
inline uint16_t standardDirections(const desktop::SDLApi& s,const desktop::HostController& p){
    uint16_t digital=0;
    if(p.gamepad){for(unsigned i=0;i<4;++i)if(s.GameControllerGetButton(p.gamepad,padButtons[i]))digital|=1u<<i;}
    else if(p.joystick&&p.hats>0){const auto hat=s.JoystickGetHat(p.joystick,0);for(unsigned i=0;i<4;++i)if(hat&hatBits[i])digital|=1u<<i;}
    // A pressed D-pad takes priority over a drifting or held analog stick.
    if(digital)return digital;
    const auto axis=[&](int i)->int{if(p.gamepad)return s.GameControllerGetAxis(p.gamepad,i);return p.joystick&&i<p.axes?s.JoystickGetAxis(p.joystick,i):0;};
    const int x=axis(SDL_CONTROLLER_AXIS_LEFTX),y=axis(SDL_CONTROLLER_AXIS_LEFTY);
    return (y< -16000?1:0)|(y>16000?2:0)|(x< -16000?4:0)|(x>16000?8:0);
}
inline constexpr int hostAction(int action,bool gamepad,bool inverted){return gamepad&&inverted&&action>=0&&action<4?(action^1):action;}
inline constexpr uint16_t rotateInput(uint16_t mask,unsigned rotation){
    constexpr int map[4][4]={{0,1,2,3},{2,3,1,0},{1,0,3,2},{3,2,0,1}};
    uint16_t result=mask&~uint16_t(15);for(unsigned i=0;i<4;++i)if(mask&(1u<<i))result|=1u<<map[rotation%4][i];return result;
}
}
