#pragma once

#include "core/input/pad_layout.hpp"
#include "core/party/flow.hpp"

#include <string>

namespace ce::input
{

// Menu buttons held on the keyboard and on any gamepad. Keyboard: arrows; A, Enter or Space
// choose; B, Esc or Backspace go back. Gamepad: d-pad or left stick; game buttons A and B
// at their places for the layout. While a name is typed (typing), the keys that type or have
// their own meaning there - A, B, Space, Enter, Backspace, Esc - are not menu buttons.
core::MenuButtonsDown read_menu_buttons(core::PadLayout layout, bool typing = false);

// Typing a name on the keyboard, in this frame: the characters typed, Backspace and Enter.
struct Typing
{
    std::u32string characters;
    bool erase = false;
    bool finish = false;
};

Typing read_typing();

// Esc on the keyboard or Start on a gamepad, pressed in this frame: leave the mini-game.
bool leave_pressed();

} // namespace ce::input
