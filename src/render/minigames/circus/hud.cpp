#include "render/minigames/circus/hud.hpp"

#include "core/text/lang.hpp"

#include "render/minigames/common/hud_parts.hpp"

#include <raylib.h>

#include <algorithm>
#include <string>

namespace ce::render::circus
{

namespace
{

constexpr Color heart_colour{230, 50, 70, 255};
constexpr Color elephant_colour{150, 160, 185, 255};
constexpr Color ear_colour{235, 160, 175, 255};
constexpr Color eye_colour{40, 30, 40, 255};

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

// Under the status: the attempts as elephant faces (the spent ones pale; none on the street) and,
// in the fight with the clown, the hearts (CEL-00138, owner 2026-12-24).
void draw_lives(const hud::RunView& run, const core::circus::World& world)
{
    const std::optional<core::circus::ClownFight>& fight = world.fight();
    const int hearts = fight && world.level().clown ? world.level().clown->hearts : 0;
    constexpr int gap = 16;
    const int hearts_width = hearts * hud::lives_step;
    Vector2 middle{};
    if (!run.endless)
    {
        middle = hud::draw_attempts(run, draw_elephant_face, hud::lives_step,
                                    hearts > 0 ? hearts_width + gap : 0);
        middle.x += gap;
    }
    else if (hearts > 0)
    {
        middle = hud::draw_lives_panel(hearts_width);
        middle.x += static_cast<float>(hud::lives_step) / 2.0F;
    }
    for (int i = 0; i < hearts; ++i)
    {
        draw_heart(middle.x, middle.y, i < fight->hearts ? 1.0F : hud::spent_alpha);
        middle.x += hud::lives_step;
    }
}

bool mice_everywhere(const core::circus::World& world)
{
    return std::ranges::any_of(world.mice(),
                               [](const core::circus::MicePack& pack)
                               {
                                   return pack.state == core::circus::PackState::Running &&
                                          !pack.mice.lane;
                               });
}

} // namespace

void draw_hud(const core::circus::World& world, const hud::RunView& run,
              const core::ButtonLabels& labels, std::string_view holder)
{
    using namespace hud;
    draw_status(run, holder);
    draw_lives(run, world);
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
    if (!world.level().street())
    {
        x = draw_words(core::tr("circus.salto"), x, y);
        x = draw_button(label_of(labels, core::GameButton::B), x, y);
        x = draw_words(core::tr("circus.then"), x, y);
        x = draw_button(label_of(labels, core::GameButton::X), x, y);
        draw_words(core::tr("circus.backward"), x, y);
    }
    else
    {
        x = draw_words(core::tr("circus.jump"), x, y);
        x += 40;
        // Mice on every lane: there is nowhere to step to (CEL-00170).
        if (mice_everywhere(world))
        {
            x = draw_button(label_of(labels, core::GameButton::B), x, y);
            x = draw_words(core::tr("circus.then"), x, y);
            x = draw_button(label_of(labels, core::GameButton::X), x, y);
            draw_words(core::tr("circus.over_mice"), x, y);
        }
        else
        {
            x = draw_button(label_of(labels, core::GameButton::Up), x, y);
            x = draw_button(label_of(labels, core::GameButton::Down), x, y);
            draw_words(core::tr("circus.lanes"), x, y);
        }
    }

    if (draw_run_message(run, labels, holder))
    {
        return;
    }
    if (world.elephant().state == core::circus::ElephantState::Fallen)
    {
        // Only in the fight with a heart left: elsewhere the run message is up (CEL-00150).
        draw_big_centred(
            core::tr("circus.get_up", {{"button", label_of(labels, core::GameButton::A)}}), 150,
            button_colour);
        return;
    }
    if (const auto state = world.elephant().state; state == core::circus::ElephantState::Standing ||
                                                   state == core::circus::ElephantState::Rising)
    {
        if (world.frightened())
        {
            // A is held already, as a rule: "hold A" would be no help.
            draw_big_centred(
                core::tr("circus.fright", {{"button", label_of(labels, core::GameButton::A)}}), 150,
                button_colour);
            return;
        }
        draw_big_centred(core::tr("hud.hold", {{"button", label_of(labels, core::GameButton::A)}}),
                         150, button_colour);
    }
}

} // namespace ce::render::circus
