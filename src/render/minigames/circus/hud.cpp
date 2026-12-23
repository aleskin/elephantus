#include "render/minigames/circus/hud.hpp"

#include "core/text/lang.hpp"

#include "render/minigames/common/hud_parts.hpp"

#include <string>

namespace ce::render::circus
{

void draw_hud(const core::circus::Game& game, const core::ButtonLabels& labels,
              std::string_view holder)
{
    using namespace hud;
    const RunView run = run_view(game);
    draw_status(run, holder);
    draw_leave_hint();

    const int y = draw_hint_bar();
    int x = 24;
    x = draw_words(core::tr("circus.hold"), x, y);
    x = draw_button(label_of(labels, core::GameButton::A), x, y);
    x = draw_words(core::tr("circus.walk"), x, y);
    x += 40;
    x = draw_button(label_of(labels, core::GameButton::X), x, y);
    x = draw_words(core::tr("circus.then"), x, y);
    x = draw_button(label_of(labels, core::GameButton::B), x, y);
    x = draw_words(core::tr("circus.salto"), x, y);
    x = draw_button(label_of(labels, core::GameButton::B), x, y);
    x = draw_words(core::tr("circus.then"), x, y);
    x = draw_button(label_of(labels, core::GameButton::X), x, y);
    draw_words(core::tr("circus.backward"), x, y);

    if (draw_run_message(run, labels, holder))
    {
        return;
    }
    if (const auto state = game.world().elephant().state;
        state == core::circus::ElephantState::Standing ||
        state == core::circus::ElephantState::Rising)
    {
        draw_big_centred(core::tr("hud.hold", {{"button", label_of(labels, core::GameButton::A)}}),
                         150, button_colour);
    }
}

} // namespace ce::render::circus
