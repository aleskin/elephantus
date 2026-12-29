#include "render/minigames/chase/hud.hpp"

#include "core/text/lang.hpp"
#include "render/minigames/common/hud_parts.hpp"
#include "render/palette.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace ce::render::chase
{

namespace
{

constexpr int text_size = 28;
constexpr int bar_height = 60;
constexpr int hurry_seconds = 10; // the time turns red
constexpr float life_radius = 14.0F;
constexpr int most_lives = 8; // more do not fit beside the score

void draw_lives(int lives, int most)
{
    for (int i = 0; i < std::min(std::max(lives, most), most_lives); ++i)
    {
        const Vector2 middle{36.0F + static_cast<float>(i) * 40.0F, bar_height / 2.0F};
        const float alpha = i < lives ? 1.0F : hud::spent_alpha;
        DrawCircleV(middle, life_radius, Fade(palette::green, alpha));
        DrawCircleV({middle.x - 5.0F, middle.y - 3.0F}, 2.5F, Fade(BLACK, alpha));
        DrawCircleV({middle.x + 5.0F, middle.y - 3.0F}, 2.5F, Fade(BLACK, alpha));
    }
}

std::string winner_words(const core::chase::World& world)
{
    if (world.winner() == core::chase::Winner::Snake)
    {
        return core::tr("chase.snake_won");
    }
    return core::tr(world.lives() > 0 ? "chase.time_up" : "chase.no_lives");
}

} // namespace

void draw_hud(const core::chase::ChaseMinigame& game)
{
    const core::chase::World& world = game.world();
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, width, bar_height, hud::panel);
    draw_lives(world.lives(), static_cast<int>(std::lround(world.tunables().lives)));
    draw_text_centred(core::tr("chase.score", {{"snake", std::to_string(game.snake_wins())},
                                               {"parrot", std::to_string(game.parrot_wins())}}),
                      16, text_size, hud::text_colour);
    const int seconds = static_cast<int>(std::ceil(world.time_left()));
    draw_text(std::to_string(seconds), width - 260, 10, 40,
              seconds <= hurry_seconds ? hud::bad_colour : hud::button_colour);
    hud::draw_leave_hint();

    DrawRectangle(0, height - bar_height, width, bar_height, hud::panel);
    draw_text(core::tr("chase.snake_keys"), 24, height - 44, text_size, hud::good_colour);
    // Down here: in the maze the words would hide somebody.
    if (game.starts_in() > 0.0)
    {
        draw_text_centred(core::tr("chase.ready"), height - 50, 40, hud::button_colour);
    }
    else
    {
        draw_text_centred(core::tr("chase.pads"), height - 40, 22, palette::hint);
    }
    const std::string parrot = core::tr("chase.parrot_keys");
    draw_text(parrot, width - 24 - measure_text(parrot, text_size), height - 44, text_size,
              palette::pink);

    if (world.winner() != core::chase::Winner::Nobody)
    {
        hud::draw_big_centred(winner_words(world), 110, hud::button_colour);
        if (game.waits_for_next())
        {
            hud::draw_small_centred(core::tr("chase.next"), 210);
        }
    }
}

} // namespace ce::render::chase
