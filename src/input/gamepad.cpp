#include "input/gamepad.hpp"

#include <raylib.h>

#include <array>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>

// raylib plays through GLFW on the desktop and has no call for these two.
extern "C"
{
    int glfwJoystickIsGamepad(int jid);
    const char* glfwGetJoystickGUID(int jid);
}

namespace ce::input
{

namespace
{

// raylib numbers gamepads from 0; four is plenty for one family.
constexpr int max_gamepads = 4;

// raylib numbers of the gamepad buttons, in the order of core::PadButton.
constexpr std::array<int, core::pad_button_count> raylib_buttons = {
    GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, GAMEPAD_BUTTON_RIGHT_FACE_DOWN, GAMEPAD_BUTTON_RIGHT_FACE_UP,
    GAMEPAD_BUTTON_RIGHT_FACE_LEFT,  GAMEPAD_BUTTON_LEFT_FACE_UP,    GAMEPAD_BUTTON_LEFT_FACE_DOWN,
    GAMEPAD_BUTTON_LEFT_FACE_LEFT,   GAMEPAD_BUTTON_LEFT_FACE_RIGHT, GAMEPAD_BUTTON_LEFT_TRIGGER_1,
    GAMEPAD_BUTTON_LEFT_TRIGGER_2,   GAMEPAD_BUTTON_RIGHT_TRIGGER_1, GAMEPAD_BUTTON_RIGHT_TRIGGER_2,
    GAMEPAD_BUTTON_MIDDLE_LEFT,      GAMEPAD_BUTTON_LEFT_THUMB,      GAMEPAD_BUTTON_RIGHT_THUMB,
};

} // namespace

void read_gamepads(const core::Controls& controls, core::ButtonsDown& down)
{
    for (int pad = 0; pad < max_gamepads; ++pad)
    {
        if (!IsGamepadAvailable(pad))
        {
            continue;
        }
        for (std::size_t i = 0; i < core::game_button_count; ++i)
        {
            const auto button = static_cast<std::size_t>(controls.buttons[i].pad);
            if (IsGamepadButtonDown(pad, raylib_buttons[button]))
            {
                down[i] = true;
            }
        }
    }
}

void read_one_gamepad(int pad, core::ButtonsDown& down)
{
    if (!IsGamepadAvailable(pad))
    {
        return;
    }
    constexpr float stick_pushed = 0.5F;
    const float x = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X);
    const float y = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y);
    const auto add = [&](core::GameButton button, bool held)
    {
        bool& state = down[static_cast<std::size_t>(button)];
        state = state || held;
    };
    add(core::GameButton::Up,
        IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_UP) || y < -stick_pushed);
    add(core::GameButton::Down,
        IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_DOWN) || y > stick_pushed);
    add(core::GameButton::X,
        IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_LEFT) || x < -stick_pushed);
    add(core::GameButton::B,
        IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || x > stick_pushed);
    add(core::GameButton::A, IsGamepadButtonDown(pad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) ||
                                 IsGamepadButtonDown(pad, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT));
}

std::vector<int> gamepad_numbers()
{
    std::vector<int> numbers;
    for (int pad = 0; pad < max_gamepads; ++pad)
    {
        if (IsGamepadAvailable(pad))
        {
            numbers.push_back(pad);
        }
    }
    return numbers;
}

std::optional<core::PadButton> pressed_pad_button()
{
    for (int pad = 0; pad < max_gamepads; ++pad)
    {
        if (!IsGamepadAvailable(pad))
        {
            continue;
        }
        for (std::size_t i = 0; i < core::pad_button_count; ++i)
        {
            if (IsGamepadButtonPressed(pad, raylib_buttons[i]))
            {
                return static_cast<core::PadButton>(i);
            }
        }
    }
    return std::nullopt;
}

std::vector<core::PadInfo> connected_gamepads()
{
    std::vector<core::PadInfo> pads;
    for (int pad = 0; pad < max_gamepads; ++pad)
    {
        if (IsGamepadAvailable(pad))
        {
            pads.push_back({GetGamepadName(pad), glfwJoystickIsGamepad(pad) != 0});
        }
    }
    return pads;
}

std::string gamepad_report()
{
    std::string report;
    for (int pad = 0; pad < max_gamepads; ++pad)
    {
        if (!IsGamepadAvailable(pad))
        {
            continue;
        }
        if (!report.empty())
        {
            report += ", ";
        }
        report += std::to_string(pad) + ": " + GetGamepadName(pad);
        if (glfwJoystickIsGamepad(pad) == 0)
        {
            const char* guid = glfwGetJoystickGUID(pad);
            report += std::string{" (no button map, GUID "} + (guid != nullptr ? guid : "?") + ")";
        }
    }
    return report.empty() ? "none" : report;
}

void load_gamepad_maps(const std::filesystem::path& file)
{
    std::ifstream in{file};
    if (!in)
    {
        return;
    }
    std::stringstream text;
    text << in.rdbuf();
    if (SetGamepadMappings(text.str().c_str()) == 0)
    {
        std::cerr << "circus_elephant: gamepads: no button map taken from " << file.string()
                  << "\n";
    }
}

} // namespace ce::input
