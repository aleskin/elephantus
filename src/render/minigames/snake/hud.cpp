#include "render/minigames/snake/hud.hpp"

#include "core/text/lang.hpp"

#include "render/minigames/common/hud_parts.hpp"

#include <raylib.h>

#include <string>

namespace ce::render::snake
{

namespace
{

constexpr Color snake_colour{126, 178, 92, 255};
constexpr Color parrot_colour{226, 62, 58, 255};
constexpr Color eye_colour{40, 30, 40, 255};
constexpr int pair_step = 40;

// Owner (2026-12-26): one attempt is a little snowman, the parrot on top of the snake.
void draw_pair_faces(float x, float y, float alpha)
{
    const Color eye = Fade(eye_colour, alpha);
    const float snake = y + 9.0F;
    DrawCircleV({x, snake}, 11.0F, Fade(snake_colour, alpha));
    DrawCircleV({x - 4.0F, snake - 0.5F}, 1.8F, eye);
    DrawCircleV({x + 4.0F, snake - 0.5F}, 1.8F, eye);
    DrawRectangleRounded({x - 1.5F, snake + 4.0F, 3.0F, 6.0F}, 1.0F, 4,
                         Fade(hud::bad_colour, alpha));

    const float parrot = y - 8.0F;
    DrawCircleV({x, parrot}, 9.0F, Fade(parrot_colour, alpha));
    DrawCircleV({x - 3.5F, parrot}, 1.8F, eye);
    DrawCircleV({x + 3.5F, parrot}, 1.8F, eye);
    DrawTriangle({x - 3.0F, parrot + 1.5F}, {x, parrot + 7.5F}, {x + 3.0F, parrot + 1.5F},
                 Fade(hud::button_colour, alpha));
}

} // namespace

void draw_hud(const core::snake::Game& game, const core::ButtonLabels& labels,
              std::string_view holder)
{
    using namespace hud;
    using core::GameButton;
    const RunView run = run_view(game);
    draw_status(run, holder);
    draw_attempts(run, draw_pair_faces, pair_step);
    draw_leave_hint();

    const std::string& up = label_of(labels, GameButton::Up);
    const std::string& down = label_of(labels, GameButton::Down);
    const int y = draw_hint_bar();
    int x = 24;
    x = draw_words(core::tr("snake.hold"), x, y);
    x = draw_button(label_of(labels, GameButton::A), x, y);
    x = draw_words(core::tr("snake.crawl"), x, y);
    x += 32;
    x = draw_button(up, x, y);
    x = draw_button(up, x, y);
    x = draw_words(core::tr("snake.over_low"), x, y);
    x += 32;
    x = draw_button(up, x, y);
    x = draw_button(down, x, y);
    x = draw_words(core::tr("snake.under_bar"), x, y);
    x += 32;
    x = draw_button(down, x, y);
    x = draw_button(down, x, y);
    draw_words(core::tr("snake.under_top"), x, y);

    if (draw_run_message(run, labels, holder))
    {
        return;
    }
    if (const auto state = game.world().pair().state;
        state == core::snake::PairState::Apart || state == core::snake::PairState::Joining)
    {
        draw_big_centred(core::tr("hud.hold", {{"button", label_of(labels, GameButton::A)}}), 150,
                         button_colour);
    }
}

} // namespace ce::render::snake
