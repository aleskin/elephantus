#include "core/text/lang.hpp"
#include "render/palette.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <cmath>
#include <cstddef>
#include <iterator>
#include <string>

namespace ce::render
{

namespace
{

constexpr Color background_top = palette::show_top;
constexpr Color background_bottom = palette::show_bottom;
constexpr Color won_colour = palette::gold;
constexpr Color lost_colour{150, 190, 240, 255};
constexpr Color title_shadow = palette::gold_shadow;
constexpr Color text_colour = palette::bright_text;
constexpr Color record_colour{255, 120, 90, 255};
constexpr Color hint_colour = palette::hint;
constexpr Color confetti_colours[] = {
    {230, 60, 60, 255}, {250, 204, 80, 255}, {90, 200, 120, 255},
    {80, 150, 240, 255}, {240, 130, 200, 255},
};

constexpr int title_size = 110;
constexpr int text_size = 48;
constexpr int confetti_count = 90;
constexpr float hero_height = 0.26F;
constexpr float cup_height = 0.34F;
constexpr float cup_middle = 0.15F;
// TODO(CEL-00037): how the result looks (clapping) - ask Polina.
constexpr float confetti_speed = 120.0F;

void draw_confetti(double time)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    for (int i = 0; i < confetti_count; ++i)
    {
        const auto seed = static_cast<unsigned>(i) * 2654435761U;
        const float x0 = static_cast<float>(seed % 10007U) / 10007.0F * static_cast<float>(width);
        const float start = static_cast<float>((seed / 10007U) % 1000U) / 1000.0F;
        const float fall = static_cast<float>(height + 40);
        const float y = std::fmod(start * fall + static_cast<float>(time) * confetti_speed, fall);
        const float sway =
            18.0F * std::sin(static_cast<float>(time) * 2.0F + static_cast<float>(i));
        const Color colour =
            confetti_colours[static_cast<std::size_t>(i) % std::size(confetti_colours)];
        const float turn = static_cast<float>(time) * 140.0F + static_cast<float>(i * 37);
        DrawRectanglePro({x0 + sway, y - 20.0F, 14.0F, 8.0F}, {7.0F, 4.0F}, turn, colour);
    }
}

} // namespace

void draw_result(const RunResult& result, ScreenArt& art, double time)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);
    if (result.won)
    {
        draw_confetti(time);
    }
    draw_minigame_heroes(result.minigame, art, hero_height);

    const std::string title = core::tr(result.won ? "result.won" : "result.lost");
    const int x = (width - measure_text(title, title_size)) / 2;
    const int y = height / 6;
    draw_text(title, x + 5, y + 5, title_size, title_shadow);
    draw_text(title, x, y, title_size, result.won ? won_colour : lost_colour);

    int line = y + title_size + 60;
    draw_text_centred(core::tr("result.points", {{"n", std::to_string(result.points)}}), line,
                      text_size, text_colour);
    line += text_size + 24;
    draw_text_centred(core::tr("result.total", {{"n", std::to_string(result.total)}}), line,
                      text_size, text_colour);
    line += text_size + 40;
    if (result.place)
    {
        const float screen = static_cast<float>(height);
        draw_place_cup(art, *result.place, static_cast<float>(width) * cup_middle,
                       screen * (0.94F - cup_height), screen * cup_height);
    }
    if (result.place == 0U && std::fmod(time, 0.8) < 0.55)
    {
        draw_text_centred(core::tr("result.new_record"), line, text_size + 8, record_colour);
    }

    draw_text_centred(core::tr(result.place ? "result.hint_record" : "result.hint"), height - 60,
                      30, hint_colour);
}

} // namespace ce::render
