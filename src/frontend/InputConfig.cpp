#include "InputConfig.hpp"
#include <gdk/gdkkeysyms.h>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>

namespace cipherlynx {
namespace fs = std::filesystem;
InputConfig::InputConfig() { defaults(); }
void InputConfig::defaults() {
    const guint keyboard[kButtonCount]={GDK_KEY_Up,GDK_KEY_Down,GDK_KEY_Left,GDK_KEY_Right,
        GDK_KEY_z,GDK_KEY_x,GDK_KEY_1,GDK_KEY_2,GDK_KEY_Return};
    const SDL_GameControllerButton pad[kButtonCount]={
        SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,
        SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        SDL_CONTROLLER_BUTTON_START
    };
    for (std::size_t i=0;i<kButtonCount;++i) {
        binding_[i].key=keyboard[i];
        binding_[i].controller={false,static_cast<int>(pad[i]),0};
    }
}
static bool parseInteger(const std::string& str,int& output) {
    if (str.empty()) return false;
    char* end=nullptr;
    long value=std::strtol(str.c_str(),&end,10);
    if (!end || *end!='\0' || value<-100000 || value>100000) return false;
    output=static_cast<int>(value); return true;
}
Result InputConfig::load(const fs::path& path) {
    std::ifstream stream(path);
    if (!stream) return Result::failure("No saved input bindings; using defaults.");
    InputConfig candidate;
    std::string line;
    while (std::getline(stream,line)) {
        auto equals=line.find('=');
        if (equals==std::string::npos) continue;
        const std::string name=line.substr(0,equals), value=line.substr(equals+1);
        const bool keyboard=name.rfind("key.",0)==0;
        const bool pad=name.rfind("pad.",0)==0;
        if (!keyboard && !pad) continue;
        int index;
        if (!parseInteger(name.substr(4),index) || index<0 || index>=static_cast<int>(kButtonCount)) continue;
        auto& binding=candidate.binding(index);
        if (keyboard) {
            int parsed=0;
            if (parseInteger(value,parsed) && parsed>0) binding.key=static_cast<guint>(parsed);
        } else {
            if (value.size()<3 || value[1]!=':') continue;
            if (value[0]=='b') {
                int button;
                if (parseInteger(value.substr(2),button) && button>=0 && button<SDL_CONTROLLER_BUTTON_MAX)
                    binding.controller={false,button,0};
            } else if (value[0]=='a') {
                auto second=value.find(':',2);
                if (second==std::string::npos) continue;
                int axis,direction;
                if (parseInteger(value.substr(2,second-2),axis) &&
                    parseInteger(value.substr(second+1),direction) &&
                    axis>=0 && axis<SDL_CONTROLLER_AXIS_MAX && (direction==1 || direction==-1))
                    binding.controller={true,axis,direction};
            }
        }
    }
    binding_=candidate.binding_;
    return Result::success("Input configuration loaded.");
}
Result InputConfig::save(const fs::path& path) const {
    std::error_code ec;
    fs::create_directories(path.parent_path(),ec);
    if (ec) return Result::failure("Cannot create settings directory: " + ec.message());
    fs::path temp=path;
    temp += ".tmp." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    {
        std::ofstream file(temp,std::ios::binary|std::ios::trunc);
        if (!file) return Result::failure("Could not open temporary input configuration.");
        file << "# CipherLynx CP01 input bindings\n";
        for (std::size_t i=0;i<kButtonCount;++i) {
            file << "key." << i << '=' << binding_[i].key << '\n';
            const auto& pad=binding_[i].controller;
            file << "pad." << i << '=' << (pad.axis?'a':'b') << ':' << pad.code;
            if (pad.axis) file << ':' << pad.direction;
            file << '\n';
        }
        file.flush();
        if (!file) { file.close(); fs::remove(temp,ec); return Result::failure("Could not write input configuration."); }
    }
    fs::rename(temp,path,ec);
    if (ec) { fs::remove(temp,ec); return Result::failure("Could not save input configuration: " + ec.message()); }
    return Result::success("Input bindings saved.");
}
std::string InputConfig::keyboardName(std::size_t index) const {
    const gchar* key=gdk_keyval_name(binding_.at(index).key);
    return key ? key : "Unknown";
}
std::string InputConfig::controllerName(std::size_t index) const {
    const auto& p=binding_.at(index).controller;
    if (p.axis) {
        const char* name=SDL_GameControllerGetStringForAxis(static_cast<SDL_GameControllerAxis>(p.code));
        return std::string(name?name:"Axis")+(p.direction>0?" +":" -");
    }
    const char* name=SDL_GameControllerGetStringForButton(static_cast<SDL_GameControllerButton>(p.code));
    return name?name:"Unknown";
}
void InputConfig::updateCoreInput(InputState& input, const std::array<bool, 9>& keys,
                                  SDL_GameController* pad) const {
    const bool available=pad && SDL_GameControllerGetAttached(pad);
    for (std::size_t i=0;i<kButtonCount;++i) {
        bool held=false;
        const auto& b=binding_[i];
        if (available) {
            if (b.controller.axis) {
                auto axis=static_cast<SDL_GameControllerAxis>(b.controller.code);
                const int value=SDL_GameControllerGetAxis(pad,axis);
                held=(b.controller.direction>0) ? value>16000 : value< -16000;
            } else {
                held=SDL_GameControllerGetButton(pad,static_cast<SDL_GameControllerButton>(b.controller.code)) != 0;
            }
        } else held=keys[i];
        input.set(static_cast<Button>(i),held);
    }
}
} // namespace cipherlynx
