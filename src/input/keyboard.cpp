#include "input/keyboard.hpp"

#include <raylib.h>

#include <cstddef>

namespace ce::input
{

core::ButtonsDown read_keyboard(const core::Controls& controls)
{
    core::ButtonsDown down{};
    for (std::size_t i = 0; i < core::game_button_count; ++i)
    {
        down[i] = IsKeyDown(controls.buttons[i].key);
    }
    return down;
}

core::ButtonsDown read_keyboard_of(int player)
{
    const bool first = player == 0;
    core::ButtonsDown down{};
    const auto set = [&down](core::GameButton button, bool held)
    {
        down[static_cast<std::size_t>(button)] = held;
    };
    set(core::GameButton::Up, IsKeyDown(first ? KEY_W : KEY_UP));
    set(core::GameButton::Down, IsKeyDown(first ? KEY_S : KEY_DOWN));
    set(core::GameButton::X, IsKeyDown(first ? KEY_A : KEY_LEFT));
    set(core::GameButton::B, IsKeyDown(first ? KEY_D : KEY_RIGHT));
    set(core::GameButton::A, IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_ENTER));
    return down;
}

std::optional<int> pressed_key()
{
    std::optional<int> first;
    for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed())
    {
        if (!first)
        {
            first = key;
        }
    }
    return first;
}

} // namespace ce::input
