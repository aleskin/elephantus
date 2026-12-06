#pragma once

#include "core/input/controls_menu.hpp"
#include "core/input/pad_layout.hpp"
#include "core/party/flow.hpp"
#include "core/party/name_entry.hpp"
#include "core/party/records.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string>

namespace ce::render
{

// The screens around the mini-games, one file each. They draw the whole frame.

// TODO(CEL-00035): what Polina wants to see on the title; for now the name and a grey
// elephant. `time` is seconds since the title appeared, for the blinking "press A".
void draw_title(double time);
void draw_main_menu(const core::PartyFlow& flow);
void draw_minigame_list(const core::PartyFlow& flow);
// "Settings" -> "Controls": actions with their keys and gamepad buttons. The gamepad column
// carries the name of the connected gamepad; without one it says so and shows no buttons.
void draw_controls(const core::ControlsMenu& menu, core::PadLayout layout,
                   const std::string& gamepad_name);
// "New record!": the points and the name being written; `time` blinks the cursor.
void draw_name_entry(const core::NameEntry& entry, int points, double time);
// "Records": the table of flow.records_minigame(); the `fresh` place is highlighted.
void draw_high_scores(const core::PartyFlow& flow, std::span<const core::RecordEntry> table,
                      std::optional<std::size_t> fresh);
// A note about a gamepad that came or went, over any screen; nothing for "".
void draw_gamepad_note(const std::string& note);
// "Credits": who made the game, rolling up; `time` is seconds since the screen appeared.
void draw_credits(double time);

} // namespace ce::render
