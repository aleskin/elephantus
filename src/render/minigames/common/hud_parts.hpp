#pragma once

#include "core/input/controls.hpp"
#include "core/minigames/common/level_game.hpp"
#include "render/palette.hpp"

#include <raylib.h>

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace ce::render::hud
{

inline constexpr Color panel{0, 0, 0, 150};
inline constexpr Color text_colour{235, 235, 245, 255};
inline constexpr Color button_colour = palette::gold;
inline constexpr Color good_colour{120, 230, 120, 255};
inline constexpr Color bad_colour{255, 110, 100, 255};

// A key or gamepad button as a yellow chip with its name; returns the x right after it.
int draw_button(const std::string& label, int x, int y);
// Words in the hint bar; returns the x right after them.
int draw_words(std::string_view words, int x, int y);
void draw_big_centred(std::string_view text, int y, Color colour);
// A smaller line under the big one.
void draw_small_centred(std::string_view text, int y);

const std::string& label_of(const core::ButtonLabels& labels, core::GameButton button);

// What the HUD shows about a level run, the same for every mini-game with levels.
struct RunView
{
    core::RunPhase phase = core::RunPhase::Playing;
    std::size_t level_index = 0;
    std::size_t level_count = 0;
    int score = 0;
    int level_score = 0;
    int attempt_count = 1;
    int attempts_left = 0;
    int best = 0;
    int record = 0;
    bool endless = false; // no attempts to show
};

template <typename Game> RunView run_view(const Game& game)
{
    return {game.phase(),       game.level_index(),   game.level_count(),   game.score(),
            game.level_score(), game.attempt_count(), game.attempts_left(), game.best(),
            game.record(),      Game::endless()};
}

// "Рекорд: 120 PAPA"; `holder` is empty while this run holds the record.
std::string record_text(int record, std::string_view holder);
// Top left: the level, the level's points, the total and the record.
void draw_status(const RunView& run, std::string_view holder);
// A face of the hero with its middle at `x, y`, at most 36 pixels high.
using DrawFace = void (*)(float x, float y, float alpha);
inline constexpr float spent_alpha = 0.25F;
inline constexpr int lives_step = 48; // from one icon to the next
// Under the status: a face for every attempt, the spent ones pale. The panel is `extra` pixels
// longer for the icons of the mini-game itself; returns the middle of the next place in the row.
Vector2 draw_attempts(const RunView& run, DrawFace face, int step = lives_step, int extra = 0);
// The dark panel of that row, for icons `width` pixels long; returns the left middle of it.
Vector2 draw_lives_panel(int width);
// Top right: how to leave.
void draw_leave_hint();
// The dark bar at the bottom for the button hints; returns the y to draw them at.
int draw_hint_bar();
// "+10" for every gain, flying up from `from` (over the hero) and fading (CEL-00137).
void draw_gains(std::span<const core::PointsGain> gains, Vector2 from);
// The big message of every phase but Playing: a fall, a level done, the end. Returns false
// for Playing, where each mini-game says its own words.
bool draw_run_message(const RunView& run, const core::ButtonLabels& labels,
                      std::string_view holder);

} // namespace ce::render::hud
