#pragma once

#include "core/input/controls_menu.hpp"
#include "core/input/pad_layout.hpp"
#include "core/party/flow.hpp"
#include "core/party/name_entry.hpp"
#include "core/party/records.hpp"
#include "render/sprites.hpp"

#include <cstddef>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

namespace ce::render
{

// The screens around the mini-games, one file each. They draw the whole frame.

// The pictures of the screens, cut out of the AI pictures Polina chose (CEL-00115). Loaded on
// the first frame; a missing folder - the screen draws without that picture.
struct ScreenArt
{
    explicit ScreenArt(const std::filesystem::path& assets)
        : tent(assets / "sprites" / "tent")
        , elephant(assets / "sprites" / "elephant")
        , snake(assets / "sprites" / "snake")
        , parrot(assets / "sprites" / "parrot")
    {
    }

    SpriteSet tent;
    SpriteSet elephant;
    SpriteSet snake;
    SpriteSet parrot;
};

// The circus tent under the night sky, the name and the felt elephant. `time` is seconds since
// the title appeared, for the blinking "press A".
void draw_title(ScreenArt& art, double time);
// `points`: everything the players have earned (CEL-00042).
void draw_main_menu(const core::PartyFlow& flow, int points);
// The list with the heroes of the chosen mini-game beside it.
void draw_minigame_list(const core::PartyFlow& flow, ScreenArt& art);
// "Settings": the controls and the language, `language_name` is how the one in use calls itself.
void draw_settings(const core::PartyFlow& flow, const std::string& language_name);
// "Settings" -> "Controls": actions with their keys and gamepad buttons. The gamepad column
// carries the name of the connected gamepad; without one it says so and shows no buttons.
void draw_controls(const core::ControlsMenu& menu, core::PadLayout layout,
                   const std::string& gamepad_name);
// "New record!" for `place` 0, otherwise the place in the table (0 is the first), the points
// and the name being written; `time` blinks the cursor.
void draw_name_entry(const core::NameEntry& entry, int points, std::size_t place, double time);
// "Records": the table of flow.records_minigame(); the `fresh` place is highlighted.
void draw_high_scores(const core::PartyFlow& flow, std::span<const core::RecordEntry> table,
                      std::optional<std::size_t> fresh);
// A note about a gamepad that came or went, over any screen; nothing for "".
void draw_gamepad_note(const std::string& note);
// "Credits": who made the game, rolling up; `time` is seconds since the screen appeared.
void draw_credits(double time);

} // namespace ce::render
