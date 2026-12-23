#include "core/game_info.hpp"
#include "core/text/lang.hpp"
#include "render/screens/screens.hpp"
#include "render/text.hpp"

#include <raylib.h>

#include <cmath>
#include <string>

namespace ce::render
{

namespace
{

constexpr Color background_top{40, 30, 70, 255};
constexpr Color background_bottom{10, 8, 20, 255};
constexpr Color title_colour{250, 204, 80, 255};
constexpr Color title_shadow{120, 40, 40, 255};
constexpr Color heading_colour{170, 170, 200, 255};
constexpr Color name_colour{240, 240, 250, 255};
constexpr Color hint_colour{150, 150, 170, 255};

constexpr int title_size = 96;
constexpr int heading_size = 34;
constexpr int name_size = 60;
constexpr int gap = 36;
// TODO(CEL-00036): how the credits move and look - ask Polina; for now they roll up.
constexpr double roll_speed = 70.0;

int roll_height()
{
    int height = title_size + gap * 2;
    for (const core::CreditsLine& line : core::game_credits())
    {
        height += (line.heading ? heading_size + gap : name_size) + gap;
    }
    return height;
}

} // namespace

void draw_credits(double time)
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangleGradientV(0, 0, width, height, background_top, background_bottom);

    const int bottom = height - 90;
    const double path = static_cast<double>(bottom + roll_height());
    int y = bottom - static_cast<int>(std::fmod(time * roll_speed, path));

    const std::string name{core::game_title()};
    const int x = (width - measure_text(name, title_size)) / 2;
    draw_text(name, x + 5, y + 5, title_size, title_shadow);
    draw_text(name, x, y, title_size, title_colour);
    y += title_size + gap * 2;
    for (const core::CreditsLine& line : core::game_credits())
    {
        if (line.heading)
        {
            y += gap;
            draw_text_centred(core::tr(line.text), y, heading_size, heading_colour);
            y += heading_size + gap;
        }
        else
        {
            draw_text_centred(core::tr(line.text), y, name_size, name_colour);
            y += name_size + gap;
        }
    }

    DrawRectangle(0, bottom, width, height - bottom, background_bottom);
    draw_text_centred(core::tr("credits.hint"), height - 60, 26, hint_colour);
}

} // namespace ce::render
