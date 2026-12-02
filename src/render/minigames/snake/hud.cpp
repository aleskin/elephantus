#include "render/minigames/snake/hud.hpp"

#include "render/minigames/common/hud_parts.hpp"

#include <string>

namespace ce::render::snake
{

void draw_hud(const core::snake::Game& game, const core::ButtonLabels& labels,
              std::string_view holder)
{
    using namespace hud;
    using core::GameButton;
    const RunView run = run_view(game);
    draw_status(run, holder);
    draw_leave_hint();

    const std::string& up = label_of(labels, GameButton::Up);
    const std::string& down = label_of(labels, GameButton::Down);
    const int y = draw_hint_bar();
    int x = 24;
    x = draw_words("держи", x, y);
    x = draw_button(label_of(labels, GameButton::A), x, y);
    x = draw_words("— ползти", x, y);
    x += 32;
    x = draw_button(up, x, y);
    x = draw_button(up, x, y);
    x = draw_words("— над низом", x, y);
    x += 32;
    x = draw_button(up, x, y);
    x = draw_button(down, x, y);
    x = draw_words("— под палкой", x, y);
    x += 32;
    x = draw_button(down, x, y);
    x = draw_button(down, x, y);
    draw_words("— под верхом", x, y);

    if (draw_run_message(run, labels, holder))
    {
        return;
    }
    if (const auto state = game.world().pair().state;
        state == core::snake::PairState::Apart || state == core::snake::PairState::Joining)
    {
        draw_big_centred("Держи " + label_of(labels, GameButton::A) + "!", 150, button_colour);
    }
}

} // namespace ce::render::snake
