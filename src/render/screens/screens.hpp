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
#include <string_view>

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
        , waving_elephant(assets / "sprites" / "elephant_poses", "10_wave")
        , snake(assets / "sprites" / "snake")
        , parrot(assets / "sprites" / "parrot")
        , cups(assets / "sprites" / "cup")
    {
    }

    SpriteSet tent;
    SpriteSet elephant;
    SpriteSet waving_elephant;
    SpriteSet snake;
    SpriteSet parrot;
    SpriteSet cups; // gold, silver, bronze
};

// Owner (2026-12-29, CEL-00169): the first place in the records has a golden cup, the second a
// silver and the third a bronze one. `place` 0 is the first; no cup for the others. `middle_x` -
// of the cup, `top` - its upper edge.
void draw_place_cup(ScreenArt& art, std::size_t place, float middle_x, float top, float height);

// Owner (2026-12-30, CEL-00182): the elephant waves on the left, the snake and the parrot stand
// on the right, all facing the player, their feet at `floor`. False without the elephant's picture.
bool draw_friends(ScreenArt& art, float floor);
// The circus tent under the night sky, the name and the friends. `time` is seconds since the title
// appeared, for the blinking "press A".
void draw_title(ScreenArt& art, double time);
// `points`: everything the players have earned (CEL-00042).
void draw_main_menu(const core::PartyFlow& flow, int points, ScreenArt& art);
// The front views of the heroes of a mini-game, standing at the bottom right; `height_share` is
// their height as a part of the screen height.
void draw_minigame_heroes(std::string_view id, ScreenArt& art, float height_share = 0.36F);
// The list with the heroes of the chosen mini-game beside it: two stand on both sides of it, one
// on the right.
void draw_minigame_list(const core::PartyFlow& flow, ScreenArt& art);
// "Settings": the controls and the language, `language_name` is how the one in use calls itself.
void draw_settings(const core::PartyFlow& flow, const std::string& language_name);
// "Settings" -> "Controls": actions with their keys and gamepad buttons. The gamepad column
// carries the name of the connected gamepad; without one it says so and shows no buttons.
void draw_controls(const core::ControlsMenu& menu, core::PadLayout layout,
                   const std::string& gamepad_name);
// "New record!" for `place` 0, otherwise the place in the table (0 is the first), the points
// and the name being written; `time` blinks the cursor.
void draw_name_entry(const core::NameEntry& entry, int points, std::size_t place, ScreenArt& art,
                     double time);
// "Records": the table of flow.records_minigame(); the `fresh` place is highlighted.
void draw_high_scores(const core::PartyFlow& flow, std::span<const core::RecordEntry> table,
                      std::optional<std::size_t> fresh, ScreenArt& art);
// The run is over (CEL-00037).
struct RunResult
{
    std::string minigame;
    bool won = false;
    int points = 0;
    // Everything the players have earned, this run counted in.
    int total = 0;
    // The place the points take in the records table, 0 is the first: A goes to the name.
    std::optional<std::size_t> place{};
};
// Made it or not, the points of the run and of all runs, the heroes; `time` is seconds since
// the screen appeared.
void draw_result(const RunResult& result, ScreenArt& art, double time);
// A note about a gamepad that came or went, over any screen; nothing for "".
void draw_gamepad_note(const std::string& note);
// "Credits": who made the game, rolling up; `time` is seconds since the screen appeared.
void draw_credits(double time);

} // namespace ce::render
