#pragma once
#include "cipherlynx/core_api.h"
#include <array>
#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
namespace cipherlynx {
struct Result {
    bool ok=false;std::string message;
    static Result success(std::string msg={}){return {true,std::move(msg)};}
    static Result failure(std::string msg){return {false,std::move(msg)};}
};
enum class Button : unsigned {Up,Down,Left,Right,A,B,Option1,Option2,Pause,Count};
constexpr std::size_t kButtonCount=CL_BUTTON_COUNT;
const char* buttonName(Button b);
struct InputState {
    std::array<bool,kButtonCount> held{};
    void set(Button b,bool v){held[static_cast<size_t>(b)]=v;}
    bool get(Button b)const{return held[static_cast<size_t>(b)];}
    void clear(){held.fill(false);}
};
class Machine {
public:
    Machine();~Machine();
    Machine(const Machine&)=delete; Machine& operator=(const Machine&)=delete;
    Result loadBios(const std::filesystem::path&);
    Result loadCartridge(const std::filesystem::path&);
    void reset();bool biosLoaded()const;bool cartridgeLoaded()const;
    void setPaused(bool);bool paused()const;
    InputState& input(){return input_;}
    void syncInput();
    bool frame();
    bool copyFrame(std::array<uint32_t,CL_SCREEN_WIDTH*CL_SCREEN_HEIGHT>& output)const;
    std::size_t readAudio(int16_t* output,std::size_t samples);
    std::size_t readStereo(int16_t* output,std::size_t frames);
private:
    cl_machine* handle_=nullptr;
    InputState input_{};
};
std::filesystem::path persistedBootRomPath();
std::filesystem::path inputConfigPath();
Result persistBootRom(const std::filesystem::path& source,const std::filesystem::path& dest);
} // namespace cipherlynx
