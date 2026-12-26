#include "render/minigames/circus/hud.hpp"

#include "core/text/lang.hpp"

#include "render/minigames/common/hud_parts.hpp"

#include <raylib.h>

#include <string>

namespace ce::render::circus
{

namespace
{

constexpr Color heart_colour{230, 50, 70, 255};
constexpr Color elephant_colour{150, 160, 185, 255};
constexpr Color ear_colour{235, 160, 175, 255};
constexpr Color eye_colour{40, 30, 40, 255};
constexpr float spent = 0.25F;
constexpr int row_y = 66;
constexpr int row_height = 44;
constexpr int icon_step = 48;

void draw_heart(float x, float y, float alpha)
{
    // Two round tops and a point down, `x, y` the middle.
    const Color colour = Fade(heart_colour, alpha);
    constexpr float r = 8.0F;
    DrawCircleV({x - r * 0.8F, y - r * 0.4F}, r, colour);
    DrawCircleV({x + r * 0.8F, y - r * 0.4F}, r, colour);
    DrawTriangle({x - r * 1.75F, y}, {x, y + r * 1.9F}, {x + r * 1.75F, y}, colour);
}

void draw_elephant_face(float x, float y, float alpha)
{
    // Polina's elephant from the front: big ears, round head, the trunk down.
    const Color skin = Fade(elephant_colour, alpha);
    DrawCircleV({x - 11.0F, y - 2.0F}, 9.0F, skin);
    DrawCircleV({x + 11.0F, y - 2.0F}, 9.0F, skin);
    DrawCircleV({x - 11.0F, y - 2.0F}, 5.5F, Fade(ear_colour, alpha));
    DrawCircleV({x + 11.0F, y - 2.0F}, 5.5F, Fade(ear_colour, alpha));
    DrawCircleV({x, y}, 10.0F, skin);
    DrawRectangleRounded({x - 3.0F, y + 3.0F, 6.0F, 13.0F}, 1.0F, 6, skin);
    DrawCircleV({x - 4.0F, y - 3.0F}, 1.8F, Fade(eye_colour, alpha));
    DrawCircleV({x + 4.0F, y - 3.0F}, 1.8F, Fade(eye_colour, alpha));
}

// Under the status: the attempts as elephant faces (the spent ones pale) and, in the fight
// with the clown, the hearts (CEL-00138, owner 2026-12-24).
void draw_lives(const hud::RunView& run, const core::circus::Game& game)
{
    const std::optional<core::circus::ClownFight>& fight = game.world().fight();
    const int hearts = fight && game.world().level().clown ? game.world().level().clown->hearts
                                                           : 0;
    const int count = run.attempt_count + hearts;
    const float width = static_cast<float>(count * icon_step + (hearts > 0 ? 16 : 0) + 12);
    DrawRectangleRounded({12.0F, static_cast<float>(row_y), width, row_height}, 0.4F, 8,
                         hud::panel);
    float x = 12.0F + 6.0F + icon_step / 2.0F;
    const float y = row_y + row_height / 2.0F - 2.0F;
    for (int i = 0; i < run.attempt_count; ++i)
    {
        draw_elephant_face(x, y, i < run.attempt_count - run.attempt + 1 ? 1.0F : spent);
        x += icon_step;
    }
    x += 16.0F;
    for (int i = 0; i < hearts; ++i)
    {
        draw_heart(x, y, i < fight->hearts ? 1.0F : spent);
        x += icon_step;
    }
}

} // namespace

void draw_hud(const core::circus::Game& game, const core::ButtonLabels& labels,
              std::string_view holder)
{
    using namespace hud;
    const RunView run = run_view(game);
    draw_status(run, holder, false); // draw_lives shows the attempts
    draw_lives(run, game);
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
    if (game.world().elephant().state == core::circus::ElephantState::Fallen)
    {
        // Only in the fight with a heart left: elsewhere the run message is up (CEL-00150).
        draw_big_centred(
            core::tr("circus.get_up", {{"button", label_of(labels, core::GameButton::A)}}), 150,
            button_colour);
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
