#pragma once

#include "core/input/controls.hpp"
#include "core/input/input_frame.hpp"

#include <optional>

namespace ce::input
{

// Which game buttons are held on the keyboard right now, with the keys from the controls.
core::ButtonsDown read_keyboard(const core::Controls& controls);

// Two players at one keyboard: the first has W A S D, the second the arrows; Space and Enter
// are A for both. These keys do not change in "Settings" -> "Controls".
core::ButtonsDown read_keyboard_of(int player);

// The first key pressed since the last call, for "Settings" -> "Controls". Call it every
// frame on that screen so that old presses do not wait in the queue.
std::optional<int> pressed_key();

} // namespace ce::input
