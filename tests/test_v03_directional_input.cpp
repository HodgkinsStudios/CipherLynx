#include "DirectionalInput.hpp"
#include <cassert>
using namespace desktop;
using namespace lynxui;
namespace {
uint16_t buttons=0; Uint8 hat=0; Sint16 axes[2]{};
Uint8 mappedButton(SDL_GameController*,int i){return (buttons>>i)&1;}
Sint16 mappedAxis(SDL_GameController*,int i){return axes[i];}
Uint8 rawHat(SDL_Joystick*,int){return hat;}
Sint16 rawAxis(SDL_Joystick*,int i){return axes[i];}
}
int main(){
    SDLApi s; s.GameControllerGetButton=mappedButton;s.GameControllerGetAxis=mappedAxis;s.JoystickGetHat=rawHat;s.JoystickGetAxis=rawAxis;
    HostController p;p.gamepad=reinterpret_cast<SDL_GameController*>(1);p.joystick=reinterpret_cast<SDL_Joystick*>(1);p.axes=2;p.hats=1;
    constexpr int expectedButtons[]{11,12,13,14},expectedHats[]{1,4,8,2};
    for(int i=0;i<4;++i){buttons=1u<<expectedButtons[i];axes[0]=22000;axes[1]=22000;assert(standardDirections(s,p)==(1u<<i));}
    buttons=(1u<<11)|(1u<<14);assert(standardDirections(s,p)==9);buttons=0;assert(standardDirections(s,p)==10);
    axes[0]=axes[1]=0;assert(standardDirections(s,p)==0);p.gamepad=nullptr;
    for(int i=0;i<4;++i){hat=expectedHats[i];axes[0]=-22000;axes[1]=-22000;assert(standardDirections(s,p)==(1u<<i));}
    hat=SDL_HAT_UP|SDL_HAT_LEFT;assert(standardDirections(s,p)==5);hat=0;assert(standardDirections(s,p)==5);
    axes[0]=16000;axes[1]=-16000;assert(standardDirections(s,p)==0);p.axes=0;p.hats=0;assert(standardDirections(s,p)==0);
    constexpr int expect[4][4]={{0,1,2,3},{2,3,1,0},{1,0,3,2},{3,2,0,1}};
    for(unsigned r=0;r<4;++r){for(int i=0;i<4;++i){assert(hostAction(i,false,true)==i);assert(hostAction(i,true,false)==i);assert(hostAction(i,true,true)==(i^1));assert(rotateInput(1u<<i,r)==(1u<<expect[r][i]));assert(rotateInput(1u<<hostAction(i,true,true),r)==(1u<<expect[r][i^1]));}for(int i=4;i<9;++i){assert(hostAction(i,true,true)==i);assert(rotateInput(1u<<i,r)==(1u<<i));}assert(rotateInput(15,r)==15);assert(rotateInput(0,r)==0);}
}
