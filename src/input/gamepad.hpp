#pragma once

#include "core/input/controls.hpp"
#include "core/input/gamepad_watch.hpp"
#include "core/input/input_frame.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ce::input
{

// Adds the game buttons held on any connected gamepad to `down`, with the gamepad buttons
// from the controls. Works together with the keyboard: a button counts when it is held on
// either.
void read_gamepads(const core::Controls& controls, core::ButtonsDown& down);

// Adds the ways held on one gamepad (its d-pad or left stick) and A (the lower or right face
// button) to `down`, for two players at the same time. `pad` is one of gamepad_numbers().
void read_one_gamepad(int pad, core::ButtonsDown& down);
// The numbers of the connected gamepads; one keeps its number while it is connected.
std::vector<int> gamepad_numbers();

// The gamepad button pressed in this frame on any gamepad, for "Settings" -> "Controls".
std::optional<core::PadButton> pressed_pad_button();

// The gamepads the system shows now, with their names and whether the game knows their
// buttons.
std::vector<core::PadInfo> connected_gamepads();

// For the log: "0: GP-43", unknown gamepads with their GUID for a button map; "none".
std::string gamepad_report();

// Button maps for gamepads the game does not know, one SDL line per gamepad
// (gamecontrollerdb format). Nothing happens when there is no file.
void load_gamepad_maps(const std::filesystem::path& file);

} // namespace ce::input
