#pragma once
#include "CoreClient.hpp"
#include <SDL.h>
#include <gdk/gdk.h>
#include <array>
#include <filesystem>
#include <string>

namespace cipherlynx {
struct ControllerBinding {
    bool axis = false;
    int code = SDL_CONTROLLER_BUTTON_INVALID;
    int direction = 0; // used only when axis == true; -1 or +1
};
struct ActionBinding {
    guint key = 0;
    ControllerBinding controller;
};
class InputConfig {
public:
    InputConfig();
    void defaults();
    Result load(const std::filesystem::path& path);
    Result save(const std::filesystem::path& path) const;
    const ActionBinding& binding(std::size_t i) const { return binding_.at(i); }
    ActionBinding& binding(std::size_t i) { return binding_.at(i); }
    std::string keyboardName(std::size_t index) const;
    std::string controllerName(std::size_t index) const;
    void updateCoreInput(InputState& input, const std::array<bool, 9>& keys,
                         SDL_GameController* pad) const;
private:
    std::array<ActionBinding, kButtonCount> binding_{};
};
} // namespace cipherlynx
